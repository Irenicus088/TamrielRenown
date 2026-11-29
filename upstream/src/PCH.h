// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>

#include <d3d11.h>
#include <dxgi.h>
#include <windows.h>

#include <imgui.h>
#include <imgui_impl_dx11.h>

#include <nlohmann/json.hpp>
#include <spdlog/sinks/basic_file_sink.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std::literals;

namespace TamrielRenown
{
    inline constexpr std::uint32_t kCosaveUniqueID    = 'TMRN';
    inline constexpr std::uint32_t kCosaveStateRecord = 'RNW1';
    inline constexpr std::uint32_t kCosaveVersion     = 1;

    // 100% Binary-verified directly against Skyrim.esm, Dawnguard.esm, and Dragonborn.esm
    namespace FormIDs
    {
        inline constexpr RE::FormID kGold001               = 0x0000000F;
        inline constexpr RE::FormID kPlayerRef             = 0x00000014;

        // 9 Hold Locations (Skyrim.esm LCTN)
        inline constexpr RE::FormID kLocWhiterunHold       = 0x00016772;
        inline constexpr RE::FormID kLocEastmarchHold      = 0x0001676A;
        inline constexpr RE::FormID kLocHaafingarHold      = 0x00016770;
        inline constexpr RE::FormID kLocHjaalmarchHold     = 0x0001676E;
        inline constexpr RE::FormID kLocPaleHold           = 0x0001676D;
        inline constexpr RE::FormID kLocReachHold          = 0x00016769;
        inline constexpr RE::FormID kLocRiftHold           = 0x0001676C;
        inline constexpr RE::FormID kLocFalkreathHold      = 0x0001676F;
        inline constexpr RE::FormID kLocWinterholdHold     = 0x0001676B;

        // 9 Hold Crime Factions (Skyrim.esm FACT)
        inline constexpr RE::FormID kCrimeWhiterun         = 0x000267EA;
        inline constexpr RE::FormID kCrimeEastmarch        = 0x000267E3;
        inline constexpr RE::FormID kCrimeHaafingar        = 0x00029DB0;
        inline constexpr RE::FormID kCrimeHjaalmarch       = 0x0002816D;
        inline constexpr RE::FormID kCrimePale             = 0x0002816E;
        inline constexpr RE::FormID kCrimeReach            = 0x0002816C;
        inline constexpr RE::FormID kCrimeRift             = 0x0002816B;
        inline constexpr RE::FormID kCrimeFalkreath        = 0x00028170;
        inline constexpr RE::FormID kCrimeWinterhold       = 0x0002816F;

        // Major Factions (Skyrim.esm FACT)
        inline constexpr RE::FormID kFacCompanions         = 0x00048362;
        inline constexpr RE::FormID kFacCollege            = 0x0001F259;
        inline constexpr RE::FormID kFacThievesGuild       = 0x00029DA9;
        inline constexpr RE::FormID kFacDarkBrotherhood    = 0x0001BDB3;
        inline constexpr RE::FormID kFacCWImperial         = 0x0002BF9A;
        inline constexpr RE::FormID kFacCWStormcloak       = 0x0002BF9B;
        inline constexpr RE::FormID kFacBandit             = 0x0001BCC0;
        inline constexpr RE::FormID kFacForsworn           = 0x00043599;
        inline constexpr RE::FormID kFacVampire            = 0x00027242;
        inline constexpr RE::FormID kFacPlayerWerewolf     = 0x00091822;

        // Major Vanilla Quests (Skyrim.esm QUST)
        inline constexpr RE::FormID kQstMQ104              = 0x0002610C;  // Dragon Rising
        inline constexpr RE::FormID kQstMQ305              = 0x00046EF2;  // Dragonslayer (Alduin)
        inline constexpr RE::FormID kQstC06                = 0x0001CEF6;  // Glory of the Dead (Companions)
        inline constexpr RE::FormID kQstMG08               = 0x0001F258;  // Eye of Magnus (College)
        inline constexpr RE::FormID kQstTG09               = 0x00021555;  // Darkness Returns (Thieves Guild)
        inline constexpr RE::FormID kQstDB10               = 0x0003CEDA;  // Death Incarnate
        inline constexpr RE::FormID kQstDB11               = 0x0001EA59;  // Hail Sithis! (Dark Brotherhood)

