// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "OverlayRenderer.h"
#include "Config.h"
#include "RenderBridge.h"
#include "RenownManager.h"
#include "RenownUI.h"
#include "SmfUiBridge.h"

namespace TamrielRenown
{
    namespace
    {
        bool IsBlockingSystemMenuOpen()
        {
            auto* ui = RE::UI::GetSingleton();
            if (!ui) return true;
            return ui->IsMenuOpen(RE::MainMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::FaderMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::MistMenu::MENU_NAME) ||
                   ui->IsMenuOpen(RE::Console::MENU_NAME);
        }

        bool IsModifierScanCode(std::uint32_t a_sc) noexcept
        {
            return a_sc == 0x2Au || a_sc == 0x36u || a_sc == 0x1Du || a_sc == 0x9Du ||
                   a_sc == 0x38u || a_sc == 0xB8u || a_sc == 0xDBu || a_sc == 0xDCu;
        }

        ImGuiKey ScanCodeToNavKey(std::uint32_t a_sc) noexcept
        {
            switch (a_sc) {
            case 0x0Eu: return ImGuiKey_Backspace;
            case 0x0Fu: return ImGuiKey_Tab;
            case 0xC8u: return ImGuiKey_UpArrow;
            case 0xD0u: return ImGuiKey_DownArrow;
            case 0xCBu: return ImGuiKey_LeftArrow;
            case 0xCDu: return ImGuiKey_RightArrow;
            case 0xC7u: return ImGuiKey_Home;
            case 0xCFu: return ImGuiKey_End;
            case 0xD3u: return ImGuiKey_Delete;
            case 0x1Cu: return ImGuiKey_Enter;
            case 0x39u: return ImGuiKey_Space;
            default:    return ImGuiKey_None;
            }
        }

        class RenownInputSink final : public RE::BSTEventSink<RE::InputEvent*>
        {
        public:
            static RenownInputSink* GetSingleton() noexcept
            {
                static RenownInputSink instance;
                return &instance;
            }

            RE::BSEventNotifyControl ProcessEvent(
                RE::InputEvent* const* a_events,
                RE::BSTEventSource<RE::InputEvent*>*) override
            {
                if (!a_events) return RE::BSEventNotifyControl::kContinue;

                auto& renderer = OverlayRenderer::GetSingleton();
                auto& ui = RenownUI::GetSingleton();
                const bool isOpen = renderer.IsOpen();
                const bool smfPopupMode = SmfUi::IsPopupAvailable();
                const std::uint32_t toggleScan = Config::VirtualKeyToDXScanCode(Config::GetSingleton().toggleKeyVK);

                for (auto* ev = *a_events; ev; ev = ev->next) {
                    const auto evType = ev->GetEventType();
                    const auto dev = ev->GetDevice();

                    if (evType == RE::INPUT_EVENT_TYPE::kMouseMove) {
                        if (isOpen && !smfPopupMode) {
                            if (auto* mm = ev->AsMouseMoveEvent()) {
                                if (mm->mouseInputX != 0 || mm->mouseInputY != 0) {
                                    renderer.FeedMouseDelta(
                                        static_cast<float>(mm->mouseInputX),
                                        static_cast<float>(mm->mouseInputY));
                                }
                            }
                        }
                        continue;
                    }

                    if (evType != RE::INPUT_EVENT_TYPE::kButton) continue;
                    auto* btn = ev->AsButtonEvent();
                    if (!btn) continue;

                    const std::uint32_t code = btn->GetIDCode();

                    if (dev == RE::INPUT_DEVICE::kMouse && isOpen && !smfPopupMode) {
                        using MKey = RE::BSWin32MouseDevice::Key;
                        if (code == MKey::kLeftButton) {
                            renderer.FeedMouseButton(0, btn->IsPressed());
                        } else if (code == MKey::kRightButton) {
                            renderer.FeedMouseButton(1, btn->IsPressed());
                        } else if (code == MKey::kMiddleButton) {
                            renderer.FeedMouseButton(2, btn->IsPressed());
                        } else if (code == MKey::kWheelUp && btn->IsDown()) {
                            renderer.FeedMouseWheel(1.0f);
                        } else if (code == MKey::kWheelDown && btn->IsDown()) {
                            renderer.FeedMouseWheel(-1.0f);
                        }
                        continue;
                    }

                    if (dev == RE::INPUT_DEVICE::kKeyboard) {
                        if (ui.IsCapturingKeybind() && btn->IsDown()) {
                            if (code == 0x01u) {
                                ui.CancelKeybindCapture();
                            } else if (!IsModifierScanCode(code)) {
                                if (const auto vk = Config::DXScanCodeToVirtualKey(code); vk != 0) {
                                    ui.FinishKeybindCapture(vk);
                                }
                            }
                            continue;
                        }

                        if (btn->IsDown() && code == toggleScan && toggleScan != 0 && renderer.IsNativeHotkeyEnabled()) {
                            if (isOpen) {
                                renderer.SetOpen(false);
                            } else if (!IsBlockingSystemMenuOpen()) {
                                renderer.SetOpen(true);
                            }
                            continue;
                        }

                        if (isOpen && btn->IsDown() && code == 0x01u) {
                            renderer.SetOpen(false);
                            continue;
                        }

                        if (isOpen && !smfPopupMode) {
                            if (const auto navKey = ScanCodeToNavKey(code); navKey != ImGuiKey_None) {
                                if (btn->IsDown()) {
                                    renderer.FeedNavKey(navKey, true);
                                } else if (btn->IsUp()) {
                                    renderer.FeedNavKey(navKey, false);
                                }
                            }
                        }
                    }
                }
                return RE::BSEventNotifyControl::kContinue;
            }
        };

