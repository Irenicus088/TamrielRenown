// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

namespace TamrielRenown
{
    class OverlayRenderer
    {
    public:
        static OverlayRenderer& GetSingleton() noexcept;

        void RegisterInputSink();

        void SetOpen(bool a_open);
        void ToggleOpen();
        [[nodiscard]] bool IsOpen() const noexcept { return _open.load(std::memory_order_acquire); }
        void SetNativeHotkeyEnabled(bool a_enabled) noexcept { _nativeHotkeyEnabled.store(a_enabled, std::memory_order_release); }
        [[nodiscard]] bool IsNativeHotkeyEnabled() const noexcept { return _nativeHotkeyEnabled.load(std::memory_order_acquire); }

        void FeedMouseDelta(float a_dx, float a_dy);
        void FeedMouseButton(int a_button, bool a_down);
        void FeedMouseWheel(float a_delta);
        void FeedNavKey(ImGuiKey a_key, bool a_down);

    private:
        OverlayRenderer() = default;

        bool EnsurePresentHookInstalled();
        void InitializeImGui(IDXGISwapChain* a_swapChain);
        void ApplyGameFocusLock(bool a_open);
        void FlushInputToImGui(float a_displayW, float a_displayH);

        using PresentFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
        static HRESULT __stdcall PresentThunk(IDXGISwapChain* a_this, UINT a_syncInterval, UINT a_flags);

        struct PendingNavKey
        {
            ImGuiKey key;
            bool     down;
        };

        std::atomic<bool> _inputSinkRegistered{ false };
        std::atomic<bool> _presentHookInstalled{ false };
        std::atomic<bool> _imguiReady{ false };
        std::atomic<bool> _open{ false };
        std::atomic<bool> _nativeHotkeyEnabled{ true };

        static inline std::atomic<PresentFn> _origPresent{ nullptr };

        ID3D11Device*        _device{ nullptr };
        ID3D11DeviceContext* _context{ nullptr };
        HWND                 _hwnd{ nullptr };

        bool          _weLockedControls{ false };
        bool          _wePausedGame{ false };
        std::uint32_t _lockedControlMask{ 0 };

        std::mutex                 _inputMutex;
        float                      _pendingDeltaX{ 0.0f };
        float                      _pendingDeltaY{ 0.0f };
        float                      _pendingWheel{ 0.0f };
        std::array<bool, 3>        _dinputButtons{ false, false, false };
        std::vector<PendingNavKey> _pendingKeys;
        bool                       _resetCursorNextFrame{ false };

        float               _cursorX{ 640.0f };
        float               _cursorY{ 360.0f };
        std::array<bool, 3> _lastImGuiButtons{ false, false, false };
        POINT               _lastWinCursor{ -1, -1 };
        bool                _hasLastFrameTime{ false };
        std::chrono::steady_clock::time_point _lastFrameTime{};
    };
}
