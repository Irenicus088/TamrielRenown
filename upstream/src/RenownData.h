// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

namespace TamrielRenown
{
    enum class HoldId : std::uint8_t
    {
        Whiterun = 0,
        Eastmarch,
        Haafingar,
        Hjaalmarch,
        Pale,
        Reach,
        Rift,
        Falkreath,
        Winterhold,
        Solstheim,
        Count
    };

    inline constexpr std::size_t kHoldCount  = static_cast<std::size_t>(HoldId::Count);
    inline constexpr std::size_t kTitleCount = 16;

    enum class AlignmentArchetype : std::uint8_t
    {
        UnknownWanderer = 0,
        PromisingSellsword,
        FolkHero,
        ParagonOfTheNine,
        LivingLegend,
        PettyCutpurse,
        NotoriousOutlaw,
        DreadScourge,
        NightmareOfSkyrim,
        GrayMercenary,
        RuthlessAntiHero,
        ShadowWarlord,
        Count
    };

    enum class HoldRank : std::uint8_t
    {
        ReviledOutlaw = 0,
        SuspectedCriminal,
        DistrustedOutsider,
        Stranger,
        TrustedAlly,
        HonoredProtector,
        ReveredChampion
    };

    enum class TitleId : std::uint8_t
    {
        Dragonslayer = 0,
        BaneOfWyrms,
        HarbingerOfJorrvaskr,
        ArchMageOfWinterhold,
        NightingaleOfShadows,
        ListenerOfSithis,
        ChampionOfDawnguard,
        LordOfVolkihar,
        DaedricHarbinger,
        BaneOfTheUndead,
        ForswornScourge,
        ThaneOfTheRealms,
        ImperialLegate,
        StormcloakChampion,
        SaviorOfSolstheim,
        HighMagnateOfTamriel,
        Count
    };

    struct TitleDef
    {
        TitleId     id;
        const char* name;
        const char* unlockRule;
        const char* flavorQuote;
        bool        isDark;
    };

    inline constexpr std::array<TitleDef, kTitleCount> kTitleCatalog = {{
        { TitleId::Dragonslayer,         "Dragonslayer",            "Slay 3 Dragons or complete Dragon Rising",           "Songs of your Thu'um echo in every mead hall.", false },
        { TitleId::BaneOfWyrms,          "Bane of the Wyrms",       "Slay 12 Dragons or defeat Alduin",                   "Even the skies bow when your shadow crosses the peaks.", false },
        { TitleId::HarbingerOfJorrvaskr, "Harbinger of Jorrvaskr",  "Lead or serve honorably among the Companions",       "Steel, honor, and the fierce spirit of Ysgramor.", false },
        { TitleId::ArchMageOfWinterhold, "Arch-Mage of Winterhold", "Master the College of Winterhold",                   "Arcane scholars speak your name with quiet awe.", false },
        { TitleId::NightingaleOfShadows, "Nightingale of Shadows",  "Rise through the Thieves Guild & Nocturnal's oath",  "Locked coffers open at the whisper of your approach.", true },
        { TitleId::ListenerOfSithis,     "Listener of the Night",   "Walk the bloody path of the Dark Brotherhood",       "Even Jarls check behind their tapestries at night.", true },
        { TitleId::ChampionOfDawnguard,  "Champion of the Dawn",    "Stand with the Dawnguard against the Volkihar",      "Sunlight breaks where your silver blade is drawn.", false },
        { TitleId::LordOfVolkihar,       "Lord of Castle Volkihar", "Claim ancient blood dominion over the night",        "Villagers bolt their shutters when twilight falls.", true },
        { TitleId::DaedricHarbinger,     "Daedric Harbinger",       "Complete 3 or more Daedric Prince pacts",            "Oblivion's princes watch your mortal steps closely.", true },
        { TitleId::BaneOfTheUndead,      "Bane of the Undead",      "Slay 25+ Draugr, Vampires, or restless dead",        "Priests of Arkay bless your name in every Hall of the Dead.", false },
        { TitleId::ForswornScourge,      "Scourge of the Reach",    "Slay 20+ Forsworn or secure Reach strongholds",      "Markarth's silver caravans travel safer under your banner.", false },
        { TitleId::ThaneOfTheRealms,     "Paragon of Three Holds",  "Reach Honored Protector (+40) in 3+ Holds",          "Every Steward keeps a seat ready at the Jarl's table.", false },
        { TitleId::ImperialLegate,       "Pillar of the Legion",    "Swear allegiance to the Imperial Legion",            "Solitude salutes; Windhelm mutters in the snow.", false },
        { TitleId::StormcloakChampion,   "Champion of Skyrim",      "Swear allegiance to Ulfric's Stormcloaks",           "Windhelm raises horns; Imperial garrisons narrow their eyes.", false },
        { TitleId::SaviorOfSolstheim,    "Savior of Solstheim",     "Defeat Miraak or save Raven Rock on Solstheim",      "House Redoran honors your name across the Sea of Ghosts.", false },
        { TitleId::HighMagnateOfTamriel, "High Magnate of Tamriel", "Pair with Tamriel Estates or Skyrim Exchange",       "Gold and renown answer equally to your seal.", false }
    }};

