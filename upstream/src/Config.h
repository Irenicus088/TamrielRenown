// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

namespace TamrielRenown
{
    enum class RenownPreset : std::uint8_t
    {
        BalancedLegend    = 0,
        GrittyRealism     = 1,
        PureRoleplayOnly  = 2
    };

    struct Config
    {
        bool          enabled                  = true;
        std::string   language                 = "en";
        std::uint32_t toggleKeyVK              = VK_F2;  // Default F2 (F2=Renown, F3=Estates, F4=Exchange)
        bool          pauseGameWhenOpen        = true;
        float         uiScale                  = 1.00f;
        float         fontScale                = 1.00f;
        bool          enableNotifications      = true;

        // Reputation pacing & reactivity
        float         fameGainMultiplier       = 1.00f;
        float         infamyGainMultiplier     = 1.00f;
        float         holdStandingMultiplier   = 1.00f;
        float         penanceCostMultiplier    = 1.00f;
        float         rumorCooldownMinutes     = 6.0f;   // Real-world minutes between ambient city/tavern rumors

        // Gameplay systems (all cleanly toggleable!)
        bool          enablePassiveAuras       = true;   // Exact net-delta Hold & Archetype bonuses (+Speech, +Sneak, etc.)
        bool          enableInfamyPenalties    = true;   // Law-abiding Holds penalize Speechcraft for notorious outlaws
        bool          enableAmbientRumors      = true;   // Atmospheric city/tavern whispers & town crier notifications
        bool          enableHoodedAnonymity    = true;   // Wearing a hood/helmet suppresses Hold notoriety aura while disguised
        bool          enableRetroactiveSync    = true;   // Scan already-completed quests/factions on first mid-save load
        bool          enableCivilWarPolitics   = true;   // Imperial vs Stormcloak Hold sympathy bonuses

        static Config& GetSingleton() noexcept;
        static std::filesystem::path GetConfigPath();

        void ApplyPreset(RenownPreset a_preset);
        void Load();
        void Save() const;

        [[nodiscard]] static std::string VirtualKeyToLabel(std::uint32_t a_vk);
        [[nodiscard]] static std::uint32_t VirtualKeyToDXScanCode(std::uint32_t a_vk);
        [[nodiscard]] static std::uint32_t DXScanCodeToVirtualKey(std::uint32_t a_scanCode);
    };
}
