// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "RenownManager.h"
#include "Config.h"
#include "RenownUI.h"

namespace TamrielRenown
{
    namespace
    {
        constexpr std::size_t kMaxChronicleEntries = 64;
        constexpr float       kDailyMinorKillFameCap = 12.0f;

        struct TxGuard
        {
            std::atomic<bool>& flag;
            explicit TxGuard(std::atomic<bool>& a_f) noexcept : flag(a_f) {}
            ~TxGuard() noexcept { flag.store(false, std::memory_order_release); }
        };

        std::string FormatGoldSimple(std::int64_t a_val)
        {
            const bool neg = a_val < 0;
            std::uint64_t absVal = static_cast<std::uint64_t>(neg ? -a_val : a_val);
            std::string raw = std::to_string(absVal);
            std::string out;
            if (neg) out.push_back('-');
            const std::size_t n = raw.size();
            for (std::size_t i = 0; i < n; ++i) {
                if (i > 0 && ((n - i) % 3 == 0)) out.push_back(',');
                out.push_back(raw[i]);
            }
            out.push_back('g');
            return out;
        }

        bool IsImperialHold(HoldId a_hold) noexcept
        {
            return a_hold == HoldId::Haafingar || a_hold == HoldId::Whiterun ||
                   a_hold == HoldId::Reach     || a_hold == HoldId::Falkreath ||
                   a_hold == HoldId::Hjaalmarch;
        }

        bool IsStormcloakHold(HoldId a_hold) noexcept
        {
            return a_hold == HoldId::Eastmarch || a_hold == HoldId::Rift ||
                   a_hold == HoldId::Pale      || a_hold == HoldId::Winterhold;
        }

        bool WriteString(SKSE::SerializationInterface* a_intfc, const std::string& a_str)
        {
            const std::uint32_t len = static_cast<std::uint32_t>(std::min<std::size_t>(a_str.size(), 512));
            if (!a_intfc->WriteRecordData(len)) return false;
            return len == 0 || a_intfc->WriteRecordData(a_str.data(), len);
        }

        bool ReadString(SKSE::SerializationInterface* a_intfc, std::string& a_out)
        {
            std::uint32_t len = 0;
            if (!a_intfc->ReadRecordData(len)) return false;
            if (len > 1024) return false;
            a_out.assign(len, '\0');
            return len == 0 || a_intfc->ReadRecordData(a_out.data(), len);
        }
    }

    RenownManager& RenownManager::GetSingleton() noexcept
    {
        static RenownManager instance;
        return instance;
    }

