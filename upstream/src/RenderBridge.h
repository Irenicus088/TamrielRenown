// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub / Tamriel Suite — Triple-Tier HDR & FrameGen Overlay RenderBridge
// Compatible with:
//   Tier 1: Theo's Render Pipeline (TheosRenderPipeline.dll) official SolFG Startup & Late Overlay C ABI
//   Tier 2: Open Shaders HDR, Community Shaders HDR, CS/OS FrameGen (D3D12 SwapChain), ENB, ReShade, Vanilla
//           via Skyrim's active kFRAMEBUFFER.RTV (redirected to SDR uiTexture / uiBufferWrapped during HDR/FG)
//   Tier 3: SwapChain GetBuffer(0) temporary RTV fallback (zero persistent backbuffer RTVs)
// Zero single-runtime RelocationIDs, zero mid-function offsets, zero external DLL dependencies.

#pragma once

#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <RE/Skyrim.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <format>
#include <mutex>
#include <string>
#include <string_view>

namespace OverlayRenderBridge
{
    // Binary-compatible C ABI matching TheosRenderPipeline's SolFGLateOverlayAPI.h / SolFGStartupOverlayAPI.h
    inline constexpr std::uint32_t kSolFGVersion1 = 1;

    struct SolFGFrameV1
    {
        std::uint32_t structSize{ sizeof(SolFGFrameV1) };
        std::uint32_t width{ 0 };
        std::uint32_t height{ 0 };
        std::uint64_t frameId{ 0 };
    };

    struct SolFGBridgeV1
    {
        std::uint32_t structSize;
        std::uint32_t version;
        std::int32_t(__cdecl* query)(SolFGFrameV1* a_frame);
        std::int32_t(__cdecl* begin)(SolFGFrameV1* a_frame);
        void(__cdecl* end)();
    };

    using SolFGGetBridgeFn = const SolFGBridgeV1*(__cdecl*)(std::uint32_t a_requestedVersion);

    enum class TargetMode : int
    {
        kAuto        = 0,  // TRP Native Bridge -> Skyrim UI Buffer (kFRAMEBUFFER.RTV) -> SwapChain Backbuffer
        kFramebuffer = 1,  // Skyrim UI Buffer (kFRAMEBUFFER.RTV) -> SwapChain Backbuffer
        kBackbuffer  = 2   // Legacy SwapChain GetBuffer(0) temporary RTV
    };

    struct RenderDiagnostics
    {
        std::string pathLabel{ "Not rendered yet" };
        std::string formatLabel{ "Unknown" };
        UINT        width{ 0 };
        UINT        height{ 0 };
        bool        trpModulePresent{ false };
        bool        trpBridgeActive{ false };
        bool        hdrSwapChainDetected{ false };
    };

    inline const char* FormatToString(DXGI_FORMAT a_fmt) noexcept
    {
        switch (a_fmt) {
        case DXGI_FORMAT_R8G8B8A8_UNORM:       return "R8G8B8A8_UNORM (SDR)";
        case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:  return "R8G8B8A8_SRGB (SDR)";
        case DXGI_FORMAT_B8G8R8A8_UNORM:       return "B8G8R8A8_UNORM (SDR)";
        case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:  return "B8G8R8A8_SRGB (SDR)";
        case DXGI_FORMAT_R10G10B10A2_UNORM:    return "R10G10B10A2_UNORM (HDR10)";
        case DXGI_FORMAT_R16G16B16A16_FLOAT:   return "R16G16B16A16_FLOAT (FP16/HDR)";
        case DXGI_FORMAT_R11G11B10_FLOAT:      return "R11G11B10_FLOAT";
        default:                               return "DXGI_FORMAT";
        }
    }

    inline bool IsHdrFormat(DXGI_FORMAT a_fmt) noexcept
    {
        return a_fmt == DXGI_FORMAT_R10G10B10A2_UNORM || a_fmt == DXGI_FORMAT_R16G16B16A16_FLOAT;
    }

    inline TargetMode ParseTargetMode(std::string_view a_mode) noexcept
    {
        if (a_mode == "framebuffer") return TargetMode::kFramebuffer;
        if (a_mode == "backbuffer")  return TargetMode::kBackbuffer;
        return TargetMode::kAuto;
    }

    inline const char* TargetModeToString(TargetMode a_mode) noexcept
    {
        switch (a_mode) {
        case TargetMode::kFramebuffer: return "framebuffer";
        case TargetMode::kBackbuffer:  return "backbuffer";
        default:                       return "auto";
        }
    }

    class Bridge
    {
    public:
        static Bridge& GetSingleton() noexcept
        {
            static Bridge instance;
            return instance;
        }

