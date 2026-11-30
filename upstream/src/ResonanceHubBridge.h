// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub v2.0.0 Live Companion Bridge (Header-Only, Zero Hard Dependency)

#pragma once

#include <Windows.h>
#include <SKSE/SKSE.h>

#include <cstdint>
#include <string>
#include <string_view>

namespace ResonanceHubBridge
{
    inline constexpr std::uint32_t kMsgExecuteAction   = 0x52480001u;
    inline constexpr std::uint32_t kMsgSetHotkeysMuted = 0x52480002u;
    inline constexpr std::uint32_t kMsgRegisterMod     = 0x52480010u;
    inline constexpr std::uint32_t kMsgDiscoverMods    = 0x52480011u;

    using RegisterModJsonFn  = bool(__cdecl*)(const char* a_jsonUtf8);
    using OpenHubFn          = bool(__cdecl*)();
    using IsSingleKeyMutedFn = bool(__cdecl*)();

    inline HMODULE GetHubModule() noexcept
    {
        return GetModuleHandleW(L"ResonanceHub.dll");
    }

    inline bool IsHubLoaded() noexcept
    {
        return GetHubModule() != nullptr;
    }

    inline bool RegisterMod(std::string_view a_jsonUtf8) noexcept
    {
        HMODULE mod = GetHubModule();
        if (!mod) return false;
        auto fn = reinterpret_cast<RegisterModJsonFn>(GetProcAddress(mod, "ResonanceHub_RegisterModJson"));
        if (!fn) return false;
        std::string copy(a_jsonUtf8);
        return fn(copy.c_str());
    }

    inline bool QuerySingleKeyMuted() noexcept
    {
        HMODULE mod = GetHubModule();
        if (!mod) return false;
        auto fn = reinterpret_cast<IsSingleKeyMutedFn>(GetProcAddress(mod, "ResonanceHub_IsSingleKeyMuted"));
        return fn ? fn() : false;
    }

    template <class CloseSelfFn>
    inline bool ReturnToHub(CloseSelfFn&& a_closeSelf)
    {
        HMODULE mod = GetHubModule();
        if (!mod) return false;
        auto openFn = reinterpret_cast<OpenHubFn>(GetProcAddress(mod, "ResonanceHub_OpenHub"));
        if (!openFn) return false;

        a_closeSelf();

        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([openFn]() {
                openFn();
            });
            return true;
        }
        return openFn();
    }
}
