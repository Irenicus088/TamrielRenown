// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "Config.h"
#include "Events.h"
#include "Localization.h"
#include "OverlayRenderer.h"
#include "RenownManager.h"
#include "ResonanceHubBridge.h"
#include "Serialization.h"

namespace
{
    constexpr const char* kHubRegistrationJson =
        R"({"pluginName":"TamrielRenown","displayName":"Tamriel Renown","subtitle":"Hold-by-Hold Fame & Infamy · 6 Archetypes · Dynamic Deeds · Heraldry Codex","category":"world","defaultHotkey":"F2","hasOverlayUI":true,"primaryAction":"open","primaryLabel":"Open Heraldry","accentHex":"#eb6b57"})";

    void RegisterWithResonanceHub()
    {
        if (ResonanceHubBridge::RegisterMod(kHubRegistrationJson)) {
            if (ResonanceHubBridge::QuerySingleKeyMuted()) {
                TamrielRenown::OverlayRenderer::GetSingleton().SetNativeHotkeyEnabled(false);
            }
        }
    }

    void OnResonanceHubMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg) return;
        if (a_msg->type == ResonanceHubBridge::kMsgDiscoverMods) {
            RegisterWithResonanceHub();
            return;
        }
        if (a_msg->type == ResonanceHubBridge::kMsgSetHotkeysMuted && a_msg->data && a_msg->dataLen >= 1) {
            const bool enableNative = (*static_cast<const std::uint8_t*>(a_msg->data) == 0u);
            TamrielRenown::OverlayRenderer::GetSingleton().SetNativeHotkeyEnabled(enableNative);
            return;
        }
        if (a_msg->type == ResonanceHubBridge::kMsgExecuteAction && a_msg->data && a_msg->dataLen > 0) {
            std::string act(static_cast<const char*>(a_msg->data));
            if (auto* tasks = SKSE::GetTaskInterface()) {
                tasks->AddTask([act = std::move(act)]() {
                    if (act == "open") {
                        TamrielRenown::OverlayRenderer::GetSingleton().SetOpen(true);
                    } else if (act == "close") {
                        TamrielRenown::OverlayRenderer::GetSingleton().SetOpen(false);
                    } else if (act == "toggle") {
                        TamrielRenown::OverlayRenderer::GetSingleton().ToggleOpen();
                    } else if (act == "reload") {
                        TamrielRenown::Config::GetSingleton().Load();
                        TamrielRenown::Localization::GetSingleton().Load(TamrielRenown::Config::GetSingleton().language);
                    }
                });
            }
        }
    }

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
        case SKSE::MessagingInterface::kPostLoad:
            if (auto* mi = SKSE::GetMessagingInterface()) {
                mi->RegisterListener("ResonanceHub", OnResonanceHubMessage);
            }
            break;

        case SKSE::MessagingInterface::kDataLoaded:
            TamrielRenown::Config::GetSingleton().Load();
            TamrielRenown::Localization::GetSingleton().Load(TamrielRenown::Config::GetSingleton().language);
            TamrielRenown::RenownManager::GetSingleton().InitializeForms();
            TamrielRenown::Events::Register();
            TamrielRenown::OverlayRenderer::GetSingleton().RegisterSMF();
            TamrielRenown::OverlayRenderer::GetSingleton().RegisterInputSink();
            RegisterWithResonanceHub();
            SKSE::log::info("TamrielRenown v1.2.0: Fully initialized (Native SMF Panel/Popup + Crisp 2x Font + ResonanceHub v2 Bridge + TRP/HDR RenderBridge, SE/AE/1.7.104+ ready).");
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

    SKSE::log::info("TamrielRenown v1.2.0 loading...");

    TamrielRenown::Serialization::Register();

    if (auto* messaging = SKSE::GetMessagingInterface()) {
        messaging->RegisterListener(OnSKSEMessage);
    }

    return true;
}
