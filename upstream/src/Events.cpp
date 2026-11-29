// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "Events.h"
#include "OverlayRenderer.h"
#include "RenownManager.h"

namespace TamrielRenown
{
    Events* Events::GetSingleton() noexcept
    {
        static Events instance;
        return &instance;
    }

    void Events::Register()
    {
        auto* sink = GetSingleton();
        if (auto* holder = RE::ScriptEventSourceHolder::GetSingleton()) {
            holder->AddEventSink<RE::TESDeathEvent>(sink);
            holder->AddEventSink<RE::TESQuestStageEvent>(sink);
            holder->AddEventSink<RE::TESCellFullyLoadedEvent>(sink);
            holder->AddEventSink<RE::TESFastTravelEndEvent>(sink);
            holder->AddEventSink<RE::TESEquipEvent>(sink);
        }
        if (auto* ui = RE::UI::GetSingleton()) {
            ui->AddEventSink<RE::MenuOpenCloseEvent>(sink);
        }
        SKSE::log::info("TamrielRenown: Registered death, quest-stage, cell-load, fast-travel, equip, and menu event sinks (zero game hooks).");
    }

    RE::BSEventNotifyControl Events::ProcessEvent(
        const RE::TESDeathEvent* a_event,
        RE::BSTEventSource<RE::TESDeathEvent>*)
    {
        if (!a_event || !a_event->dead || !a_event->actorDying) {
            return RE::BSEventNotifyControl::kContinue;
        }

        auto* victim = a_event->actorDying->As<RE::Actor>();
        auto* killer = a_event->actorKiller ? a_event->actorKiller->As<RE::Actor>() : nullptr;
        if (victim) {
            RenownManager::GetSingleton().OnActorKilled(victim, killer);

            if (auto* tasks = SKSE::GetTaskInterface()) {
                tasks->AddTask([]() {
                    auto& mgr = RenownManager::GetSingleton();
                    mgr.OnLocationOrCellChanged(false);
                    mgr.PollBountiesAndQuests(true);
                });
            }
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl Events::ProcessEvent(
        const RE::TESQuestStageEvent* a_event,
        RE::BSTEventSource<RE::TESQuestStageEvent>*)
    {
        if (!a_event || a_event->formID == 0) {
            return RE::BSEventNotifyControl::kContinue;
        }
        const RE::FormID qid = a_event->formID;
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([qid]() {
                RenownManager::GetSingleton().OnQuestStageChanged(qid);
            });
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl Events::ProcessEvent(
        const RE::TESCellFullyLoadedEvent* a_event,
        RE::BSTEventSource<RE::TESCellFullyLoadedEvent>*)
    {
        if (!a_event) return RE::BSEventNotifyControl::kContinue;
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([]() {
                auto& mgr = RenownManager::GetSingleton();
                mgr.OnLocationOrCellChanged(true);
                mgr.PollBountiesAndQuests(true);
                mgr.RefreshPassiveAurasIfSafe();
            });
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl Events::ProcessEvent(
        const RE::TESFastTravelEndEvent* a_event,
        RE::BSTEventSource<RE::TESFastTravelEndEvent>*)
    {
        if (!a_event) return RE::BSEventNotifyControl::kContinue;
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([]() {
                auto& mgr = RenownManager::GetSingleton();
                mgr.OnLocationOrCellChanged(true);
                mgr.PollBountiesAndQuests(true);
                mgr.RefreshPassiveAurasIfSafe();
            });
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl Events::ProcessEvent(
        const RE::TESEquipEvent* a_event,
        RE::BSTEventSource<RE::TESEquipEvent>*)
    {
        if (!a_event || !a_event->actor || !a_event->actor->IsPlayerRef()) {
            return RE::BSEventNotifyControl::kContinue;
        }
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([]() {
                RenownManager::GetSingleton().OnEquipChanged();
            });
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl Events::ProcessEvent(
        const RE::MenuOpenCloseEvent* a_event,
        RE::BSTEventSource<RE::MenuOpenCloseEvent>*)
    {
        if (!a_event) return RE::BSEventNotifyControl::kContinue;

        if (a_event->menuName == RE::MainMenu::MENU_NAME && a_event->opening) {
            if (OverlayRenderer::GetSingleton().IsOpen()) {
                OverlayRenderer::GetSingleton().SetOpen(false);
            }
            return RE::BSEventNotifyControl::kContinue;
        }

        if (!a_event->opening && (
                a_event->menuName == RE::DialogueMenu::MENU_NAME ||
                a_event->menuName == RE::BarterMenu::MENU_NAME ||
                a_event->menuName == RE::InventoryMenu::MENU_NAME ||
                a_event->menuName == RE::JournalMenu::MENU_NAME)) {
            if (auto* tasks = SKSE::GetTaskInterface()) {
                tasks->AddTask([]() {
                    auto& mgr = RenownManager::GetSingleton();
                    mgr.PollBountiesAndQuests(true);
                    mgr.RefreshPassiveAurasIfSafe();
                });
            }
        }
        return RE::BSEventNotifyControl::kContinue;
    }
}