    struct HoldRenownState
    {
        float        standing        = 0.0f;  // -100.0 .. +100.0
        std::int32_t lastSeenBounty  = 0;
        std::int32_t dragonsSlain    = 0;
        std::int32_t dungeonsCleared = 0;
        std::int32_t crimesRecorded  = 0;
    };

    struct ChronicleEntry
    {
        float        gameDay = 0.0f;
        std::uint8_t kind    = 0;  // 0=Info, 1=Fame, 2=Infamy, 3=Title, 4=Penance, 5=Rumor
        std::string  text;
    };

    struct PassiveAuraBreakdown
    {
        bool         active        = false;
        bool         hoodedDisguise = false;
        float        speechDelta   = 0.0f;
        float        sneakDelta    = 0.0f;
        float        pickpocketDelta = 0.0f;
        float        shoutMultDelta = 0.0f;  // Negative = faster cooldown (e.g. -0.10 = 10% faster)
        std::string  summary;
    };

    struct HoldSnapshotRow
    {
        HoldId       hold            = HoldId::Whiterun;
        float        standing        = 0.0f;
        HoldRank     rank            = HoldRank::Stranger;
        std::int32_t liveBounty      = 0;
        std::int32_t dragonsSlain    = 0;
        std::int32_t dungeonsCleared = 0;
        std::int32_t crimesRecorded  = 0;
        bool         playerHere      = false;
        const char*  politicsNote    = "";
    };

    struct UISnapshot
    {
        float              currentGameDay       = 0.0f;
        HoldId             currentHold          = HoldId::Whiterun;
        bool               inKnownHold          = false;
        std::int32_t       playerGold           = 0;
        bool               wearingDisguiseHood  = false;

        float              fame                 = 0.0f;
        float              infamy               = 0.0f;
        AlignmentArchetype archetype            = AlignmentArchetype::UnknownWanderer;
        std::int8_t        selectedTitleIdx     = -1;  // -1 = Auto Archetype
        std::uint32_t      unlockedTitleMask    = 0;
        std::int32_t       unlockedTitleCount   = 0;

        std::int32_t       dragonsSlain         = 0;
        std::int32_t       undeadSlain          = 0;
        std::int32_t       banditsSlain         = 0;
        std::int32_t       forswornSlain        = 0;
        std::int32_t       dungeonsCleared      = 0;
        std::int32_t       daedricPacts         = 0;
        std::int32_t       questsCredited       = 0;
        std::int32_t       donationsMade        = 0;

        bool               inCompanions         = false;
        bool               inCollege            = false;
        bool               inThievesGuild       = false;
        bool               inDarkBrotherhood    = false;
        bool               inImperial           = false;
        bool               inStormcloaks        = false;
        bool               inDawnguard          = false;
        bool               inVolkihar           = false;
        bool               isWerewolf           = false;

        bool               estatesModLoaded     = false;
        bool               exchangeModLoaded    = false;
        bool               retroSyncCompleted   = false;

        std::int32_t       charityCost          = 0;
        std::int32_t       balladCost           = 0;

        PassiveAuraBreakdown                aura{};
        std::array<HoldSnapshotRow, kHoldCount> holds{};
        std::vector<ChronicleEntry>         chronicle{};
    };

    inline constexpr const char* GetHoldName(HoldId a_hold) noexcept
    {
        switch (a_hold) {
        case HoldId::Whiterun:   return "Whiterun";
        case HoldId::Eastmarch:  return "Eastmarch";
        case HoldId::Haafingar:  return "Haafingar";
        case HoldId::Hjaalmarch: return "Hjaalmarch";
        case HoldId::Pale:       return "The Pale";
        case HoldId::Reach:      return "The Reach";
        case HoldId::Rift:       return "The Rift";
        case HoldId::Falkreath:  return "Falkreath";
        case HoldId::Winterhold: return "Winterhold";
        case HoldId::Solstheim:  return "Solstheim";
        default:                 return "Skyrim";
        }
    }

    inline constexpr const char* GetHoldCapital(HoldId a_hold) noexcept
    {
        switch (a_hold) {
        case HoldId::Whiterun:   return "Whiterun";
        case HoldId::Eastmarch:  return "Windhelm";
        case HoldId::Haafingar:  return "Solitude";
        case HoldId::Hjaalmarch: return "Morthal";
        case HoldId::Pale:       return "Dawnstar";
        case HoldId::Reach:      return "Markarth";
        case HoldId::Rift:       return "Riften";
        case HoldId::Falkreath:  return "Falkreath";
        case HoldId::Winterhold: return "Winterhold";
        case HoldId::Solstheim:  return "Raven Rock";
        default:                 return "Tamriel";
        }
    }

