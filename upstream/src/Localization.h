// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

namespace TamrielRenown
{
    class Localization
    {
    public:
        static Localization& GetSingleton() noexcept
        {
            static Localization instance;
            return instance;
        }

        static std::filesystem::path GetTranslationsDir()
        {
            return std::filesystem::path("Data") / "SKSE" / "Plugins" / "TamrielRenown" / "Translations";
        }

        void Load(std::string_view a_langCode)
        {
            std::scoped_lock lock(_mutex);
            _strings.clear();
            _activeLanguage = a_langCode.empty() ? "en" : std::string(a_langCode);

            const auto dir = GetTranslationsDir();
            LoadFileUnlocked(dir / "en.json");
            if (_activeLanguage != "en") {
                LoadFileUnlocked(dir / (_activeLanguage + ".json"));
            }
        }

        [[nodiscard]] const char* Tr(std::string_view a_key, const char* a_fallback) const
        {
            std::scoped_lock lock(_mutex);
            if (auto it = _strings.find(std::string(a_key)); it != _strings.end()) {
                return it->second.c_str();
            }
            return a_fallback;
        }

        [[nodiscard]] std::string Format(
            std::string_view a_key,
            std::string_view a_fallback,
            std::initializer_list<std::string_view> a_args) const
        {
            std::string out(Tr(a_key, std::string(a_fallback).c_str()));
            std::size_t idx = 0;
            for (const auto arg : a_args) {
                const std::string token = "{" + std::to_string(idx++) + "}";
                std::size_t pos = 0;
                while ((pos = out.find(token, pos)) != std::string::npos) {
                    out.replace(pos, token.size(), arg);
                    pos += arg.size();
                }
            }
            return out;
        }

    private:
        Localization() = default;

        void LoadFileUnlocked(const std::filesystem::path& a_path)
        {
            std::error_code ec;
            if (!std::filesystem::exists(a_path, ec)) return;
            try {
                std::ifstream f(a_path);
                nlohmann::json j;
                f >> j;
                if (!j.is_object()) return;
                for (auto it = j.begin(); it != j.end(); ++it) {
                    if (!it.key().empty() && it.key()[0] == '_') continue;
                    if (it.value().is_string()) {
                        _strings[it.key()] = it.value().get<std::string>();
                    }
                }
            } catch (const std::exception& e) {
                SKSE::log::warn("TamrielRenown: Failed parsing translation {}: {}", a_path.string(), e.what());
            }
        }

        mutable std::mutex                           _mutex;
        std::string                                  _activeLanguage{ "en" };
        std::unordered_map<std::string, std::string> _strings;
    };
}