        // Resolves an active render target and executes a_buildAndRenderFn(displayW, displayH, submitDrawData).
        // Ensures full D3D11 RTV/DSV/Viewport preservation across ENB, Community Shaders HDR, Open Shaders HDR,
        // Open Shaders / CS FrameGen, ReShade, SSE Display Tweaks, and Theo's Render Pipeline (TRP).
        template <class BuildFrameFn, class SubmitDrawDataFn>
        bool RenderFrame(
            ID3D11Device*        a_device,
            ID3D11DeviceContext* a_context,
            IDXGISwapChain*      a_swapChain,
            TargetMode           a_mode,
            BuildFrameFn&&       a_buildFrame,
            SubmitDrawDataFn&&   a_submitDrawData)
        {
            if (!a_device || !a_context || !a_swapChain) {
                return false;
            }

            // Detect swapchain HDR format purely for diagnostics (and release immediately — zero persistent refs)
            DXGI_FORMAT swapFmt = DXGI_FORMAT_UNKNOWN;
            UINT swapW = 0;
            UINT swapH = 0;
            {
                ID3D11Texture2D* probeBuf = nullptr;
                if (SUCCEEDED(a_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&probeBuf))) && probeBuf) {
                    D3D11_TEXTURE2D_DESC sd{};
                    probeBuf->GetDesc(&sd);
                    swapFmt = sd.Format;
                    swapW   = sd.Width;
                    swapH   = sd.Height;
                    probeBuf->Release();
                }
            }

            // ---- TIER 1: Official Theo's Render Pipeline (TRP) SolFG Overlay Bridge ----
            if (a_mode == TargetMode::kAuto) {
                EnsureTrpDiscovered();
                const SolFGBridgeV1* trpBridge = nullptr;
                SolFGFrameV1 trpFrame{};
                bool isStartupBridge = false;

                if (QueryValidBridge(_trpStartupBridge, trpFrame)) {
                    trpBridge = _trpStartupBridge;
                    isStartupBridge = true;
                } else if (QueryValidBridge(_trpLateBridge, trpFrame)) {
                    trpBridge = _trpLateBridge;
                    isStartupBridge = false;
                }

                if (trpBridge) {
                    a_buildFrame(static_cast<float>(trpFrame.width), static_cast<float>(trpFrame.height));

                    SolFGFrameV1 beginFrame{};
                    if (trpBridge->begin(&beginFrame) != 0) {
                        a_submitDrawData();
                        trpBridge->end();

                        UpdateDiagnostics(
                            isStartupBridge
                                ? "TRP Native Foreground Bridge (SolFG StartupOverlay)"
                                : "TRP Native Overlay Bridge (SolFG LateOverlay)",
                            "Native Upscaled UI Layer",
                            beginFrame.width > 0 ? beginFrame.width : trpFrame.width,
                            beginFrame.height > 0 ? beginFrame.height : trpFrame.height,
                            true,
                            IsHdrFormat(swapFmt));
                        return true;
                    }

                    // Edge case: query() succeeded, begin() returned 0 -> submit already-built frame to fallback RTV
                    return SubmitToFramebufferOrBackbuffer(
                        a_device, a_context, a_swapChain, a_mode, swapFmt, swapW, swapH,
                        std::forward<SubmitDrawDataFn>(a_submitDrawData), true);
                }
            }

            // ---- TIER 2: Skyrim UI Buffer / kFRAMEBUFFER.RTV (Open Shaders HDR, CS HDR, CS/OS FrameGen, ENB, Vanilla) ----
            if (a_mode != TargetMode::kBackbuffer) {
                ID3D11RenderTargetView* fbRtv = nullptr;
                UINT fbW = 0;
                UINT fbH = 0;
                DXGI_FORMAT fbFmt = DXGI_FORMAT_UNKNOWN;
                if (ResolveSkyrimFramebufferRTV(fbRtv, fbW, fbH, fbFmt)) {
                    a_buildFrame(static_cast<float>(fbW), static_cast<float>(fbH));
                    DrawIntoRTV(a_context, fbRtv, fbW, fbH, std::forward<SubmitDrawDataFn>(a_submitDrawData));

                    const bool hdrActive = IsHdrFormat(swapFmt);
                    UpdateDiagnostics(
                        hdrActive
                            ? "Skyrim UI Buffer — kFRAMEBUFFER.RTV (HDR & FrameGen Composite Safe)"
                            : "Skyrim UI Buffer — kFRAMEBUFFER.RTV",
                        FormatToString(fbFmt),
                        fbW, fbH, false, hdrActive);
                    return true;
                }
            }

