// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "Config.h"

namespace TamrielRenown
{
    Config& Config::GetSingleton() noexcept
    {
        static Config instance;
        return instance;
    }

    std::filesystem::path Config::GetConfigPath()
    {
        return std::filesystem::path("Data") / "SKSE" / "Plugins" / "TamrielRenown.json";
    }

    void Config::ApplyPreset(RenownPreset a_preset)
    {
        switch (a_preset) {
        case RenownPreset::BalancedLegend:
            fameGainMultiplier     = 1.00f;
            infamyGainMultiplier   = 1.00f;
            holdStandingMultiplier = 1.00f;
            penanceCostMultiplier  = 1.00f;
            rumorCooldownMinutes   = 6.0f;
            enablePassiveAuras     = true;
            enableInfamyPenalties  = true;
            enableAmbientRumors    = true;
            enableHoodedAnonymity  = true;
            enableCivilWarPolitics = true;
            break;

        case RenownPreset::GrittyRealism:
            fameGainMultiplier     = 0.72f;
            infamyGainMultiplier   = 1.45f;
            holdStandingMultiplier = 0.85f;
            penanceCostMultiplier  = 1.75f;
            rumorCooldownMinutes   = 4.0f;
            enablePassiveAuras     = true;
            enableInfamyPenalties  = true;
            enableAmbientRumors    = true;
            enableHoodedAnonymity  = true;
            enableCivilWarPolitics = true;
            break;

        case RenownPreset::PureRoleplayOnly:
            fameGainMultiplier     = 1.00f;
            infamyGainMultiplier   = 1.00f;
            holdStandingMultiplier = 1.00f;
            penanceCostMultiplier  = 1.00f;
            rumorCooldownMinutes   = 6.0f;
            enablePassiveAuras     = false;
            enableInfamyPenalties  = false;
            enableAmbientRumors    = true;
            enableHoodedAnonymity  = true;
            enableCivilWarPolitics = true;
            break;
        }
    }

    void Config::Load()
    {
        const auto path = GetConfigPath();
        if (!std::filesystem::exists(path)) {
            SKSE::log::info("TamrielRenown: {} not found; using built-in Balanced Legend defaults.", path.string());
            return;
        }

        try {
            std::ifstream f(path);
            nlohmann::json j;
            f >> j;

            auto readBool = [&](const char* k, bool& dst) {
                if (j.contains(k) && j[k].is_boolean()) dst = j[k].get<bool>();
            };
            auto readFloat = [&](const char* k, float& dst, float lo, float hi) {
                if (j.contains(k) && j[k].is_number()) dst = std::clamp(j[k].get<float>(), lo, hi);
            };

            readBool("enabled", enabled);
            if (j.contains("language") && j["language"].is_string()) {
                language = j["language"].get<std::string>();
            }
            if (j.contains("toggleKeyVK") && j["toggleKeyVK"].is_number_unsigned()) {
                const auto vk = j["toggleKeyVK"].get<std::uint32_t>();
                toggleKeyVK = (vk == 0u) ? 0u : std::clamp(vk, 0x08u, 0xFEu);
            }
            readBool("pauseGameWhenOpen", pauseGameWhenOpen);
            readFloat("uiScale", uiScale, 0.80f, 1.80f);
            readFloat("fontScale", fontScale, 0.80f, 2.20f);
            readBool("enableNotifications", enableNotifications);

            readFloat("fameGainMultiplier", fameGainMultiplier, 0.25f, 3.00f);
            readFloat("infamyGainMultiplier", infamyGainMultiplier, 0.25f, 3.00f);
            readFloat("holdStandingMultiplier", holdStandingMultiplier, 0.25f, 3.00f);
            readFloat("penanceCostMultiplier", penanceCostMultiplier, 0.25f, 4.00f);
            readFloat("rumorCooldownMinutes", rumorCooldownMinutes, 1.0f, 30.0f);

            readBool("enablePassiveAuras", enablePassiveAuras);
            readBool("enableInfamyPenalties", enableInfamyPenalties);
            readBool("enableAmbientRumors", enableAmbientRumors);
            readBool("enableHoodedAnonymity", enableHoodedAnonymity);
            readBool("enableRetroactiveSync", enableRetroactiveSync);
            readBool("enableCivilWarPolitics", enableCivilWarPolitics);

            SKSE::log::info("TamrielRenown: Loaded config (enabled={}, hotkey={}, lang={}, auras={}).",
                enabled, VirtualKeyToLabel(toggleKeyVK), language, enablePassiveAuras);
        } catch (const std::exception& e) {
            SKSE::log::error("TamrielRenown: Failed parsing {}: {}", path.string(), e.what());
        }
    }

