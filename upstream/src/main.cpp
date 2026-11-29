// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "Config.h"
#include "Events.h"
#include "Localization.h"
#include "OverlayRenderer.h"
#include "RenownManager.h"
#include "Serialization.h"

namespace
{
    void InitializeLogging()
    {
        auto path = SKSE::log::log_directory();
        if (!path) return;

        *path /= "TamrielRenown.log";
        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
        auto logger = std::make_shared<spdlog::logger>("global log", std::move(sink));
        logger->set_level(spdlog::level::info);
        logger->flush_on(spdlog::level::info);
        spdlog::set_default_logger(std::move(logger));
        spdlog::set_pattern("[%H:%M:%S.%e] [%l] %v");
    }

    void OnSKSEMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg) return;

        switch (a_msg->type) {
        case SKSE::MessagingInterface::kDataLoaded:
            TamrielRenown::Config::GetSingleton().Load();
            TamrielRenown::Localization::GetSingleton().Load(TamrielRenown::Config::GetSingleton().language);
            TamrielRenown::RenownManager::GetSingleton().InitializeForms();
            TamrielRenown::Events::Register();
            TamrielRenown::OverlayRenderer::GetSingleton().RegisterInputSink();
            SKSE::log::info("TamrielRenown v1.0.0: Fully initialized (Zero-ESP, Zero-Script, Zero Game Hooks, SE/AE/1.7.104+ ready).");
            break;

        case SKSE::MessagingInterface::kNewGame:
            TamrielRenown::RenownManager::GetSingleton().ResetToNewGame();
            TamrielRenown::RenownManager::GetSingleton().OnGameLoadedOrStarted();
            break;

        case SKSE::MessagingInterface::kPostLoadGame:
            TamrielRenown::RenownManager::GetSingleton().OnGameLoadedOrStarted();
            break;

        default:
            break;
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    SKSE::Init(a_skse);
    InitializeLogging();

    SKSE::log::info("TamrielRenown v1.0.0 loading...");

    TamrielRenown::Serialization::Register();

    if (auto* messaging = SKSE::GetMessagingInterface()) {
        messaging->RegisterListener(OnSKSEMessage);
    }

    return true;
}