            // ---- TIER 3: Legacy SwapChain GetBuffer(0) Temporary RTV Fallback ----
            if (swapW > 0 && swapH > 0) {
                ID3D11Texture2D* backBuf = nullptr;
                if (SUCCEEDED(a_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&backBuf))) && backBuf) {
                    ID3D11RenderTargetView* tempRtv = nullptr;
                    const HRESULT rtvHr = a_device->CreateRenderTargetView(backBuf, nullptr, &tempRtv);
                    backBuf->Release();

                    if (SUCCEEDED(rtvHr) && tempRtv) {
                        a_buildFrame(static_cast<float>(swapW), static_cast<float>(swapH));
                        DrawIntoRTV(a_context, tempRtv, swapW, swapH, std::forward<SubmitDrawDataFn>(a_submitDrawData));
                        tempRtv->Release();

                        UpdateDiagnostics(
                            "SwapChain Backbuffer Fallback (GetBuffer 0)",
                            FormatToString(swapFmt),
                            swapW, swapH, false, IsHdrFormat(swapFmt));
                        return true;
                    }
                    if (tempRtv) tempRtv->Release();
                }
            }

            return false;
        }

        [[nodiscard]] RenderDiagnostics GetDiagnostics() const
        {
            std::scoped_lock lock(_diagMutex);
            return _diag;
        }

    private:
        Bridge() = default;

        static bool IsValidBridgeTable(const SolFGBridgeV1* a_bridge) noexcept
        {
            return a_bridge != nullptr &&
                   a_bridge->structSize >= sizeof(SolFGBridgeV1) &&
                   a_bridge->version == kSolFGVersion1 &&
                   a_bridge->query != nullptr &&
                   a_bridge->begin != nullptr &&
                   a_bridge->end != nullptr;
        }

        static bool QueryValidBridge(const SolFGBridgeV1* a_bridge, SolFGFrameV1& a_outFrame) noexcept
        {
            if (!IsValidBridgeTable(a_bridge)) return false;
            a_outFrame = SolFGFrameV1{};
            if (a_bridge->query(&a_outFrame) == 0) return false;
            return a_outFrame.width > 0 && a_outFrame.width <= 16384 &&
                   a_outFrame.height > 0 && a_outFrame.height <= 16384;
        }

        void EnsureTrpDiscovered() noexcept
        {
            if (_trpChecked.exchange(true, std::memory_order_acq_rel)) {
                return;
            }
            HMODULE mod = GetModuleHandleW(L"TheosRenderPipeline.dll");
            if (!mod) {
                mod = GetModuleHandleW(L"SolFG.dll");
            }
            if (!mod) {
                return;
            }
            _trpModulePresent = true;

            if (auto getStartup = reinterpret_cast<SolFGGetBridgeFn>(GetProcAddress(mod, "SolFG_GetStartupOverlayBridge"))) {
                if (const auto* b = getStartup(kSolFGVersion1); IsValidBridgeTable(b)) {
                    _trpStartupBridge = b;
                }
            }
            if (auto getLate = reinterpret_cast<SolFGGetBridgeFn>(GetProcAddress(mod, "SolFG_GetLateOverlayBridge"))) {
                if (const auto* b = getLate(kSolFGVersion1); IsValidBridgeTable(b)) {
                    _trpLateBridge = b;
                }
            }
        }

        static bool ResolveSkyrimFramebufferRTV(
            ID3D11RenderTargetView*& a_outRtv,
            UINT&                    a_outW,
            UINT&                    a_outH,
            DXGI_FORMAT&             a_outFmt) noexcept
        {
            a_outRtv = nullptr;
            a_outW   = 0;
            a_outH   = 0;
            a_outFmt = DXGI_FORMAT_UNKNOWN;

            auto* rd = RE::BSGraphics::Renderer::GetRendererDataSingleton();
            if (!rd) return false;

            auto* fbRtv = reinterpret_cast<ID3D11RenderTargetView*>(
                rd->renderTargets[RE::RENDER_TARGET::kFRAMEBUFFER].RTV);
            if (!fbRtv) return false;

            ID3D11Resource* res = nullptr;
            fbRtv->GetResource(&res);
            if (!res) return false;

            ID3D11Texture2D* tex = nullptr;
            const HRESULT qiHr = res->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&tex));
            res->Release();
            if (FAILED(qiHr) || !tex) return false;

            D3D11_TEXTURE2D_DESC desc{};
            tex->GetDesc(&desc);
            tex->Release();

            if (desc.Width == 0 || desc.Height == 0 || desc.Width > 16384 || desc.Height > 16384) {
                return false;
            }

            a_outRtv = fbRtv;
            a_outW   = desc.Width;
            a_outH   = desc.Height;
            a_outFmt = desc.Format;
            return true;
        }

        template <class SubmitDrawDataFn>
        static void DrawIntoRTV(
            ID3D11DeviceContext*    a_context,
            ID3D11RenderTargetView* a_rtv,
            UINT                    a_width,
            UINT                    a_height,
            SubmitDrawDataFn&&      a_submitDrawData)
        {
            ID3D11RenderTargetView* prevRtv = nullptr;
            ID3D11DepthStencilView* prevDsv = nullptr;
            a_context->OMGetRenderTargets(1, &prevRtv, &prevDsv);

            D3D11_VIEWPORT prevVp{};
            UINT prevVpCount = 1;
            a_context->RSGetViewports(&prevVpCount, &prevVp);

            a_context->OMSetRenderTargets(1, &a_rtv, nullptr);

            D3D11_VIEWPORT vp{};
            vp.TopLeftX = 0.0f;
            vp.TopLeftY = 0.0f;
            vp.Width    = static_cast<float>(a_width);
            vp.Height   = static_cast<float>(a_height);
            vp.MinDepth = 0.0f;
            vp.MaxDepth = 1.0f;
            a_context->RSSetViewports(1, &vp);

            a_submitDrawData();

            if (prevVpCount > 0) {
                a_context->RSSetViewports(prevVpCount, &prevVp);
            }
            a_context->OMSetRenderTargets(1, &prevRtv, prevDsv);
            if (prevRtv) prevRtv->Release();
            if (prevDsv) prevDsv->Release();
        }

        template <class SubmitDrawDataFn>
        bool SubmitToFramebufferOrBackbuffer(
            ID3D11Device*        a_device,
            ID3D11DeviceContext* a_context,
            IDXGISwapChain*      a_swapChain,
            TargetMode           a_mode,
            DXGI_FORMAT          a_swapFmt,
            UINT                 a_swapW,
            UINT                 a_swapH,
            SubmitDrawDataFn&&   a_submitDrawData,
            bool                 a_trpFallthrough)
        {
            if (a_mode != TargetMode::kBackbuffer) {
                ID3D11RenderTargetView* fbRtv = nullptr;
                UINT fbW = 0, fbH = 0;
                DXGI_FORMAT fbFmt = DXGI_FORMAT_UNKNOWN;
                if (ResolveSkyrimFramebufferRTV(fbRtv, fbW, fbH, fbFmt)) {
                    DrawIntoRTV(a_context, fbRtv, fbW, fbH, std::forward<SubmitDrawDataFn>(a_submitDrawData));
                    UpdateDiagnostics(
                        a_trpFallthrough
                            ? "Skyrim UI Buffer — kFRAMEBUFFER.RTV (TRP Idle Fallback)"
                            : "Skyrim UI Buffer — kFRAMEBUFFER.RTV",
                        FormatToString(fbFmt), fbW, fbH, false, IsHdrFormat(a_swapFmt));
                    return true;
                }
            }
            if (a_swapW > 0 && a_swapH > 0) {
                ID3D11Texture2D* backBuf = nullptr;
                if (SUCCEEDED(a_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&backBuf))) && backBuf) {
                    ID3D11RenderTargetView* tempRtv = nullptr;
                    const HRESULT rtvHr = a_device->CreateRenderTargetView(backBuf, nullptr, &tempRtv);
                    backBuf->Release();
                    if (SUCCEEDED(rtvHr) && tempRtv) {
                        DrawIntoRTV(a_context, tempRtv, a_swapW, a_swapH, std::forward<SubmitDrawDataFn>(a_submitDrawData));
                        tempRtv->Release();
                        UpdateDiagnostics("SwapChain Backbuffer Fallback (GetBuffer 0)", FormatToString(a_swapFmt), a_swapW, a_swapH, false, IsHdrFormat(a_swapFmt));
                        return true;
                    }
                    if (tempRtv) tempRtv->Release();
                }
            }
            return false;
        }

        void UpdateDiagnostics(const char* a_path, const char* a_fmt, UINT a_w, UINT a_h, bool a_trpActive, bool a_hdrSwap)
        {
            std::scoped_lock lock(_diagMutex);
            _diag.pathLabel            = a_path ? a_path : "";
            _diag.formatLabel          = a_fmt ? a_fmt : "";
            _diag.width                = a_w;
            _diag.height               = a_h;
            _diag.trpModulePresent     = _trpModulePresent;
            _diag.trpBridgeActive      = a_trpActive;
            _diag.hdrSwapChainDetected = a_hdrSwap;
        }

        std::atomic<bool>    _trpChecked{ false };
        bool                 _trpModulePresent{ false };
        const SolFGBridgeV1* _trpStartupBridge{ nullptr };
        const SolFGBridgeV1* _trpLateBridge{ nullptr };

        mutable std::mutex _diagMutex;
        RenderDiagnostics  _diag{};
    };
}