    void RenownManager::InitializeForms()
    {
        _goldForm = RE::TESForm::LookupByID<RE::TESBoundObject>(FormIDs::kGold001);

        _holdLocations[static_cast<std::size_t>(HoldId::Whiterun)]   = RE::TESForm::LookupByID<RE::BGSLocation>(FormIDs::kLocWhiterunHold);
        _holdLocations[static_cast<std::size_t>(HoldId::Eastmarch)]  = RE::TESForm::LookupByID<RE::BGSLocation>(FormIDs::kLocEastmarchHold);
        _holdLocations[static_cast<std::size_t>(HoldId::Haafingar)]  = RE::TESForm::LookupByID<RE::BGSLocation>(FormIDs::kLocHaafingarHold);
        _holdLocations[static_cast<std::size_t>(HoldId::Hjaalmarch)] = RE::TESForm::LookupByID<RE::BGSLocation>(FormIDs::kLocHjaalmarchHold);
        _holdLocations[static_cast<std::size_t>(HoldId::Pale)]       = RE::TESForm::LookupByID<RE::BGSLocation>(FormIDs::kLocPaleHold);
        _holdLocations[static_cast<std::size_t>(HoldId::Reach)]      = RE::TESForm::LookupByID<RE::BGSLocation>(FormIDs::kLocReachHold);
        _holdLocations[static_cast<std::size_t>(HoldId::Rift)]       = RE::TESForm::LookupByID<RE::BGSLocation>(FormIDs::kLocRiftHold);
        _holdLocations[static_cast<std::size_t>(HoldId::Falkreath)]  = RE::TESForm::LookupByID<RE::BGSLocation>(FormIDs::kLocFalkreathHold);
        _holdLocations[static_cast<std::size_t>(HoldId::Winterhold)] = RE::TESForm::LookupByID<RE::BGSLocation>(FormIDs::kLocWinterholdHold);

        _holdCrimeFactions[static_cast<std::size_t>(HoldId::Whiterun)]   = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kCrimeWhiterun);
        _holdCrimeFactions[static_cast<std::size_t>(HoldId::Eastmarch)]  = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kCrimeEastmarch);
        _holdCrimeFactions[static_cast<std::size_t>(HoldId::Haafingar)]  = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kCrimeHaafingar);
        _holdCrimeFactions[static_cast<std::size_t>(HoldId::Hjaalmarch)] = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kCrimeHjaalmarch);
        _holdCrimeFactions[static_cast<std::size_t>(HoldId::Pale)]       = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kCrimePale);
        _holdCrimeFactions[static_cast<std::size_t>(HoldId::Reach)]      = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kCrimeReach);
        _holdCrimeFactions[static_cast<std::size_t>(HoldId::Rift)]       = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kCrimeRift);
        _holdCrimeFactions[static_cast<std::size_t>(HoldId::Falkreath)]  = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kCrimeFalkreath);
        _holdCrimeFactions[static_cast<std::size_t>(HoldId::Winterhold)] = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kCrimeWinterhold);

        _facCompanions      = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kFacCompanions);
        _facCollege         = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kFacCollege);
        _facThieves         = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kFacThievesGuild);
        _facDarkBrotherhood = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kFacDarkBrotherhood);
        _facCWImperial      = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kFacCWImperial);
        _facCWStormcloak    = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kFacCWStormcloak);
        _facBandit          = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kFacBandit);
        _facForsworn        = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kFacForsworn);
        _facVampire         = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kFacVampire);
        _facPlayerWerewolf  = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kFacPlayerWerewolf);

        _kwDragon       = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwActorTypeDragon);
        _kwUndead       = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwActorTypeUndead);
        _kwDaedra       = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwActorTypeDaedra);
        _kwNPC          = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwActorTypeNPC);
        _kwLocCity      = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwLocTypeCity);
        _kwLocTown      = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwLocTypeTown);
        _kwLocInn       = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwLocTypeInn);
        _kwLocDungeon   = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwLocTypeDungeon);
        _kwLocClearable = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwLocTypeClearable);
        _kwLocMine      = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwLocTypeMine);
        _kwArmorHelmet  = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwArmorHelmet);
        _kwClothingHead = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwClothingHead);

        _questMilestones.clear();
        auto addQ = [&](RE::TESQuest* q, const char* nm, float f, float inf, std::int8_t hIdx, float hDelta, bool darkDae = false, bool dgSplit = false) {
            if (q) {
                _questMilestones.push_back({ q, nm, f, inf, hIdx, hDelta, darkDae, dgSplit });
            }
        };

        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstMQ104), "Dragon Rising",             25.0f,   0.0f, static_cast<std::int8_t>(HoldId::Whiterun),   18.0f);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstMQ305), "Dragonslayer (Alduin)",    140.0f,   0.0f, -1,                                           25.0f);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstC06),   "Glory of the Dead",         70.0f,   0.0f, static_cast<std::int8_t>(HoldId::Whiterun),   22.0f);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstMG08),  "The Eye of Magnus",         70.0f,   0.0f, static_cast<std::int8_t>(HoldId::Winterhold), 25.0f);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstTG09),  "Darkness Returns",          15.0f,  55.0f, static_cast<std::int8_t>(HoldId::Rift),      -12.0f);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDB10),  "Death Incarnate",            0.0f,  65.0f, -2,                                            0.0f);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDB11),  "Hail Sithis!",               0.0f, 110.0f, static_cast<std::int8_t>(HoldId::Haafingar), -22.0f);

        // Daedric Quests (Meridia / Azura / Dawnstar Nightmare = heroic; dark pacts = Infamy)
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA09),  "The Break of Dawn",         35.0f,   0.0f, static_cast<std::int8_t>(HoldId::Haafingar),  12.0f);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA01),  "The Black Star",            25.0f,   0.0f, static_cast<std::int8_t>(HoldId::Winterhold), 10.0f);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA16),  "Waking Nightmare",          25.0f,   0.0f, static_cast<std::int8_t>(HoldId::Pale),       20.0f);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA02),  "Boethiah's Calling",         0.0f,  26.0f, -2, 0.0f, true);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA03),  "A Daedra's Best Friend",     0.0f,  16.0f, -2, 0.0f, true);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA04),  "Discerning the Transmundane",0.0f,  22.0f, -2, 0.0f, true);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA05),  "Ill Met by Moonlight",       0.0f,  22.0f, -2, 0.0f, true);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA06),  "The Cursed Tribe",          10.0f,  14.0f, -2, 0.0f, true);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA07),  "Pieces of the Past",         0.0f,  26.0f, -2, 0.0f, true);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA08),  "The Whispering Door",        0.0f,  24.0f, -2, 0.0f, true);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA10),  "The House of Horrors",       0.0f,  30.0f, static_cast<std::int8_t>(HoldId::Reach),     -10.0f, true);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA11),  "The Taste of Death",         0.0f,  32.0f, static_cast<std::int8_t>(HoldId::Reach),     -12.0f, true);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA13),  "The Only Cure",              0.0f,  20.0f, -2, 0.0f, true);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA14),  "A Night to Remember",        8.0f,  14.0f, -2, 0.0f, true);
        addQ(RE::TESForm::LookupByID<RE::TESQuest>(FormIDs::kQstDA15),  "The Mind of Madness",        0.0f,  18.0f, -2, 0.0f, true);

        if (auto* dh = RE::TESDataHandler::GetSingleton()) {
            _facDLC1Hunter  = dh->LookupForm<RE::TESFaction>(FormIDs::kDLC1HunterFacLocal, "Dawnguard.esm");
            _facDLC1Vampire = dh->LookupForm<RE::TESFaction>(FormIDs::kDLC1VampireFacLocal, "Dawnguard.esm");
            addQ(dh->LookupForm<RE::TESQuest>(FormIDs::kDLC1VQ08Local, "Dawnguard.esm"),
                "Kindred Judgment", 90.0f, 0.0f, -1, 12.0f, false, true);

            _holdLocations[static_cast<std::size_t>(HoldId::Solstheim)] =
                dh->LookupForm<RE::BGSLocation>(FormIDs::kDLC2LocSolstheimLocal, "Dragonborn.esm");
            _holdCrimeFactions[static_cast<std::size_t>(HoldId::Solstheim)] =
                dh->LookupForm<RE::TESFaction>(FormIDs::kDLC2CrimeRavenLocal, "Dragonborn.esm");
            addQ(dh->LookupForm<RE::TESQuest>(FormIDs::kDLC2MQ06Local, "Dragonborn.esm"),
                "At the Summit of Apocrypha", 110.0f, 0.0f, static_cast<std::int8_t>(HoldId::Solstheim), 32.0f);
            addQ(dh->LookupForm<RE::TESQuest>(FormIDs::kDLC2RR02Local, "Dragonborn.esm"),
                "Served Cold", 45.0f, 0.0f, static_cast<std::int8_t>(HoldId::Solstheim), 25.0f);
        }

        _estatesModLoaded  = (GetModuleHandleW(L"TamrielEstates.dll") != nullptr);
        _exchangeModLoaded = (GetModuleHandleW(L"SkyrimExchange.dll") != nullptr);

        SKSE::log::info("TamrielRenown: Resolved {} quest milestones, 10 Holds, SisterMods(Estates={}, Exchange={}).",
            _questMilestones.size(), _estatesModLoaded, _exchangeModLoaded);
    }

    void RenownManager::ClearStateUnlocked()
    {
        _fame               = 0.0f;
        _infamy             = 0.0f;
        _selectedTitleIdx   = -1;
        _unlockedTitleMask  = 0;
        _dragonsSlain       = 0;
        _undeadSlain        = 0;
        _banditsSlain       = 0;
        _forswornSlain      = 0;
        _dungeonsCleared    = 0;
        _daedricPacts       = 0;
        _donationsMade      = 0;
        _retroSyncCompleted = false;
        _dailyKillFameDay   = -1.0f;
        _dailyKillFameAccum = 0.0f;
        for (auto& h : _holds) h = HoldRenownState{};
        _creditedLocations.clear();
        _creditedQuests.clear();
        _chronicle.clear();
        _appliedSpeechDelta     = 0.0f;
        _appliedSneakDelta      = 0.0f;
        _appliedPickpocketDelta = 0.0f;
        _appliedShoutMultDelta  = 0.0f;
        _hasRumorWallTime       = false;
        _lastRumorHold          = HoldId::Count;
    }

    void RenownManager::ResetToNewGame()
    {
        std::scoped_lock lock(_mutex);
        ClearStateUnlocked();
    }

    void RenownManager::ResetStateForRevert()
    {
        std::scoped_lock lock(_mutex);
        ClearStateUnlocked();
    }

    void RenownManager::OnGameLoadedOrStarted()
    {
        _estatesModLoaded  = (GetModuleHandleW(L"TamrielEstates.dll") != nullptr);
        _exchangeModLoaded = (GetModuleHandleW(L"SkyrimExchange.dll") != nullptr);

        // Seed lastSeenBounty so loading an existing save doesn't double-penalize pre-existing bounties
        std::array<std::int32_t, kHoldCount> initBounties{};
        for (std::size_t h = 0; h < kHoldCount; ++h) {
            initBounties[h] = QueryHoldBounty(static_cast<HoldId>(h));
        }
        bool needRetro = false;
        {
            std::scoped_lock lock(_mutex);
            if (!_retroSyncCompleted) {
                for (std::size_t h = 0; h < kHoldCount; ++h) {
                    _holds[h].lastSeenBounty = initBounties[h];
                }
                needRetro = Config::GetSingleton().enableRetroactiveSync;
            }
        }
        if (needRetro) {
            RunRetroactiveQuestAndFactionSync(false);
        } else {
            PollBountiesAndQuests(false);
        }
        RefreshPassiveAurasIfSafe();
        RebuildUISnapshot();
    }

    AlignmentArchetype RenownManager::ComputeArchetype(float a_fame, float a_infamy) noexcept
    {
        if (a_fame < 25.0f && a_infamy < 25.0f) return AlignmentArchetype::UnknownWanderer;

        // Dual high Fame & Infamy (Morally Gray / Anti-Hero / Shadow Warlord)
        if (a_fame >= 250.0f && a_infamy >= 250.0f) return AlignmentArchetype::ShadowWarlord;
        if (a_fame >= 160.0f && a_infamy >= 110.0f && a_fame >= a_infamy * 0.75f) return AlignmentArchetype::RuthlessAntiHero;
        if (a_fame >= 60.0f  && a_infamy >= 60.0f  && std::fabs(a_fame - a_infamy) < std::max(a_fame, a_infamy) * 0.45f) {
            return AlignmentArchetype::GrayMercenary;
        }

        if (a_fame >= a_infamy) {
            if (a_fame >= 500.0f) return AlignmentArchetype::LivingLegend;
            if (a_fame >= 250.0f) return AlignmentArchetype::ParagonOfTheNine;
            if (a_fame >= 100.0f) return AlignmentArchetype::FolkHero;
            return AlignmentArchetype::PromisingSellsword;
        } else {
            if (a_infamy >= 500.0f) return AlignmentArchetype::NightmareOfSkyrim;
            if (a_infamy >= 250.0f) return AlignmentArchetype::DreadScourge;
            if (a_infamy >= 100.0f) return AlignmentArchetype::NotoriousOutlaw;
            return AlignmentArchetype::PettyCutpurse;
        }
    }

    float RenownManager::GetCurrentGameDay() const
    {
        if (auto* cal = RE::Calendar::GetSingleton()) {
            const float d = cal->GetDaysPassed();
            return std::isfinite(d) && d >= 0.0f ? d : 0.0f;
        }
        return 0.0f;
    }

    bool RenownManager::IsLocationInHold(const RE::BGSLocation* a_loc, HoldId a_hold) const
    {
        const auto* holdLoc = _holdLocations[static_cast<std::size_t>(a_hold)];
        if (!a_loc || !holdLoc) return false;
        const RE::BGSLocation* cur = a_loc;
        for (int depth = 0; cur && depth < 12; ++depth) {
            if (cur == holdLoc) return true;
            cur = cur->parentLoc;
        }
        return false;
    }

    std::optional<HoldId> RenownManager::ResolveHoldFromLocation(const RE::BGSLocation* a_loc) const
    {
        if (!a_loc) return std::nullopt;
        for (std::size_t h = 0; h < kHoldCount; ++h) {
            const auto hid = static_cast<HoldId>(h);
            if (IsLocationInHold(a_loc, hid)) return hid;
        }
        return std::nullopt;
    }

    std::optional<HoldId> RenownManager::DetectPlayerHold() const
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return std::nullopt;
        if (auto* loc = player->GetCurrentLocation()) {
            if (auto found = ResolveHoldFromLocation(loc)) return found;
        }
        if (auto* cell = player->GetParentCell()) {
            if (auto* loc = cell->GetLocation()) {
                if (auto found = ResolveHoldFromLocation(loc)) return found;
            }
        }
        return std::nullopt;
    }

    std::int32_t RenownManager::QueryHoldBounty(HoldId a_hold) const
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* fac = _holdCrimeFactions[static_cast<std::size_t>(a_hold)];
        if (!player || !fac) return 0;
        const std::uint32_t b = player->GetCrimeGoldValue(fac);
        return static_cast<std::int32_t>(std::min<std::uint32_t>(b, 1000000u));
    }

    std::int32_t RenownManager::QueryPlayerGold() const
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player || !_goldForm) return 0;
        return std::max<std::int32_t>(0, player->GetItemCount(_goldForm));
    }

    bool RenownManager::IsPlayerWearingDisguiseHood() const
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return false;

        using Slot = RE::BGSBipedObjectForm::BipedObjectSlot;
        auto checkSlot = [&](Slot a_slot) -> bool {
            if (auto* armor = player->GetWornArmor(a_slot)) {
                if ((_kwArmorHelmet && armor->HasKeyword(_kwArmorHelmet)) ||
                    (_kwClothingHead && armor->HasKeyword(_kwClothingHead))) {
                    return true;
                }
            }
            return false;
        };
        return checkSlot(Slot::kHead) || checkSlot(Slot::kHair) || checkSlot(Slot::kLongHair);
    }

    bool RenownManager::IsPlayerInHabitation() const
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return false;
        auto* loc = player->GetCurrentLocation();
        if (!loc) return false;
        return (_kwLocCity && loc->HasKeyword(_kwLocCity)) ||
               (_kwLocTown && loc->HasKeyword(_kwLocTown)) ||
               (_kwLocInn  && loc->HasKeyword(_kwLocInn));
    }

    void RenownManager::AddChronicleUnlocked(float a_day, std::uint8_t a_kind, std::string a_text)
    {
        _chronicle.push_back({ a_day, a_kind, std::move(a_text) });
        if (_chronicle.size() > kMaxChronicleEntries) {
            _chronicle.erase(_chronicle.begin(), _chronicle.begin() + static_cast<std::ptrdiff_t>(_chronicle.size() - kMaxChronicleEntries));
        }
    }

    void RenownManager::Notify(const std::string& a_msg) const
    {
        if (!Config::GetSingleton().enableNotifications || a_msg.empty()) return;
        RE::SendHUDMessage::ShowHUDMessage(a_msg.c_str());
    }

    void RenownManager::RecomputeTitlesUnlocked(bool a_allowNotify, float a_curDay)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        const bool inComp   = player && _facCompanions && player->IsInFaction(_facCompanions);
        const bool inColl   = player && _facCollege && player->IsInFaction(_facCollege);
        const bool inThief  = player && _facThieves && player->IsInFaction(_facThieves);
        const bool inDB     = player && _facDarkBrotherhood && player->IsInFaction(_facDarkBrotherhood);
        const bool inImp    = player && _facCWImperial && player->IsInFaction(_facCWImperial);
        const bool inStorm  = player && _facCWStormcloak && player->IsInFaction(_facCWStormcloak);
        const bool inDG     = player && _facDLC1Hunter && player->IsInFaction(_facDLC1Hunter);
        const bool inVolk   = player && _facDLC1Vampire && player->IsInFaction(_facDLC1Vampire);

        auto hasQ = [&](RE::FormID a_id) -> bool { return _creditedQuests.contains(a_id); };

        std::int32_t honoredHolds = 0;
        for (const auto& h : _holds) {
            if (h.standing >= 40.0f) ++honoredHolds;
        }

        std::uint32_t mask = _unlockedTitleMask;
        auto grant = [&](TitleId a_id) {
            const std::uint32_t bit = 1u << static_cast<std::uint32_t>(a_id);
            if ((mask & bit) == 0u) {
                mask |= bit;
                const auto& def = kTitleCatalog[static_cast<std::size_t>(a_id)];
                AddChronicleUnlocked(a_curDay, 3, std::format("Heraldry Title Earned: '{}' — {}", def.name, def.flavorQuote));
                if (a_allowNotify) {
                    Notify(std::format("Tamriel Renown: Earned Title [{}]!", def.name));
                }
            }
        };

        if (_dragonsSlain >= 3 || hasQ(FormIDs::kQstMQ104))  grant(TitleId::Dragonslayer);
        if (_dragonsSlain >= 12 || hasQ(FormIDs::kQstMQ305)) grant(TitleId::BaneOfWyrms);
        if (inComp || hasQ(FormIDs::kQstC06))                grant(TitleId::HarbingerOfJorrvaskr);
        if (inColl || hasQ(FormIDs::kQstMG08))               grant(TitleId::ArchMageOfWinterhold);
        if (inThief || hasQ(FormIDs::kQstTG09))              grant(TitleId::NightingaleOfShadows);
        if (inDB || hasQ(FormIDs::kQstDB10) || hasQ(FormIDs::kQstDB11)) grant(TitleId::ListenerOfSithis);
        if (inDG)                                            grant(TitleId::ChampionOfDawnguard);
        if (inVolk)                                          grant(TitleId::LordOfVolkihar);
        if (_daedricPacts >= 3)                              grant(TitleId::DaedricHarbinger);
        if (_undeadSlain >= 25)                              grant(TitleId::BaneOfTheUndead);
        if (_forswornSlain >= 20 || _holds[static_cast<std::size_t>(HoldId::Reach)].dungeonsCleared >= 3) {
            grant(TitleId::ForswornScourge);
        }
        if (honoredHolds >= 3)                               grant(TitleId::ThaneOfTheRealms);
        if (inImp)                                           grant(TitleId::ImperialLegate);
        if (inStorm)                                         grant(TitleId::StormcloakChampion);
        if (_holds[static_cast<std::size_t>(HoldId::Solstheim)].standing >= 30.0f) {
            grant(TitleId::SaviorOfSolstheim);
        }
        if (_estatesModLoaded || _exchangeModLoaded)         grant(TitleId::HighMagnateOfTamriel);

        _unlockedTitleMask = mask;
    }

    void RenownManager::RunRetroactiveQuestAndFactionSync(bool a_manualTrigger)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return;

        const float curDay = GetCurrentGameDay();
        const auto& cfg = Config::GetSingleton();
        const bool isVolkihar = (_facDLC1Vampire && player->IsInFaction(_facDLC1Vampire));

        std::int32_t newlyCredited = 0;
        {
            std::scoped_lock lock(_mutex);
            for (const auto& m : _questMilestones) {
                if (!m.quest || !m.quest->IsCompleted()) continue;
                const RE::FormID qid = m.quest->GetFormID();
                if (!_creditedQuests.insert(qid).second) continue;

                ++newlyCredited;
                float fDelta = m.fameDelta;
                float iDelta = m.infamyDelta;
                float hDelta = m.holdDelta;

                if (m.isDawnguardSplit && isVolkihar) {
                    fDelta = 0.0f;
                    iDelta = 90.0f;
                    hDelta = -12.0f;
                }

                _fame   += fDelta * cfg.fameGainMultiplier;
                _infamy += iDelta * cfg.infamyGainMultiplier;
                if (m.isDarkDaedric) ++_daedricPacts;

                if (m.holdIdx == -1) {
                    for (auto& h : _holds) {
                        h.standing = std::clamp(h.standing + hDelta * cfg.holdStandingMultiplier, -100.0f, 100.0f);
                    }
                } else if (m.holdIdx >= 0 && m.holdIdx < static_cast<std::int8_t>(kHoldCount)) {
                    auto& hs = _holds[static_cast<std::size_t>(m.holdIdx)];
                    hs.standing = std::clamp(hs.standing + hDelta * cfg.holdStandingMultiplier, -100.0f, 100.0f);
                }

                AddChronicleUnlocked(curDay, iDelta > fDelta ? 2 : 1,
                    std::format("Deed Recorded: Completed '{}' ({:+.0f} Fame / {:+.0f} Infamy).", m.name, fDelta, iDelta));
            }

            _retroSyncCompleted = true;
            RecomputeTitlesUnlocked(a_manualTrigger, curDay);
        }

        if (a_manualTrigger) {
            if (newlyCredited > 0) {
                RenownUI::GetSingleton().PushStatus(std::format("Retroactive sync credited {} completed quest(s)!", newlyCredited), false);
            } else {
                RenownUI::GetSingleton().PushStatus("All completed major quests & factions are already synced.", false);
            }
        }
    }

    void RenownManager::OnActorKilled(RE::Actor* a_victim, RE::Actor* a_killer)
    {
        if (!a_victim || !Config::GetSingleton().enabled) return;

        // Only credit kills by the player or player teammates (followers/summons)
        const bool byPlayer = (a_killer == nullptr) || a_killer->IsPlayerRef() || a_killer->IsPlayerTeammate();
        if (!byPlayer) return;

        const bool isDragon   = _kwDragon && a_victim->HasKeyword(_kwDragon);
        const bool isUndead   = (_kwUndead && a_victim->HasKeyword(_kwUndead)) || (_facVampire && a_victim->IsInFaction(_facVampire));
        const bool isDaedra   = _kwDaedra && a_victim->HasKeyword(_kwDaedra);
        const bool isBandit   = _facBandit && a_victim->IsInFaction(_facBandit);
        const bool isForsworn = _facForsworn && a_victim->IsInFaction(_facForsworn);

        if (!isDragon && !isUndead && !isDaedra && !isBandit && !isForsworn) return;

        const auto holdOpt = DetectPlayerHold();
        const float curDay = GetCurrentGameDay();
        const auto& cfg = Config::GetSingleton();

        std::string dragonToast;
        {
            std::scoped_lock lock(_mutex);

            if (isDragon) {
                ++_dragonsSlain;
                const float fGain = 18.0f * cfg.fameGainMultiplier;
                _fame += fGain;
                if (holdOpt) {
                    auto& hs = _holds[static_cast<std::size_t>(*holdOpt)];
                    ++hs.dragonsSlain;
                    hs.standing = std::clamp(hs.standing + 12.0f * cfg.holdStandingMultiplier, -100.0f, 100.0f);
                    AddChronicleUnlocked(curDay, 1, std::format("Slayed a Dragon in {} (+{:.0f} Fame, +12 Hold Standing)!", GetHoldName(*holdOpt), fGain));
                    dragonToast = std::format("Tamriel Renown: {} hails you as Dragonslayer (+{:.0f} Fame)!", GetHoldName(*holdOpt), fGain);
                } else {
                    AddChronicleUnlocked(curDay, 1, std::format("Slayed a Dragon (+{:.0f} Fame)!", fGain));
                    dragonToast = std::format("Tamriel Renown: Dragon slain (+{:.0f} Fame)!", fGain);
                }
            } else {
                if (isUndead)   ++_undeadSlain;
                if (isBandit)   ++_banditsSlain;
                if (isForsworn) ++_forswornSlain;

                // Soft daily cap on minor kill fame to prevent summon/respawn farming abuse
                if (std::floor(curDay) != std::floor(_dailyKillFameDay)) {
                    _dailyKillFameDay   = curDay;
                    _dailyKillFameAccum = 0.0f;
                }
                if (_dailyKillFameAccum < kDailyMinorKillFameCap) {
                    const float baseFame = isDaedra ? 2.5f : 1.5f;
                    const float fGain = baseFame * cfg.fameGainMultiplier;
                    _fame += fGain;
                    _dailyKillFameAccum += baseFame;

                    if (holdOpt) {
                        auto& hs = _holds[static_cast<std::size_t>(*holdOpt)];
                        const float hGain = (isForsworn && *holdOpt == HoldId::Reach ? 2.0f : 1.0f) * cfg.holdStandingMultiplier;
                        hs.standing = std::clamp(hs.standing + hGain, -100.0f, 100.0f);
                    }
                }
            }

            RecomputeTitlesUnlocked(true, curDay);
        }

        if (!dragonToast.empty()) {
            Notify(dragonToast);
        }
    }

    void RenownManager::OnQuestStageChanged(RE::FormID)
    {
        if (!Config::GetSingleton().enabled) return;
        PollBountiesAndQuests(true);
    }

    void RenownManager::OnLocationOrCellChanged(bool a_allowRumor)
    {
        if (!Config::GetSingleton().enabled) return;
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return;

        // Check if current dungeon / mine just became cleared
        if (auto* loc = player->GetCurrentLocation(); loc && loc->IsCleared()) {
            const bool isDungeon =
                (_kwLocDungeon && loc->HasKeyword(_kwLocDungeon)) ||
                (_kwLocMine && loc->HasKeyword(_kwLocMine)) ||
                (_kwLocClearable && loc->HasKeyword(_kwLocClearable));
            const RE::FormID locId = loc->GetFormID();
            if (isDungeon && locId != 0) {
                const auto holdOpt = ResolveHoldFromLocation(loc);
                const float curDay = GetCurrentGameDay();
                const auto& cfg = Config::GetSingleton();
                std::string toast;
                {
                    std::scoped_lock lock(_mutex);
                    if (_creditedLocations.insert(locId).second) {
                        ++_dungeonsCleared;
                        const float fGain = 10.0f * cfg.fameGainMultiplier;
                        _fame += fGain;
                        const char* locName = (loc->GetName() && loc->GetName()[0] != '\0') ? loc->GetName() : "Stronghold";
                        if (holdOpt) {
                            auto& hs = _holds[static_cast<std::size_t>(*holdOpt)];
                            ++hs.dungeonsCleared;
                            hs.standing = std::clamp(hs.standing + 8.0f * cfg.holdStandingMultiplier, -100.0f, 100.0f);
                            AddChronicleUnlocked(curDay, 1, std::format("Cleared {} in {} (+{:.0f} Fame, +8 Standing).", locName, GetHoldName(*holdOpt), fGain));
                            toast = std::format("Tamriel Renown: {} praises you for clearing {}!", GetHoldName(*holdOpt), locName);
                        } else {
                            AddChronicleUnlocked(curDay, 1, std::format("Cleared {} (+{:.0f} Fame).", locName, fGain));
                        }
                        RecomputeTitlesUnlocked(true, curDay);
                    }
                }
                if (!toast.empty()) Notify(toast);
            }
        }

        if (a_allowRumor && Config::GetSingleton().enableAmbientRumors && IsPlayerInHabitation()) {
            MaybeEmitAmbientRumor();
        }
    }

    void RenownManager::OnEquipChanged()
    {
        if (!Config::GetSingleton().enabled || !Config::GetSingleton().enableHoodedAnonymity) return;
        RefreshPassiveAurasIfSafe();
    }

    void RenownManager::PollBountiesAndQuests(bool a_allowNotify)
    {
        if (!Config::GetSingleton().enabled) return;
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return;

        const float curDay = GetCurrentGameDay();
        const auto& cfg = Config::GetSingleton();
        const bool isVolkihar = (_facDLC1Vampire && player->IsInFaction(_facDLC1Vampire));

        std::array<std::int32_t, kHoldCount> liveBounties{};
        for (std::size_t h = 0; h < kHoldCount; ++h) {
            liveBounties[h] = QueryHoldBounty(static_cast<HoldId>(h));
        }

        std::vector<std::string> toasts;
        {
            std::scoped_lock lock(_mutex);

            // 1. Delta-track crime bounties across all 10 Holds
            for (std::size_t h = 0; h < kHoldCount; ++h) {
                auto& hs = _holds[h];
                const std::int32_t curB = liveBounties[h];
                if (curB > hs.lastSeenBounty) {
                    const std::int32_t delta = curB - hs.lastSeenBounty;
                    const float infGain  = std::clamp(static_cast<float>(delta) / 60.0f, 2.0f, 35.0f) * cfg.infamyGainMultiplier;
                    const float standPen = std::clamp(static_cast<float>(delta) / 75.0f, 2.0f, 28.0f) * cfg.holdStandingMultiplier;
                    _infamy += infGain;
                    hs.standing = std::clamp(hs.standing - standPen, -100.0f, 100.0f);
                    ++hs.crimesRecorded;
                    AddChronicleUnlocked(curDay, 2, std::format("Crime reported in {} (+{} bounty: +{:.0f} Infamy, -{:.0f} Standing).",
                        GetHoldName(static_cast<HoldId>(h)), FormatGoldSimple(delta), infGain, standPen));
                    if (a_allowNotify && delta >= 250 && toasts.size() < 1) {
                        toasts.push_back(std::format("Tamriel Renown: {} guards brand you wanted (+{:.0f} Infamy)!",
                            GetHoldName(static_cast<HoldId>(h)), infGain));
                    }
                }
                hs.lastSeenBounty = curB;
            }

            // 2. Check newly completed tracked quests
            for (const auto& m : _questMilestones) {
                if (!m.quest || !m.quest->IsCompleted()) continue;
                const RE::FormID qid = m.quest->GetFormID();
                if (!_creditedQuests.insert(qid).second) continue;

                float fDelta = m.fameDelta;
                float iDelta = m.infamyDelta;
                float hDelta = m.holdDelta;
                if (m.isDawnguardSplit && isVolkihar) {
                    fDelta = 0.0f; iDelta = 90.0f; hDelta = -12.0f;
                }

                _fame   += fDelta * cfg.fameGainMultiplier;
                _infamy += iDelta * cfg.infamyGainMultiplier;
                if (m.isDarkDaedric) ++_daedricPacts;

                if (m.holdIdx == -1) {
                    for (auto& h : _holds) h.standing = std::clamp(h.standing + hDelta * cfg.holdStandingMultiplier, -100.0f, 100.0f);
                } else if (m.holdIdx >= 0 && m.holdIdx < static_cast<std::int8_t>(kHoldCount)) {
                    auto& hs = _holds[static_cast<std::size_t>(m.holdIdx)];
                    hs.standing = std::clamp(hs.standing + hDelta * cfg.holdStandingMultiplier, -100.0f, 100.0f);
                }

                AddChronicleUnlocked(curDay, iDelta > fDelta ? 2 : 1,
                    std::format("Legend Grows: Completed '{}' ({:+.0f} Fame / {:+.0f} Infamy).", m.name, fDelta, iDelta));
                if (a_allowNotify && toasts.size() < 2) {
                    toasts.push_back(std::format("Tamriel Renown: Word spreads of '{}'!", m.name));
                }
            }

            RecomputeTitlesUnlocked(a_allowNotify, curDay);
        }

        for (const auto& t : toasts) Notify(t);
    }

    void RenownManager::MaybeEmitAmbientRumor()
    {
        const auto holdOpt = DetectPlayerHold();
        if (!holdOpt) return;
        const HoldId hold = *holdOpt;

        const auto now = std::chrono::steady_clock::now();
        const float minCooldownSec = std::max(60.0f, Config::GetSingleton().rumorCooldownMinutes * 60.0f);

        {
            std::scoped_lock lock(_mutex);
            if (_hasRumorWallTime) {
                const float elapsedSec = std::chrono::duration<float>(now - _lastRumorWallTime).count();
                if (elapsedSec < minCooldownSec && hold == _lastRumorHold) {
                    return;
                }
                if (elapsedSec < minCooldownSec * 0.45f) {
                    return;
                }
            }
            _lastRumorWallTime = now;
            _hasRumorWallTime  = true;
            _lastRumorHold     = hold;
        }

        const bool hooded = Config::GetSingleton().enableHoodedAnonymity && IsPlayerWearingDisguiseHood();
        const std::int32_t bounty = QueryHoldBounty(hold);
        const float curDay = GetCurrentGameDay();

        std::string rumor;
        {
            std::scoped_lock lock(_mutex);
            const auto& hs = _holds[static_cast<std::size_t>(hold)];
            const auto rank = StandingToHoldRank(hs.standing);
            const auto arch = ComputeArchetype(_fame, _infamy);

            const char* title = GetArchetypeName(arch);
            if (_selectedTitleIdx >= 0 && _selectedTitleIdx < static_cast<int>(kTitleCount) &&
                ((_unlockedTitleMask & (1u << static_cast<std::uint32_t>(_selectedTitleIdx))) != 0u)) {
                title = kTitleCatalog[static_cast<std::size_t>(_selectedTitleIdx)].name;
            }

            const char* cap = GetHoldCapital(hold);
            if (hooded && (_infamy >= 60.0f || bounty > 0)) {
                rumor = std::format("[{} Whisper] \"A hooded traveler... guards barely gave them a second glance.\"", cap);
            } else if (bounty >= 500) {
                rumor = std::format("[{} Guard] \"Watch yourself — {}'s barracks have a {} bounty posted for your head.\"",
                    cap, cap, FormatGoldSimple(bounty));
            } else if (rank == HoldRank::ReveredChampion) {
                rumor = std::format("[{} Rumor] \"That's the {}! Drinks should be on the house across {} tonight!\"", cap, title, cap);
            } else if (rank == HoldRank::HonoredProtector) {
                rumor = std::format("[{} Rumor] \"Look — the {}! The roads around {} have been safer ever since they arrived.\"", cap, title, cap);
            } else if (rank == HoldRank::ReviledOutlaw || rank == HoldRank::SuspectedCriminal) {
                rumor = std::format("[{} Whisper] \"Keep your purse tight... the {} just stepped through the gates.\"", cap, title);
            } else if (_fame >= 150.0f && _infamy >= 100.0f) {
                rumor = std::format("[{} Rumor] \"Hero or menace? Folks in {} still argue over the name of the {}.\"", cap, cap, title);
            } else if (_fame >= 100.0f) {
                rumor = std::format("[{} Rumor] \"Heard bards singing of the {} down at the tavern last night.\"", cap, title);
            } else if (_infamy >= 80.0f) {
                rumor = std::format("[{} Whisper] \"Shopkeepers in {} lock the back door when the {} is in town.\"", cap, cap, title);
            } else {
                return;  // Stranger with low Fame/Infamy: keep quiet until deeds speak!
            }

            AddChronicleUnlocked(curDay, 5, rumor);
        }

        Notify(rumor);
    }

    PassiveAuraBreakdown RenownManager::ComputeTargetAuraUnlocked(
        std::optional<HoldId> a_curHold,
        bool a_hooded,
        bool a_inImperial,
        bool a_inStormcloak) const
    {
        PassiveAuraBreakdown out{};
        const auto& cfg = Config::GetSingleton();
        if (!cfg.enabled || !cfg.enablePassiveAuras) {
            out.summary = "Passive Auras Disabled (Pure Roleplay)";
            return out;
        }

        out.active = true;
        out.hoodedDisguise = (cfg.enableHoodedAnonymity && a_hooded);

        float holdStanding = 0.0f;
        if (a_curHold) {
            holdStanding = _holds[static_cast<std::size_t>(*a_curHold)].standing;
            if (cfg.enableCivilWarPolitics) {
                if (a_inImperial) {
                    if (IsImperialHold(*a_curHold)) holdStanding += 10.0f;
                    else if (IsStormcloakHold(*a_curHold)) holdStanding -= 10.0f;
                } else if (a_inStormcloak) {
                    if (IsStormcloakHold(*a_curHold)) holdStanding += 10.0f;
                    else if (IsImperialHold(*a_curHold)) holdStanding -= 10.0f;
                }
            }
            holdStanding = std::clamp(holdStanding, -100.0f, 100.0f);
        }

        // 1. Speechcraft aura from Hold Standing & Heroic Fame (or Infamy penalty unless hooded!)
        float speech = 0.0f;
        if (holdStanding >= 75.0f)      speech += 14.0f;
        else if (holdStanding >= 40.0f) speech += 9.0f;
        else if (holdStanding >= 15.0f) speech += 4.0f;
        else if (holdStanding <= -60.0f && cfg.enableInfamyPenalties && !out.hoodedDisguise) speech -= 12.0f;
        else if (holdStanding <= -25.0f && cfg.enableInfamyPenalties && !out.hoodedDisguise) speech -= 6.0f;

        if (_fame >= 250.0f)      speech += 4.0f;
        else if (_fame >= 100.0f) speech += 2.0f;

        // 2. Shadow / Outlaw perks from Infamy (makes playing a Thief / Assassin / Villain deeply rewarding!)
        float sneak = 0.0f;
        float pick  = 0.0f;
        if (_infamy >= 400.0f)      { sneak = 18.0f; pick = 15.0f; }
        else if (_infamy >= 200.0f) { sneak = 12.0f; pick = 10.0f; }
        else if (_infamy >= 80.0f)  { sneak = 6.0f;  pick = 5.0f;  }

        // 3. Legend of the Voice (modest Shout cooldown mastery for famed Dragonslayers)
        float shoutMult = 0.0f;
        if (_fame >= 450.0f && _dragonsSlain >= 5)      shoutMult = -0.12f;
        else if (_fame >= 200.0f && _dragonsSlain >= 2) shoutMult = -0.08f;
        else if (_fame >= 80.0f)                        shoutMult = -0.04f;

        out.speechDelta     = speech;
        out.sneakDelta      = sneak;
        out.pickpocketDelta = pick;
        out.shoutMultDelta  = shoutMult;

        std::vector<std::string> parts;
        if (std::fabs(speech) >= 0.5f) parts.push_back(std::format("{:+.0f} Speech", speech));
        if (sneak >= 0.5f)             parts.push_back(std::format("+{:.0f} Sneak", sneak));
        if (pick >= 0.5f)              parts.push_back(std::format("+{:.0f} Pickpocket", pick));
        if (shoutMult <= -0.01f)       parts.push_back(std::format("{:.0f}% Shout CD", shoutMult * 100.0f));

        if (parts.empty()) {
            out.summary = "Neutral Standing (No Active Modifiers)";
        } else {
            for (std::size_t i = 0; i < parts.size(); ++i) {
                if (i > 0) out.summary += " | ";
                out.summary += parts[i];
            }
        }
        return out;
    }

    void RenownManager::RefreshPassiveAurasIfSafe()
    {
        auto* ui = RE::UI::GetSingleton();
        if (ui && ui->IsMenuOpen(RE::MainMenu::MENU_NAME)) return;

        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return;
        auto* avo = player->AsActorValueOwner();
        if (!avo) return;

        const auto holdOpt = DetectPlayerHold();
        const bool hooded  = IsPlayerWearingDisguiseHood();
        const bool inImp   = _facCWImperial && player->IsInFaction(_facCWImperial);
        const bool inStorm = _facCWStormcloak && player->IsInFaction(_facCWStormcloak);

        std::scoped_lock lock(_mutex);
        const auto target = ComputeTargetAuraUnlocked(holdOpt, hooded, inImp, inStorm);

        auto applyDelta = [&](RE::ActorValue a_av, float a_want, float& a_applied) {
            const float diff = a_want - a_applied;
            if (std::fabs(diff) >= 0.005f) {
                avo->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, a_av, diff);
                a_applied = a_want;
            }
        };

        applyDelta(RE::ActorValue::kSpeech,            target.speechDelta,     _appliedSpeechDelta);
        applyDelta(RE::ActorValue::kSneak,             target.sneakDelta,      _appliedSneakDelta);
        applyDelta(RE::ActorValue::kPickpocket,        target.pickpocketDelta, _appliedPickpocketDelta);
        applyDelta(RE::ActorValue::kShoutRecoveryMult, target.shoutMultDelta,  _appliedShoutMultDelta);
    }

    std::int32_t RenownManager::CalcCharityCostUnlocked() const
    {
        const float base = 1000.0f + std::min(8000.0f, _infamy * 12.0f);
        return std::max<std::int32_t>(250, static_cast<std::int32_t>(std::lround((base * Config::GetSingleton().penanceCostMultiplier) / 50.0f) * 50));
    }

    std::int32_t RenownManager::CalcBalladCostUnlocked(HoldId) const
    {
        const float base = 1500.0f * Config::GetSingleton().penanceCostMultiplier;
        return std::max<std::int32_t>(250, static_cast<std::int32_t>(std::lround(base / 50.0f) * 50));
    }

    void RenownManager::RebuildUISnapshot()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        UISnapshot snap{};
        snap.currentGameDay      = GetCurrentGameDay();
        const auto holdOpt       = DetectPlayerHold();
        snap.inKnownHold         = holdOpt.has_value();
        snap.currentHold         = holdOpt.value_or(HoldId::Whiterun);
        snap.playerGold          = QueryPlayerGold();
        snap.wearingDisguiseHood = IsPlayerWearingDisguiseHood();
        snap.estatesModLoaded    = _estatesModLoaded;
        snap.exchangeModLoaded   = _exchangeModLoaded;

        if (player) {
            snap.inCompanions      = _facCompanions && player->IsInFaction(_facCompanions);
            snap.inCollege         = _facCollege && player->IsInFaction(_facCollege);
            snap.inThievesGuild    = _facThieves && player->IsInFaction(_facThieves);
            snap.inDarkBrotherhood = _facDarkBrotherhood && player->IsInFaction(_facDarkBrotherhood);
            snap.inImperial        = _facCWImperial && player->IsInFaction(_facCWImperial);
            snap.inStormcloaks     = _facCWStormcloak && player->IsInFaction(_facCWStormcloak);
            snap.inDawnguard       = _facDLC1Hunter && player->IsInFaction(_facDLC1Hunter);
            snap.inVolkihar        = _facDLC1Vampire && player->IsInFaction(_facDLC1Vampire);
            snap.isWerewolf        = _facPlayerWerewolf && player->IsInFaction(_facPlayerWerewolf);
        }

        std::array<std::int32_t, kHoldCount> liveBounties{};
        for (std::size_t h = 0; h < kHoldCount; ++h) {
            liveBounties[h] = QueryHoldBounty(static_cast<HoldId>(h));
        }

        {
            std::scoped_lock lock(_mutex);
            snap.fame               = _fame;
            snap.infamy             = _infamy;
            snap.archetype          = ComputeArchetype(_fame, _infamy);
            snap.selectedTitleIdx   = _selectedTitleIdx;
            snap.unlockedTitleMask  = _unlockedTitleMask;
            snap.dragonsSlain       = _dragonsSlain;
            snap.undeadSlain        = _undeadSlain;
            snap.banditsSlain       = _banditsSlain;
            snap.forswornSlain      = _forswornSlain;
            snap.dungeonsCleared    = _dungeonsCleared;
            snap.daedricPacts       = _daedricPacts;
            snap.questsCredited     = static_cast<std::int32_t>(_creditedQuests.size());
            snap.donationsMade      = _donationsMade;
            snap.retroSyncCompleted = _retroSyncCompleted;
            snap.charityCost        = CalcCharityCostUnlocked();
            snap.balladCost         = CalcBalladCostUnlocked(snap.currentHold);
            snap.chronicle          = _chronicle;

            for (std::size_t t = 0; t < kTitleCount; ++t) {
                if ((_unlockedTitleMask & (1u << static_cast<std::uint32_t>(t))) != 0u) {
                    ++snap.unlockedTitleCount;
                }
            }

            snap.aura = ComputeTargetAuraUnlocked(holdOpt, snap.wearingDisguiseHood, snap.inImperial, snap.inStormcloaks);

            for (std::size_t h = 0; h < kHoldCount; ++h) {
                const auto hid = static_cast<HoldId>(h);
                const auto& src = _holds[h];
                auto& dst = snap.holds[h];
                dst.hold            = hid;
                dst.standing        = src.standing;
                dst.rank            = StandingToHoldRank(src.standing);
                dst.liveBounty      = liveBounties[h];
                dst.dragonsSlain    = src.dragonsSlain;
                dst.dungeonsCleared = src.dungeonsCleared;
                dst.crimesRecorded  = src.crimesRecorded;
                dst.playerHere      = (snap.inKnownHold && snap.currentHold == hid);

                if (dst.liveBounty > 0) {
                    dst.politicsNote = "Active Crime Bounty! Guards alert";
                } else if (Config::GetSingleton().enableCivilWarPolitics && snap.inImperial && IsImperialHold(hid)) {
                    dst.politicsNote = "Imperial Hold Sympathy (+10 aura)";
                } else if (Config::GetSingleton().enableCivilWarPolitics && snap.inImperial && IsStormcloakHold(hid)) {
                    dst.politicsNote = "Stormcloak Tension (-10 aura)";
                } else if (Config::GetSingleton().enableCivilWarPolitics && snap.inStormcloaks && IsStormcloakHold(hid)) {
                    dst.politicsNote = "Stormcloak Sympathy (+10 aura)";
                } else if (Config::GetSingleton().enableCivilWarPolitics && snap.inStormcloaks && IsImperialHold(hid)) {
                    dst.politicsNote = "Imperial Garrison Tension (-10 aura)";
                } else if (dst.standing >= 75.0f) {
                    dst.politicsNote = "Bards toast your name in every inn";
                } else if (dst.standing <= -25.0f) {
                    dst.politicsNote = "Citizens whisper behind locked doors";
                } else {
                    dst.politicsNote = "Steady civic mood";
                }
            }
        }

        {
            std::scoped_lock sLock(_snapshotMutex);
            _snapshot = std::move(snap);
        }
    }

    UISnapshot RenownManager::GetUISnapshot() const
    {
        std::scoped_lock sLock(_snapshotMutex);
        return _snapshot;
    }

    void RenownManager::ReloadConfigAndRefresh()
    {
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([this]() {
                RefreshPassiveAurasIfSafe();
                RebuildUISnapshot();
            });
        }
    }

    void RenownManager::QueueSelectTitle(std::int8_t a_titleIdx)
    {
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([this, a_titleIdx]() {
                {
                    std::scoped_lock lock(_mutex);
                    if (a_titleIdx < 0) {
                        _selectedTitleIdx = -1;
                    } else if (a_titleIdx < static_cast<std::int8_t>(kTitleCount) &&
                               ((_unlockedTitleMask & (1u << static_cast<std::uint32_t>(a_titleIdx))) != 0u)) {
                        _selectedTitleIdx = a_titleIdx;
                    }
                }
                RebuildUISnapshot();
                if (a_titleIdx < 0) {
                    RenownUI::GetSingleton().PushStatus("Switched back to automatic Dynamic Archetype title.", false);
                } else if (a_titleIdx < static_cast<std::int8_t>(kTitleCount)) {
                    RenownUI::GetSingleton().PushStatus(std::format("Active Heraldry Title set to '{}'.",
                        kTitleCatalog[static_cast<std::size_t>(a_titleIdx)].name), false);
                }
            });
        }
    }

    void RenownManager::QueueDonateTempleCharity()
    {
        if (_txBusy.exchange(true, std::memory_order_acq_rel)) return;
        auto* tasks = SKSE::GetTaskInterface();
        if (!tasks) { _txBusy.store(false, std::memory_order_release); return; }

        tasks->AddTask([this]() {
            TxGuard guard(_txBusy);
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!player || !_goldForm) return;

            std::int32_t cost = 0;
            {
                std::scoped_lock lock(_mutex);
                if (_infamy < 1.0f) {
                    RenownUI::GetSingleton().PushStatus("Your Dark Infamy is already zero.", true);
                    return;
                }
                cost = CalcCharityCostUnlocked();
            }

            const std::int32_t liveGold = QueryPlayerGold();
            if (liveGold < cost) {
                RenownUI::GetSingleton().PushStatus(std::format("Need {} for Temple Charity (have {}).", FormatGoldSimple(cost), FormatGoldSimple(liveGold)), true);
                RebuildUISnapshot();
                return;
            }

            player->RemoveItem(_goldForm, cost, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);

            const float curDay = GetCurrentGameDay();
            {
                std::scoped_lock lock(_mutex);
                _infamy = std::max(0.0f, _infamy - 25.0f);
                _fame  += 5.0f * Config::GetSingleton().fameGainMultiplier;
                ++_donationsMade;
                for (auto& h : _holds) {
                    if (h.standing < 0.0f) {
                        h.standing = std::min(0.0f, h.standing + 8.0f);
                    }
                }
                AddChronicleUnlocked(curDay, 4, std::format("Temple Charity Offering (-{}): Cleansed -25 Infamy & soothed distrusted Holds.", FormatGoldSimple(cost)));
            }

            RefreshPassiveAurasIfSafe();
            RebuildUISnapshot();
            RenownUI::GetSingleton().PushStatus(std::format("Temple blessing received! -25 Infamy (-{}).", FormatGoldSimple(cost)), false);
            Notify("Tamriel Renown: Temple priests proclaim your charitable penance (-25 Infamy).");
        });
    }

    void RenownManager::QueueCommissionBardBallad(HoldId a_hold)
    {
        if (static_cast<std::size_t>(a_hold) >= kHoldCount) return;
        if (_txBusy.exchange(true, std::memory_order_acq_rel)) return;
        auto* tasks = SKSE::GetTaskInterface();
        if (!tasks) { _txBusy.store(false, std::memory_order_release); return; }

        tasks->AddTask([this, a_hold]() {
            TxGuard guard(_txBusy);
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!player || !_goldForm) return;

            std::int32_t cost = 0;
            {
                std::scoped_lock lock(_mutex);
                cost = CalcBalladCostUnlocked(a_hold);
            }

            const std::int32_t liveGold = QueryPlayerGold();
            if (liveGold < cost) {
                RenownUI::GetSingleton().PushStatus(std::format("Need {} to sponsor bards (have {}).", FormatGoldSimple(cost), FormatGoldSimple(liveGold)), true);
                RebuildUISnapshot();
                return;
            }

            player->RemoveItem(_goldForm, cost, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);

            const float curDay = GetCurrentGameDay();
            {
                std::scoped_lock lock(_mutex);
                auto& hs = _holds[static_cast<std::size_t>(a_hold)];
                hs.standing = std::clamp(hs.standing + 10.0f * Config::GetSingleton().holdStandingMultiplier, -100.0f, 100.0f);
                _fame += 8.0f * Config::GetSingleton().fameGainMultiplier;
                AddChronicleUnlocked(curDay, 4, std::format("Sponsored Bards & Town Criers in {} (-{}): +10 Hold Standing & +8 Fame.",
                    GetHoldName(a_hold), FormatGoldSimple(cost)));
                RecomputeTitlesUnlocked(true, curDay);
            }

            RefreshPassiveAurasIfSafe();
            RebuildUISnapshot();
            RenownUI::GetSingleton().PushStatus(std::format("Bards spread your name across {} (+10 Standing)!", GetHoldName(a_hold)), false);
        });
    }

    void RenownManager::QueueRunRetroactiveSync()
    {
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([this]() {
                RunRetroactiveQuestAndFactionSync(true);
                RefreshPassiveAurasIfSafe();
                RebuildUISnapshot();
            });
        }
    }

    void RenownManager::QueueTriggerSampleRumor()
    {
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([this]() {
                {
                    std::scoped_lock lock(_mutex);
                    _hasRumorWallTime = false;
                }
                MaybeEmitAmbientRumor();
                RebuildUISnapshot();
                RenownUI::GetSingleton().PushStatus("Sample rumor checked for your current Hold (see Chronicle / HUD).", false);
            });
        }
    }

    void RenownManager::SaveCosave(SKSE::SerializationInterface* a_intfc)
    {
        std::scoped_lock lock(_mutex);
        if (!a_intfc->OpenRecord(kCosaveStateRecord, kCosaveVersion)) {
            SKSE::log::error("TamrielRenown: Failed opening cosave record.");
            return;
        }

        a_intfc->WriteRecordData(_fame);
        a_intfc->WriteRecordData(_infamy);
        a_intfc->WriteRecordData(_selectedTitleIdx);
        a_intfc->WriteRecordData(_unlockedTitleMask);
        a_intfc->WriteRecordData(_dragonsSlain);
        a_intfc->WriteRecordData(_undeadSlain);
        a_intfc->WriteRecordData(_banditsSlain);
        a_intfc->WriteRecordData(_forswornSlain);
        a_intfc->WriteRecordData(_dungeonsCleared);
        a_intfc->WriteRecordData(_daedricPacts);
        a_intfc->WriteRecordData(_donationsMade);
        const std::uint8_t retroU8 = _retroSyncCompleted ? 1u : 0u;
        a_intfc->WriteRecordData(retroU8);
        a_intfc->WriteRecordData(_appliedSpeechDelta);
        a_intfc->WriteRecordData(_appliedSneakDelta);
        a_intfc->WriteRecordData(_appliedPickpocketDelta);
        a_intfc->WriteRecordData(_appliedShoutMultDelta);

        const std::uint32_t hCount = static_cast<std::uint32_t>(kHoldCount);
        a_intfc->WriteRecordData(hCount);
        for (const auto& h : _holds) {
            a_intfc->WriteRecordData(h.standing);
            a_intfc->WriteRecordData(h.lastSeenBounty);
            a_intfc->WriteRecordData(h.dragonsSlain);
            a_intfc->WriteRecordData(h.dungeonsCleared);
            a_intfc->WriteRecordData(h.crimesRecorded);
        }

        const std::uint32_t locCount = static_cast<std::uint32_t>(_creditedLocations.size());
        a_intfc->WriteRecordData(locCount);
        for (const auto fid : _creditedLocations) a_intfc->WriteRecordData(fid);

        const std::uint32_t qCount = static_cast<std::uint32_t>(_creditedQuests.size());
        a_intfc->WriteRecordData(qCount);
        for (const auto fid : _creditedQuests) a_intfc->WriteRecordData(fid);

        const std::uint32_t chCount = static_cast<std::uint32_t>(_chronicle.size());
        a_intfc->WriteRecordData(chCount);
        for (const auto& entry : _chronicle) {
            a_intfc->WriteRecordData(entry.gameDay);
            a_intfc->WriteRecordData(entry.kind);
            WriteString(a_intfc, entry.text);
        }
    }

    void RenownManager::LoadCosave(SKSE::SerializationInterface* a_intfc)
    {
        std::scoped_lock lock(_mutex);
        ClearStateUnlocked();

        std::uint32_t type = 0, version = 0, length = 0;
        while (a_intfc->GetNextRecordInfo(type, version, length)) {
            if (type != kCosaveStateRecord || version != kCosaveVersion) continue;

            if (!a_intfc->ReadRecordData(_fame)) break;
            if (!a_intfc->ReadRecordData(_infamy)) break;
            if (!a_intfc->ReadRecordData(_selectedTitleIdx)) break;
            if (!a_intfc->ReadRecordData(_unlockedTitleMask)) break;
            if (!a_intfc->ReadRecordData(_dragonsSlain)) break;
            if (!a_intfc->ReadRecordData(_undeadSlain)) break;
            if (!a_intfc->ReadRecordData(_banditsSlain)) break;
            if (!a_intfc->ReadRecordData(_forswornSlain)) break;
            if (!a_intfc->ReadRecordData(_dungeonsCleared)) break;
            if (!a_intfc->ReadRecordData(_daedricPacts)) break;
            if (!a_intfc->ReadRecordData(_donationsMade)) break;
            std::uint8_t retroU8 = 0;
            if (!a_intfc->ReadRecordData(retroU8)) break;
            _retroSyncCompleted = (retroU8 != 0u);
            if (!a_intfc->ReadRecordData(_appliedSpeechDelta)) break;
            if (!a_intfc->ReadRecordData(_appliedSneakDelta)) break;
            if (!a_intfc->ReadRecordData(_appliedPickpocketDelta)) break;
            if (!a_intfc->ReadRecordData(_appliedShoutMultDelta)) break;

            std::uint32_t hCount = 0;
            if (!a_intfc->ReadRecordData(hCount)) break;
            for (std::uint32_t h = 0; h < hCount; ++h) {
                HoldRenownState hs{};
                if (!a_intfc->ReadRecordData(hs.standing)) break;
                if (!a_intfc->ReadRecordData(hs.lastSeenBounty)) break;
                if (!a_intfc->ReadRecordData(hs.dragonsSlain)) break;
                if (!a_intfc->ReadRecordData(hs.dungeonsCleared)) break;
                if (!a_intfc->ReadRecordData(hs.crimesRecorded)) break;
                if (h < kHoldCount) {
                    hs.standing = std::clamp(hs.standing, -100.0f, 100.0f);
                    _holds[h] = hs;
                }
            }

            std::uint32_t locCount = 0;
            if (a_intfc->ReadRecordData(locCount)) {
                for (std::uint32_t i = 0; i < std::min<std::uint32_t>(locCount, 2000u); ++i) {
                    RE::FormID oldId = 0, newId = 0;
                    if (!a_intfc->ReadRecordData(oldId)) break;
                    if (a_intfc->ResolveFormID(oldId, newId) && newId != 0) _creditedLocations.insert(newId);
                }
            }

            std::uint32_t qCount = 0;
            if (a_intfc->ReadRecordData(qCount)) {
                for (std::uint32_t i = 0; i < std::min<std::uint32_t>(qCount, 512u); ++i) {
                    RE::FormID oldId = 0, newId = 0;
                    if (!a_intfc->ReadRecordData(oldId)) break;
                    if (a_intfc->ResolveFormID(oldId, newId) && newId != 0) _creditedQuests.insert(newId);
                }
            }

            std::uint32_t chCount = 0;
            if (a_intfc->ReadRecordData(chCount)) {
                for (std::uint32_t i = 0; i < std::min<std::uint32_t>(chCount, 128u); ++i) {
                    ChronicleEntry e{};
                    if (!a_intfc->ReadRecordData(e.gameDay)) break;
                    if (!a_intfc->ReadRecordData(e.kind)) break;
                    if (!ReadString(a_intfc, e.text)) break;
                    _chronicle.push_back(std::move(e));
                }
            }
        }
    }
}