    inline constexpr HoldRank StandingToHoldRank(float a_standing) noexcept
    {
        if (a_standing <= -60.0f) return HoldRank::ReviledOutlaw;
        if (a_standing <= -25.0f) return HoldRank::SuspectedCriminal;
        if (a_standing <= -10.0f) return HoldRank::DistrustedOutsider;
        if (a_standing <   15.0f) return HoldRank::Stranger;
        if (a_standing <   40.0f) return HoldRank::TrustedAlly;
        if (a_standing <   75.0f) return HoldRank::HonoredProtector;
        return HoldRank::ReveredChampion;
    }

    inline constexpr const char* GetHoldRankName(HoldRank a_rank) noexcept
    {
        switch (a_rank) {
        case HoldRank::ReviledOutlaw:      return "Reviled Outlaw";
        case HoldRank::SuspectedCriminal:  return "Suspected Criminal";
        case HoldRank::DistrustedOutsider: return "Distrusted Outsider";
        case HoldRank::Stranger:           return "Stranger";
        case HoldRank::TrustedAlly:        return "Trusted Ally";
        case HoldRank::HonoredProtector:   return "Honored Protector";
        case HoldRank::ReveredChampion:    return "Revered Champion";
        default:                           return "Stranger";
        }
    }

    inline constexpr const char* GetArchetypeName(AlignmentArchetype a_arch) noexcept
    {
        switch (a_arch) {
        case AlignmentArchetype::UnknownWanderer:    return "Unknown Wanderer";
        case AlignmentArchetype::PromisingSellsword: return "Promising Sellsword";
        case AlignmentArchetype::FolkHero:           return "Folk Hero of the Holds";
        case AlignmentArchetype::ParagonOfTheNine:   return "Paragon of the Nine";
        case AlignmentArchetype::LivingLegend:       return "Living Legend of Tamriel";
        case AlignmentArchetype::PettyCutpurse:      return "Petty Cutpurse";
        case AlignmentArchetype::NotoriousOutlaw:    return "Notorious Outlaw";
        case AlignmentArchetype::DreadScourge:       return "Dread Scourge of Skyrim";
        case AlignmentArchetype::NightmareOfSkyrim:  return "Nightmare of the Nine Holds";
        case AlignmentArchetype::GrayMercenary:      return "Morally Gray Mercenary";
        case AlignmentArchetype::RuthlessAntiHero:   return "Ruthless Anti-Hero";
        case AlignmentArchetype::ShadowWarlord:      return "Champion of Shadows";
        default:                                     return "Unknown Wanderer";
        }
    }

    inline constexpr const char* GetArchetypeDesc(AlignmentArchetype a_arch) noexcept
    {
        switch (a_arch) {
        case AlignmentArchetype::UnknownWanderer:
            return "Your name is scarcely whispered outside roadside taverns — your legend is yet unwritten.";
        case AlignmentArchetype::PromisingSellsword:
            return "Local guards and innkeepers recognize you as a capable blade who keeps the roads clear.";
        case AlignmentArchetype::FolkHero:
            return "Commoners toast your name across Skyrim's taverns for defending the Holds from beasts and brigands.";
        case AlignmentArchetype::ParagonOfTheNine:
            return "Stewards, merchants, and Jarls hold you in deep esteem — your word carries swift authority.";
        case AlignmentArchetype::LivingLegend:
            return "Bards sing ballads of your heroic deeds from Solitude to Solstheim. A mythic force of light.";
        case AlignmentArchetype::PettyCutpurse:
            return "Shopkeepers keep a cautious eye on their shelves whenever you step across the threshold.";
        case AlignmentArchetype::NotoriousOutlaw:
            return "Bounty notices bear your likeness; underworld fences respect your nerve while honest folk step aside.";
        case AlignmentArchetype::DreadScourge:
            return "Fear precedes you through city gates. Shadows welcome you, while law-abiding Holds recoil.";
        case AlignmentArchetype::NightmareOfSkyrim:
            return "A terrifying legend of blood, shadow, and broken laws — revered by killers, dreaded by every Hold.";
        case AlignmentArchetype::GrayMercenary:
            return "Hero to some, menace to others — everyone knows your loyalty follows coin and ambition.";
        case AlignmentArchetype::RuthlessAntiHero:
            return "You save Skyrim on your own ruthless terms; citizens admire your power yet tremble at your methods.";
        case AlignmentArchetype::ShadowWarlord:
            return "Both grand protector and ruthless shadow sovereign — bards know not whether to cheer or pray.";
        default:
            return "";
        }
    }
}