        struct ScopeFlag
        {
            bool& flag;
            explicit ScopeFlag(bool& a_flag) noexcept : flag(a_flag) { flag = true; }
            ~ScopeFlag() noexcept { flag = false; }
        };
    }

    OverlayRenderer& OverlayRenderer::GetSingleton() noexcept
    {
        static OverlayRenderer instance;
        return instance;
    }

    void OverlayRenderer::RegisterInputSink()
    {
        if (_inputSinkRegistered.exchange(true)) return;
        if (REL::Module::IsVR()) {
            SKSE::log::warn("TamrielRenown: Skyrim VR detected; flat D3D11 Renown Codex overlay skipped.");
            return;
        }
        if (auto* input = RE::BSInputDeviceManager::GetSingleton()) {
            input->AddEventSink(RenownInputSink::GetSingleton());
            SKSE::log::info("TamrielRenown: Registered native BSInputDeviceManager sink (Hotkey={}, deferred D3D11 hook).",
                Config::VirtualKeyToLabel(Config::GetSingleton().toggleKeyVK));
        } else {
            _inputSinkRegistered.store(false);
            SKSE::log::error("TamrielRenown: BSInputDeviceManager unavailable at kDataLoaded.");
        }
    }

    bool OverlayRenderer::EnsurePresentHookInstalled()
    {
        if (_presentHookInstalled.load(std::memory_order_acquire)) {
            return true;
        }
        if (REL::Module::IsVR()) {
            return false;
        }

        RE::BSGraphics::RendererWindow* rw = RE::BSGraphics::Renderer::GetCurrentRenderWindow();
        if (!rw || !rw->swapChain) {
            if (auto* rd = RE::BSGraphics::Renderer::GetRendererDataSingleton()) {
                rw = &rd->renderWindows[0];
            }
        }
        if (!rw || !rw->swapChain || !rw->hWnd) {
            SKSE::log::error("TamrielRenown: Failed locating Skyrim D3D11 SwapChain or HWND.");
            return false;
        }

        _hwnd = reinterpret_cast<HWND>(rw->hWnd);
        auto* swapChain = reinterpret_cast<IDXGISwapChain*>(rw->swapChain);
        auto** vtbl = *reinterpret_cast<void***>(swapChain);
        if (!vtbl || !vtbl[8]) {
            SKSE::log::error("TamrielRenown: SwapChain vtable invalid.");
            return false;
        }

        if (!_presentHookInstalled.exchange(true)) {
            if (vtbl[8] != reinterpret_cast<void*>(&PresentThunk)) {
                _origPresent.store(reinterpret_cast<PresentFn>(vtbl[8]), std::memory_order_release);
                REL::safe_write(reinterpret_cast<std::uintptr_t>(&vtbl[8]), reinterpret_cast<std::uintptr_t>(&PresentThunk));
                SKSE::log::info("TamrielRenown: Deferred SwapChain::Present hook installed cleanly (zero Main Menu hooks).");
            }
        }
        return true;
    }

