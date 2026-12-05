// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

#include "RenownData.h"

namespace TamrielRenown
{
    class RenownUI
    {
    public:
        static RenownUI& GetSingleton() noexcept;

        void InitThemeAndFonts();
        void RenderMainCodex();
        void RenderForSMF();

        void StartKeybindCapture() noexcept { _capturingKeybind.store(true, std::memory_order_release); }
        void CancelKeybindCapture() noexcept { _capturingKeybind.store(false, std::memory_order_release); }
        void FinishKeybindCapture(std::uint32_t a_vk);
        [[nodiscard]] bool IsCapturingKeybind() const noexcept { return _capturingKeybind.load(std::memory_order_acquire); }

        void PushStatus(std::string a_msg, bool a_isError = false);

    private:
        RenownUI() = default;

        void RenderTabsBody(const UISnapshot& a_snap);
        void RenderOverviewBanner(const UISnapshot& a_snap);
        void RenderHoldsStandingTab(const UISnapshot& a_snap);
        void RenderTitlesAndFactionsTab(const UISnapshot& a_snap);
        void RenderChronicleAndPenanceTab(const UISnapshot& a_snap);
        void RenderSettingsTab(const UISnapshot& a_snap);

        ImFont* _fontRegular{ nullptr };
        ImFont* _fontTitle{ nullptr };

        std::atomic<bool> _capturingKeybind{ false };
        int               _selectedBalladHold{ 0 };

        mutable std::mutex _statusMutex;
        std::string        _statusMessage;
        bool               _statusIsError{ false };
        double             _statusUntilTime{ 0.0 };
    };
}
