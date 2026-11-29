// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

#include "RenownData.h"

namespace TamrielRenown
{
    class RenownManager
    {
    public:
        static RenownManager& GetSingleton() noexcept;

        void InitializeForms();
        void ResetToNewGame();
        void ResetStateForRevert();
        void OnGameLoadedOrStarted();

        // Gameplay event handlers (main thread or marshalled safely)
        void OnActorKilled(RE::Actor* a_victim, RE::Actor* a_killer);
        void OnQuestStageChanged(RE::FormID a_questID);
        void OnLocationOrCellChanged(bool a_allowRumor);
        void OnEquipChanged();
        void PollBountiesAndQuests(bool a_allowNotify);
        void RefreshPassiveAurasIfSafe();

        void RebuildUISnapshot();
        [[nodiscard]] UISnapshot GetUISnapshot() const;

        void SaveCosave(SKSE::SerializationInterface* a_intfc);
        void LoadCosave(SKSE::SerializationInterface* a_intfc);
        void ReloadConfigAndRefresh();

        // Thread-safe UI actions (marshalled onto Skyrim's main thread via SKSE TaskInterface)
        void QueueSelectTitle(std::int8_t a_titleIdx);
        void QueueDonateTempleCharity();
        void QueueCommissionBardBallad(HoldId a_hold);
        void QueueRunRetroactiveSync();
        void QueueTriggerSampleRumor();

        [[nodiscard]] static AlignmentArchetype ComputeArchetype(float a_fame, float a_infamy) noexcept;

    private:
        RenownManager() = default;

        struct TrackedQuestMilestone
        {
            RE::TESQuest* quest;
            const char*   name;
            float         fameDelta;
            float         infamyDelta;
            std::int8_t   holdIdx;        // -1 = All Holds, -2 = None, 0..9 = specific Hold
            float         holdDelta;
            bool          isDarkDaedric;
            bool          isDawnguardSplit;
        };

        void ClearStateUnlocked();
        void RunRetroactiveQuestAndFactionSync(bool a_manualTrigger);
        void RecomputeTitlesUnlocked(bool a_allowNotify, float a_curDay);
        void AddChronicleUnlocked(float a_day, std::uint8_t a_kind, std::string a_text);
        void MaybeEmitAmbientRumor();

        [[nodiscard]] float GetCurrentGameDay() const;
        [[nodiscard]] std::optional<HoldId> DetectPlayerHold() const;
        [[nodiscard]] bool IsLocationInHold(const RE::BGSLocation* a_loc, HoldId a_hold) const;
        [[nodiscard]] std::optional<HoldId> ResolveHoldFromLocation(const RE::BGSLocation* a_loc) const;
        [[nodiscard]] std::int32_t QueryHoldBounty(HoldId a_hold) const;
        [[nodiscard]] std::int32_t QueryPlayerGold() const;
        [[nodiscard]] bool IsPlayerWearingDisguiseHood() const;
        [[nodiscard]] bool IsPlayerInHabitation() const;

        [[nodiscard]] std::int32_t CalcCharityCostUnlocked() const;
        [[nodiscard]] std::int32_t CalcBalladCostUnlocked(HoldId a_hold) const;
        [[nodiscard]] PassiveAuraBreakdown ComputeTargetAuraUnlocked(
            std::optional<HoldId> a_curHold,
            bool a_hooded,
            bool a_inImperial,
            bool a_inStormcloak) const;

        void Notify(const std::string& a_msg) const;

        mutable std::mutex _mutex;
        mutable std::mutex _snapshotMutex;
        std::atomic<bool>  _txBusy{ false };

        // Resolved forms (Skyrim.esm + soft DLC forms)
        RE::TESBoundObject* _goldForm{ nullptr };

        std::array<RE::BGSLocation*, kHoldCount> _holdLocations{};
        std::array<RE::TESFaction*, kHoldCount>  _holdCrimeFactions{};

        RE::TESFaction* _facCompanions{ nullptr };
        RE::TESFaction* _facCollege{ nullptr };
        RE::TESFaction* _facThieves{ nullptr };
        RE::TESFaction* _facDarkBrotherhood{ nullptr };
        RE::TESFaction* _facCWImperial{ nullptr };
        RE::TESFaction* _facCWStormcloak{ nullptr };
        RE::TESFaction* _facBandit{ nullptr };
        RE::TESFaction* _facForsworn{ nullptr };
        RE::TESFaction* _facVampire{ nullptr };
        RE::TESFaction* _facPlayerWerewolf{ nullptr };
        RE::TESFaction* _facDLC1Hunter{ nullptr };
        RE::TESFaction* _facDLC1Vampire{ nullptr };

        RE::BGSKeyword* _kwDragon{ nullptr };
        RE::BGSKeyword* _kwUndead{ nullptr };
        RE::BGSKeyword* _kwDaedra{ nullptr };
        RE::BGSKeyword* _kwNPC{ nullptr };
        RE::BGSKeyword* _kwLocCity{ nullptr };
        RE::BGSKeyword* _kwLocTown{ nullptr };
        RE::BGSKeyword* _kwLocInn{ nullptr };
        RE::BGSKeyword* _kwLocDungeon{ nullptr };
        RE::BGSKeyword* _kwLocClearable{ nullptr };
        RE::BGSKeyword* _kwLocMine{ nullptr };
        RE::BGSKeyword* _kwArmorHelmet{ nullptr };
        RE::BGSKeyword* _kwClothingHead{ nullptr };

        std::vector<TrackedQuestMilestone> _questMilestones;
        bool _estatesModLoaded{ false };
        bool _exchangeModLoaded{ false };

        // Persisted Renown State
        float          _fame{ 0.0f };
        float          _infamy{ 0.0f };
        std::int8_t    _selectedTitleIdx{ -1 };
        std::uint32_t  _unlockedTitleMask{ 0 };

        std::int32_t   _dragonsSlain{ 0 };
        std::int32_t   _undeadSlain{ 0 };
        std::int32_t   _banditsSlain{ 0 };
        std::int32_t   _forswornSlain{ 0 };
        std::int32_t   _dungeonsCleared{ 0 };
        std::int32_t   _daedricPacts{ 0 };
        std::int32_t   _donationsMade{ 0 };
        bool           _retroSyncCompleted{ false };

        float          _dailyKillFameDay{ -1.0f };
        float          _dailyKillFameAccum{ 0.0f };

        std::array<HoldRenownState, kHoldCount> _holds{};
        std::unordered_set<RE::FormID>          _creditedLocations;
        std::unordered_set<RE::FormID>          _creditedQuests;
        std::vector<ChronicleEntry>             _chronicle;

        // Exact net-delta ActorValue tracking (persisted in cosave -> ZERO stat leaks!)
        float _appliedSpeechDelta{ 0.0f };
        float _appliedSneakDelta{ 0.0f };
        float _appliedPickpocketDelta{ 0.0f };
        float _appliedShoutMultDelta{ 0.0f };

        // Runtime rumor throttling
        std::chrono::steady_clock::time_point _lastRumorWallTime{};
        bool                                  _hasRumorWallTime{ false };
        HoldId                                _lastRumorHold{ HoldId::Count };

        UISnapshot _snapshot{};
    };
}