    void OverlayRenderer::InitializeImGui(IDXGISwapChain* a_swapChain)
    {
        if (_imguiReady.load(std::memory_order_acquire) || !a_swapChain) return;

        if (FAILED(a_swapChain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&_device))) || !_device) {
            return;
        }
        _device->GetImmediateContext(&_context);
        if (!_context) return;

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        auto& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors;
        io.IniFilename = nullptr;

        RenownUI::GetSingleton().InitThemeAndFonts();
        ImGui_ImplDX11_Init(_device, _context);

        _imguiReady.store(true, std::memory_order_release);
        SKSE::log::info("TamrielRenown: Dear ImGui DX11 backend initialized lazily.");
    }

    void OverlayRenderer::ApplyGameFocusLock(bool a_open)
    {
        const bool pauseWanted = Config::GetSingleton().pauseGameWhenOpen;
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([this, a_open, pauseWanted]() {
                if (!a_open) {
                    if (auto* main = RE::Main::GetSingleton()) {
                        auto& rt = main->GetRuntimeData();
                        if (_wePausedGame) {
                            rt.freezeTime = false;
                            _wePausedGame = false;
                        }
                    }
                    RenownManager::GetSingleton().RefreshPassiveAurasIfSafe();
                }
                if (auto* cm = RE::ControlMap::GetSingleton()) {
                    using UE = RE::UserEvents::USER_EVENT_FLAG;
                    if (a_open && !_weLockedControls) {
                        std::uint32_t curEnabled = 0;
                        std::uint32_t curStored = 0;
                        cm->GetControlsState(curEnabled, curStored);
                        constexpr std::uint32_t kLockMask =
                            static_cast<std::uint32_t>(UE::kMovement)  |
                            static_cast<std::uint32_t>(UE::kLooking)   |
                            static_cast<std::uint32_t>(UE::kActivate)  |
                            static_cast<std::uint32_t>(UE::kMenu)      |
                            static_cast<std::uint32_t>(UE::kPOVSwitch) |
                            static_cast<std::uint32_t>(UE::kFighting)  |
                            static_cast<std::uint32_t>(UE::kSneaking)  |
                            static_cast<std::uint32_t>(UE::kMainFour)  |
                            static_cast<std::uint32_t>(UE::kWheelZoom) |
                            static_cast<std::uint32_t>(UE::kJumping)   |
                            static_cast<std::uint32_t>(UE::kVATS);
                        _lockedControlMask = kLockMask & curEnabled;
                        if (_lockedControlMask != 0) {
                            cm->ToggleControls(static_cast<UE>(_lockedControlMask), false, false);
                        }
                        _weLockedControls = true;
                    } else if (!a_open && _weLockedControls) {
                        if (_lockedControlMask != 0) {
                            cm->ToggleControls(static_cast<UE>(_lockedControlMask), true, false);
                            _lockedControlMask = 0;
                        }
                        _weLockedControls = false;
                    }
                }
                if (a_open && pauseWanted) {
                    if (auto* main = RE::Main::GetSingleton()) {
                        auto& rt = main->GetRuntimeData();
                        if (!rt.freezeTime) {
                            rt.freezeTime = true;
                            _wePausedGame = true;
                        }
                    }
                }
            });
        }
    }

    void OverlayRenderer::RegisterSMF()
    {
        const bool ok = SmfUi::Register(
            "Tamriel Suite/Tamriel Renown",
            []() {
                static auto s_last = std::chrono::steady_clock::now() - std::chrono::seconds(10);
                const auto now = std::chrono::steady_clock::now();
                if (std::chrono::duration_cast<std::chrono::milliseconds>(now - s_last).count() > 2500) {
                    if (auto* tasks = SKSE::GetTaskInterface()) {
                        tasks->AddTask([]() {
                            auto& mgr = RenownManager::GetSingleton();
                            mgr.PollBountiesAndQuests(false);
                            mgr.RebuildUISnapshot();
                        });
                    }
                }
                s_last = now;
                RenownUI::GetSingleton().RenderForSMF();
            },
            []() {
                RenownUI::GetSingleton().RenderMainCodex();
            });
        if (ok) {
            SKSE::log::info("TamrielRenown: Connected to SKSE Menu Framework v{:.2f} (Control Panel + Native Popup={} — PureDark DLSS/FrameGen/HDR/VR safe).",
                SmfUi::GetVersion(), SmfUi::IsPopupAvailable());
        }
    }

    bool OverlayRenderer::IsOpen() const noexcept
    {
        if (SmfUi::IsPopupAvailable()) return SmfUi::IsPopupOpen();
        return _open.load(std::memory_order_acquire);
    }

    void OverlayRenderer::SetOpen(bool a_open)
    {
        if (SmfUi::IsPopupAvailable()) {
            const bool prev = SmfUi::IsPopupOpen();
            if (prev == a_open) return;
            SmfUi::SetPopupOpen(a_open);
            _open.store(a_open, std::memory_order_release);
            if (a_open) {
                if (auto* tasks = SKSE::GetTaskInterface()) {
                    tasks->AddTask([]() {
                        auto& mgr = RenownManager::GetSingleton();
                        mgr.PollBountiesAndQuests(false);
                        mgr.RebuildUISnapshot();
                    });
                }
            } else {
                RenownUI::GetSingleton().CancelKeybindCapture();
                if (auto* tasks = SKSE::GetTaskInterface()) {
                    tasks->AddTask([]() { RenownManager::GetSingleton().RefreshPassiveAurasIfSafe(); });
                }
            }
            return;
        }

        if (a_open && !EnsurePresentHookInstalled()) {
            return;
        }

        const bool prev = _open.exchange(a_open, std::memory_order_acq_rel);
        if (prev == a_open) return;

        {
            std::scoped_lock lock(_inputMutex);
            _pendingDeltaX = 0.0f;
            _pendingDeltaY = 0.0f;
            _pendingWheel = 0.0f;
            _dinputButtons = { false, false, false };
            _pendingKeys.clear();
            if (a_open) {
                _resetCursorNextFrame = true;
            }
        }

        if (a_open) {
            if (auto* tasks = SKSE::GetTaskInterface()) {
                tasks->AddTask([]() {
                    auto& mgr = RenownManager::GetSingleton();
                    mgr.PollBountiesAndQuests(false);
                    mgr.RebuildUISnapshot();
                });
            }
        } else {
            RenownUI::GetSingleton().CancelKeybindCapture();
        }
        ApplyGameFocusLock(a_open);
    }

    void OverlayRenderer::ToggleOpen()
    {
        SetOpen(!IsOpen());
    }

    void OverlayRenderer::FeedMouseDelta(float a_dx, float a_dy)
    {
        std::scoped_lock lock(_inputMutex);
        _pendingDeltaX += a_dx;
        _pendingDeltaY += a_dy;
    }

    void OverlayRenderer::FeedMouseButton(int a_button, bool a_down)
    {
        if (a_button < 0 || a_button >= 3) return;
        std::scoped_lock lock(_inputMutex);
        _dinputButtons[static_cast<std::size_t>(a_button)] = a_down;
    }

    void OverlayRenderer::FeedMouseWheel(float a_delta)
    {
        std::scoped_lock lock(_inputMutex);
        _pendingWheel += a_delta;
    }

    void OverlayRenderer::FeedNavKey(ImGuiKey a_key, bool a_down)
    {
        std::scoped_lock lock(_inputMutex);
        _pendingKeys.push_back({ a_key, a_down });
    }

    void OverlayRenderer::FlushInputToImGui(float a_displayW, float a_displayH)
    {
        auto& io = ImGui::GetIO();

        const auto now = std::chrono::steady_clock::now();
        if (_hasLastFrameTime) {
            const float dt = std::chrono::duration<float>(now - _lastFrameTime).count();
            io.DeltaTime = std::clamp(dt, 0.0005f, 0.1f);
        } else {
            io.DeltaTime = 1.0f / 60.0f;
            _hasLastFrameTime = true;
        }
        _lastFrameTime = now;

        io.DisplaySize = ImVec2(a_displayW, a_displayH);
        io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
        io.MouseDrawCursor = true;

        float dx = 0.0f;
        float dy = 0.0f;
        float wheel = 0.0f;
        std::array<bool, 3> diBtns{};
        std::vector<PendingNavKey> navKeys;
        bool resetCursor = false;

        {
            std::scoped_lock lock(_inputMutex);
            dx = _pendingDeltaX;
            dy = _pendingDeltaY;
            wheel = _pendingWheel;
            diBtns = _dinputButtons;
            navKeys.swap(_pendingKeys);
            resetCursor = _resetCursorNextFrame;
            _pendingDeltaX = 0.0f;
            _pendingDeltaY = 0.0f;
            _pendingWheel = 0.0f;
            _resetCursorNextFrame = false;
        }

        const bool isForeground = (_hwnd != nullptr) && (GetForegroundWindow() == _hwnd);

        if (resetCursor) {
            _cursorX = a_displayW * 0.5f;
            _cursorY = a_displayH * 0.5f;
            _lastImGuiButtons = { false, false, false };
            for (int i = 0; i < 3; ++i) {
                io.AddMouseButtonEvent(i, false);
            }
            if (isForeground) {
                GetCursorPos(&_lastWinCursor);
            } else {
                _lastWinCursor = { -1, -1 };
            }
        }

        if (dx != 0.0f || dy != 0.0f) {
            _cursorX = std::clamp(_cursorX + dx, 0.0f, std::max(1.0f, a_displayW - 1.0f));
            _cursorY = std::clamp(_cursorY + dy, 0.0f, std::max(1.0f, a_displayH - 1.0f));
            if (isForeground) {
                GetCursorPos(&_lastWinCursor);
            }
        } else if (isForeground) {
            POINT cur{};
            if (GetCursorPos(&cur)) {
                const bool moved = (_lastWinCursor.x >= 0) &&
                    (std::abs(cur.x - _lastWinCursor.x) >= 2 || std::abs(cur.y - _lastWinCursor.y) >= 2);
                if (moved) {
                    _lastWinCursor = cur;
                    POINT clientPt = cur;
                    RECT rc{};
                    if (ScreenToClient(_hwnd, &clientPt) && GetClientRect(_hwnd, &rc)) {
                        const float rcW = static_cast<float>(std::max<LONG>(1, rc.right - rc.left));
                        const float rcH = static_cast<float>(std::max<LONG>(1, rc.bottom - rc.top));
                        _cursorX = std::clamp(static_cast<float>(clientPt.x) * (a_displayW / rcW), 0.0f, std::max(1.0f, a_displayW - 1.0f));
                        _cursorY = std::clamp(static_cast<float>(clientPt.y) * (a_displayH / rcH), 0.0f, std::max(1.0f, a_displayH - 1.0f));
                    }
                }
            }
        }

        io.AddMouseSourceEvent(ImGuiMouseSource_Mouse);
        io.AddMousePosEvent(_cursorX, _cursorY);

        static constexpr std::array<int, 3> kWinVks = { VK_LBUTTON, VK_RBUTTON, VK_MBUTTON };
        for (int i = 0; i < 3; ++i) {
            const bool winDown = isForeground && ((GetAsyncKeyState(kWinVks[static_cast<std::size_t>(i)]) & 0x8000) != 0);
            const bool downNow = isForeground && (diBtns[static_cast<std::size_t>(i)] || winDown);
            if (downNow != _lastImGuiButtons[static_cast<std::size_t>(i)]) {
                io.AddMouseButtonEvent(i, downNow);
                _lastImGuiButtons[static_cast<std::size_t>(i)] = downNow;
            }
        }

        if (wheel != 0.0f) {
            io.AddMouseWheelEvent(0.0f, wheel);
        }
        for (const auto& nk : navKeys) {
            io.AddKeyEvent(nk.key, nk.down);
        }
    }

    HRESULT __stdcall OverlayRenderer::PresentThunk(IDXGISwapChain* a_this, UINT a_syncInterval, UINT a_flags)
    {
        auto* orig = _origPresent.load(std::memory_order_acquire);
        if (!orig) {
            return S_OK;
        }

        thread_local bool g_inPresent = false;
        auto& self = GetSingleton();

        if (g_inPresent || !self._open.load(std::memory_order_acquire)) {
            return orig(a_this, a_syncInterval, a_flags);
        }

        ScopeFlag guard(g_inPresent);

        if (!self._imguiReady.load(std::memory_order_acquire)) {
            self.InitializeImGui(a_this);
        }

        if (self._imguiReady.load(std::memory_order_acquire) && self._device && self._context && a_this) {
            OverlayRenderBridge::Bridge::GetSingleton().RenderFrame(
                self._device,
                self._context,
                a_this,
                OverlayRenderBridge::TargetMode::kAuto,
                [&](float a_dispW, float a_dispH) {
                    self.FlushInputToImGui(a_dispW, a_dispH);

                    ImGui_ImplDX11_NewFrame();
                    ImGui::NewFrame();

                    RenownUI::GetSingleton().RenderMainCodex();

                    ImGui::Render();
                },
                []() {
                    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
                });
        }

        return orig(a_this, a_syncInterval, a_flags);
    }
}