        // Daedric Prince Quests (Skyrim.esm QUST)
        inline constexpr RE::FormID kQstDA01               = 0x00028AD6;  // Azura
        inline constexpr RE::FormID kQstDA02               = 0x0004D8D6;  // Boethiah
        inline constexpr RE::FormID kQstDA03               = 0x0001BFC4;  // Clavicus Vile
        inline constexpr RE::FormID kQstDA04               = 0x0002D512;  // Hermaeus Mora
        inline constexpr RE::FormID kQstDA05               = 0x0002A49A;  // Hircine
        inline constexpr RE::FormID kQstDA06               = 0x0003B681;  // Malacath
        inline constexpr RE::FormID kQstDA07               = 0x000240B8;  // Mehrunes Dagon
        inline constexpr RE::FormID kQstDA08               = 0x0004A37B;  // Mephala
        inline constexpr RE::FormID kQstDA09               = 0x0004E4E1;  // Meridia (Heroic!)
        inline constexpr RE::FormID kQstDA10               = 0x00022F08;  // Molag Bal
        inline constexpr RE::FormID kQstDA11               = 0x0002C358;  // Namira
        inline constexpr RE::FormID kQstDA13               = 0x0008998D;  // Peryite
        inline constexpr RE::FormID kQstDA14               = 0x0001BB9B;  // Sanguine
        inline constexpr RE::FormID kQstDA15               = 0x0002AC68;  // Sheogorath
        inline constexpr RE::FormID kQstDA16               = 0x000242AF;  // Vaermina (Dawnstar)

        // DLC Local FormIDs (soft-resolved via TESDataHandler::LookupForm)
        inline constexpr RE::FormID kDLC1HunterFacLocal    = 0x003375;    // Dawnguard.esm
        inline constexpr RE::FormID kDLC1VampireFacLocal   = 0x003376;    // Dawnguard.esm
        inline constexpr RE::FormID kDLC1VQ08Local         = 0x007C25;    // Dawnguard.esm (Kindred Judgment)

        inline constexpr RE::FormID kDLC2LocSolstheimLocal = 0x016E2A;    // Dragonborn.esm
        inline constexpr RE::FormID kDLC2CrimeRavenLocal   = 0x018279;    // Dragonborn.esm
        inline constexpr RE::FormID kDLC2MQ06Local         = 0x0179D7;    // Dragonborn.esm (Miraak)
        inline constexpr RE::FormID kDLC2RR02Local         = 0x018B14;    // Dragonborn.esm (Served Cold)

        // Keywords (Skyrim.esm KYWD)
        inline constexpr RE::FormID kKwActorTypeDragon     = 0x00035D59;
        inline constexpr RE::FormID kKwActorTypeUndead     = 0x00013796;
        inline constexpr RE::FormID kKwActorTypeDaedra     = 0x00013797;
        inline constexpr RE::FormID kKwActorTypeNPC        = 0x00013794;
        inline constexpr RE::FormID kKwLocTypeCity         = 0x00013168;
        inline constexpr RE::FormID kKwLocTypeTown         = 0x00013166;
        inline constexpr RE::FormID kKwLocTypeInn          = 0x0001CB87;
        inline constexpr RE::FormID kKwLocTypeDungeon      = 0x000130DB;
        inline constexpr RE::FormID kKwLocTypeClearable    = 0x000F5E80;
        inline constexpr RE::FormID kKwLocTypeMine         = 0x00018EF1;
        inline constexpr RE::FormID kKwArmorHelmet         = 0x0006C0EE;
        inline constexpr RE::FormID kKwClothingHead        = 0x0010CD11;
    }
}