    void Config::Save() const
    {
        try {
            const auto path = GetConfigPath();
            std::filesystem::create_directories(path.parent_path());

            nlohmann::json j = {
                { "enabled", enabled },
                { "language", language },
                { "toggleKeyVK", toggleKeyVK },
                { "pauseGameWhenOpen", pauseGameWhenOpen },
                { "uiScale", uiScale },
                { "fontScale", fontScale },
                { "enableNotifications", enableNotifications },
                { "fameGainMultiplier", fameGainMultiplier },
                { "infamyGainMultiplier", infamyGainMultiplier },
                { "holdStandingMultiplier", holdStandingMultiplier },
                { "penanceCostMultiplier", penanceCostMultiplier },
                { "rumorCooldownMinutes", rumorCooldownMinutes },
                { "enablePassiveAuras", enablePassiveAuras },
                { "enableInfamyPenalties", enableInfamyPenalties },
                { "enableAmbientRumors", enableAmbientRumors },
                { "enableHoodedAnonymity", enableHoodedAnonymity },
                { "enableRetroactiveSync", enableRetroactiveSync },
                { "enableCivilWarPolitics", enableCivilWarPolitics }
            };

            const auto tmp = path.string() + ".tmp";
            {
                std::ofstream out(tmp, std::ios::trunc);
                out << j.dump(2) << '\n';
            }
            std::error_code ec;
            std::filesystem::rename(tmp, path, ec);
            if (ec) {
                std::filesystem::copy_file(tmp, path, std::filesystem::copy_options::overwrite_existing, ec);
                std::filesystem::remove(tmp, ec);
            }
        } catch (const std::exception& e) {
            SKSE::log::error("TamrielRenown: Failed saving config: {}", e.what());
        }
    }

    std::string Config::VirtualKeyToLabel(std::uint32_t a_vk)
    {
        if (a_vk == 0u) return "Unbound";
        if (a_vk >= VK_F1 && a_vk <= VK_F12) {
            return std::format("F{}", (a_vk - VK_F1) + 1);
        }
        switch (a_vk) {
        case VK_INSERT:   return "Insert";
        case VK_DELETE:   return "Delete";
        case VK_HOME:     return "Home";
        case VK_END:      return "End";
        case VK_PRIOR:    return "PageUp";
        case VK_NEXT:     return "PageDown";
        case VK_OEM_3:    return "Tilde";
        case VK_TAB:      return "Tab";
        case VK_BACK:     return "Backspace";
        case VK_SPACE:    return "Space";
        case VK_RETURN:   return "Enter";
        default:
            if (a_vk >= 'A' && a_vk <= 'Z') return std::string(1, static_cast<char>(a_vk));
            if (a_vk >= '0' && a_vk <= '9') return std::string(1, static_cast<char>(a_vk));
            return std::format("VK 0x{:02X}", a_vk);
        }
    }

    std::uint32_t Config::VirtualKeyToDXScanCode(std::uint32_t a_vk)
    {
        if (a_vk == 0u) return 0u;
        if (a_vk >= VK_F1 && a_vk <= VK_F10) {
            return 0x3Bu + (a_vk - VK_F1);
        }
        switch (a_vk) {
        case VK_F11:    return 0x57u;
        case VK_F12:    return 0x58u;
        case VK_ESCAPE: return 0x01u;
        case VK_TAB:    return 0x0Fu;
        case VK_BACK:   return 0x0Eu;
        case VK_RETURN: return 0x1Cu;
        case VK_SPACE:  return 0x39u;
        case VK_OEM_3:  return 0x29u;
        case VK_INSERT: return 0xD2u;
        case VK_DELETE: return 0xD3u;
        case VK_HOME:   return 0xC7u;
        case VK_END:    return 0xCFu;
        case VK_PRIOR:  return 0xC9u;
        case VK_NEXT:   return 0xD1u;
        default:
            return static_cast<std::uint32_t>(MapVirtualKeyW(a_vk, MAPVK_VK_TO_VSC));
        }
    }

    std::uint32_t Config::DXScanCodeToVirtualKey(std::uint32_t a_scanCode)
    {
        if (a_scanCode >= 0x3Bu && a_scanCode <= 0x44u) {
            return VK_F1 + (a_scanCode - 0x3Bu);
        }
        switch (a_scanCode) {
        case 0x57u: return VK_F11;
        case 0x58u: return VK_F12;
        case 0x01u: return VK_ESCAPE;
        case 0x0Fu: return VK_TAB;
        case 0x0Eu: return VK_BACK;
        case 0x1Cu: return VK_RETURN;
        case 0x39u: return VK_SPACE;
        case 0x29u: return VK_OEM_3;
        case 0xD2u: return VK_INSERT;
        case 0xD3u: return VK_DELETE;
        case 0xC7u: return VK_HOME;
        case 0xCFu: return VK_END;
        case 0xC9u: return VK_PRIOR;
        case 0xD1u: return VK_NEXT;
        default: {
            const auto vk = static_cast<std::uint32_t>(MapVirtualKeyW(a_scanCode & 0x7Fu, MAPVK_VSC_TO_VK_EX));
            return vk != 0 ? vk : 0;
        }
        }
    }
}
