// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "RenownUI.h"
#include "Config.h"
#include "Localization.h"
#include "OverlayRenderer.h"
#include "RenownManager.h"
#include "ResonanceHubBridge.h"

namespace TamrielRenown
{
    namespace
    {
        std::string FormatGold(std::int64_t a_val)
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

        ImVec4 HoldRankColor(HoldRank a_rank) noexcept
        {
            switch (a_rank) {
            case HoldRank::ReveredChampion:    return ImVec4(0.98f, 0.82f, 0.36f, 1.0f);
            case HoldRank::HonoredProtector:   return ImVec4(0.38f, 0.92f, 0.58f, 1.0f);
            case HoldRank::TrustedAlly:        return ImVec4(0.56f, 0.86f, 0.98f, 1.0f);
            case HoldRank::Stranger:           return ImVec4(0.84f, 0.82f, 0.76f, 1.0f);
            case HoldRank::DistrustedOutsider: return ImVec4(0.96f, 0.68f, 0.34f, 1.0f);
            case HoldRank::SuspectedCriminal:  return ImVec4(0.96f, 0.44f, 0.36f, 1.0f);
            case HoldRank::ReviledOutlaw:      return ImVec4(0.95f, 0.24f, 0.28f, 1.0f);
            default:                           return ImVec4(0.84f, 0.82f, 0.76f, 1.0f);
            }
        }

        ImVec4 ArchetypeColor(AlignmentArchetype a_arch) noexcept
        {
            switch (a_arch) {
            case AlignmentArchetype::LivingLegend:
            case AlignmentArchetype::ParagonOfTheNine:
            case AlignmentArchetype::FolkHero:
            case AlignmentArchetype::PromisingSellsword:
                return ImVec4(0.98f, 0.82f, 0.38f, 1.0f);
            case AlignmentArchetype::NightmareOfSkyrim:
            case AlignmentArchetype::DreadScourge:
            case AlignmentArchetype::NotoriousOutlaw:
            case AlignmentArchetype::PettyCutpurse:
                return ImVec4(0.96f, 0.36f, 0.38f, 1.0f);
            case AlignmentArchetype::ShadowWarlord:
            case AlignmentArchetype::RuthlessAntiHero:
            case AlignmentArchetype::GrayMercenary:
                return ImVec4(0.76f, 0.64f, 0.98f, 1.0f);
            default:
                return ImVec4(0.86f, 0.84f, 0.78f, 1.0f);
            }
        }

        ImVec4 ChronicleKindColor(std::uint8_t a_kind) noexcept
        {
            switch (a_kind) {
            case 1:  return ImVec4(0.40f, 0.92f, 0.60f, 1.0f); // Fame
            case 2:  return ImVec4(0.96f, 0.40f, 0.42f, 1.0f); // Infamy
            case 3:  return ImVec4(0.98f, 0.82f, 0.36f, 1.0f); // Title Unlocked
            case 4:  return ImVec4(0.56f, 0.84f, 0.98f, 1.0f); // Penance / Charity
            case 5:  return ImVec4(0.82f, 0.70f, 0.98f, 1.0f); // Rumor
            default: return ImVec4(0.86f, 0.84f, 0.78f, 1.0f);
            }
        }
    }

    RenownUI& RenownUI::GetSingleton() noexcept
    {
        static RenownUI instance;
        return instance;
    }

    void RenownUI::InitThemeAndFonts()
    {
        auto& io = ImGui::GetIO();

        static const ImWchar kLatinExtRanges[] = {
            0x0020, 0x00FF,
            0x0100, 0x024F,
            0x0400, 0x04FF,
            0x2010, 0x205E,
            0x2190, 0x2199,
            0
        };

        auto loadFontWithUnicode = [&](float a_size, bool a_mergeCjk) -> ImFont* {
            ImFontConfig baseCfg{};
            baseCfg.OversampleH = 2;
            baseCfg.OversampleV = 2;

            ImFont* font = nullptr;
            const char* primaryPaths[] = {
                "C:/Windows/Fonts/segoeui.ttf",
                "C:/Windows/Fonts/arial.ttf"
            };
            for (const char* p : primaryPaths) {
                if (std::filesystem::exists(p)) {
                    font = io.Fonts->AddFontFromFileTTF(p, a_size, &baseCfg, kLatinExtRanges);
                    if (font) break;
                }
            }
            if (!font) {
                font = io.Fonts->AddFontDefault();
            }

            if (a_mergeCjk) {
                ImFontConfig mergeCfg{};
                mergeCfg.MergeMode = true;
                mergeCfg.PixelSnapH = true;
                const char* cjkPaths[] = {
                    "C:/Windows/Fonts/msyh.ttc",
                    "C:/Windows/Fonts/simhei.ttf",
                    "C:/Windows/Fonts/meiryo.ttc",
                    "C:/Windows/Fonts/malgun.ttf"
                };
                for (const char* p : cjkPaths) {
                    if (std::filesystem::exists(p)) {
                        io.Fonts->AddFontFromFileTTF(p, a_size, &mergeCfg, io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
                        break;
                    }
                }
            }
            return font;
        };

        const auto lang = Config::GetSingleton().language;
        const bool wantCjk =
            lang.starts_with("zh") || lang.starts_with("ja") || lang.starts_with("ko") ||
            lang.starts_with("cn") || lang.starts_with("tw");

        _fontRegular = loadFontWithUnicode(16.5f, wantCjk);
        _fontTitle   = loadFontWithUnicode(23.5f, wantCjk);
        io.FontDefault = _fontRegular;

        // Imperial Heraldry Obsidian, Gold & Crimson Theme
        ImGuiStyle& st = ImGui::GetStyle();
        st.WindowPadding     = ImVec2(18.0f, 15.0f);
        st.FramePadding      = ImVec2(10.0f, 6.0f);
        st.ItemSpacing       = ImVec2(10.0f, 8.0f);
        st.WindowRounding    = 8.0f;
        st.ChildRounding     = 6.0f;
        st.FrameRounding     = 5.0f;
        st.TabRounding       = 5.0f;
        st.GrabRounding      = 4.0f;
        st.WindowBorderSize  = 1.5f;
        st.FrameBorderSize   = 1.0f;

        auto& c = st.Colors;
        c[ImGuiCol_WindowBg]            = ImVec4(0.06f, 0.06f, 0.09f, 0.96f);
        c[ImGuiCol_ChildBg]             = ImVec4(0.09f, 0.09f, 0.13f, 0.93f);
        c[ImGuiCol_PopupBg]             = ImVec4(0.08f, 0.08f, 0.12f, 0.98f);
        c[ImGuiCol_Border]              = ImVec4(0.76f, 0.58f, 0.24f, 0.58f);
        c[ImGuiCol_Text]                = ImVec4(0.94f, 0.91f, 0.85f, 1.00f);
        c[ImGuiCol_TextDisabled]        = ImVec4(0.58f, 0.56f, 0.52f, 1.00f);
        c[ImGuiCol_TitleBg]             = ImVec4(0.08f, 0.08f, 0.11f, 1.00f);
        c[ImGuiCol_TitleBgActive]       = ImVec4(0.14f, 0.11f, 0.10f, 1.00f);
        c[ImGuiCol_FrameBg]             = ImVec4(0.13f, 0.13f, 0.18f, 1.00f);
        c[ImGuiCol_FrameBgHovered]      = ImVec4(0.21f, 0.19f, 0.25f, 1.00f);
        c[ImGuiCol_FrameBgActive]       = ImVec4(0.28f, 0.22f, 0.16f, 1.00f);
        c[ImGuiCol_Button]              = ImVec4(0.25f, 0.19f, 0.11f, 0.95f);
        c[ImGuiCol_ButtonHovered]       = ImVec4(0.42f, 0.31f, 0.15f, 1.00f);
        c[ImGuiCol_ButtonActive]        = ImVec4(0.56f, 0.42f, 0.18f, 1.00f);
        c[ImGuiCol_Header]              = ImVec4(0.32f, 0.24f, 0.13f, 0.88f);
        c[ImGuiCol_HeaderHovered]       = ImVec4(0.46f, 0.35f, 0.17f, 0.94f);
        c[ImGuiCol_HeaderActive]        = ImVec4(0.56f, 0.43f, 0.19f, 1.00f);
        c[ImGuiCol_Tab]                 = ImVec4(0.11f, 0.11f, 0.15f, 1.00f);
        c[ImGuiCol_TabHovered]          = ImVec4(0.38f, 0.27f, 0.14f, 1.00f);
        c[ImGuiCol_TabSelected]         = ImVec4(0.48f, 0.35f, 0.15f, 1.00f);
        c[ImGuiCol_SliderGrab]          = ImVec4(0.86f, 0.70f, 0.28f, 1.00f);
        c[ImGuiCol_SliderGrabActive]    = ImVec4(0.98f, 0.82f, 0.36f, 1.00f);
        c[ImGuiCol_CheckMark]           = ImVec4(0.94f, 0.78f, 0.32f, 1.00f);
        c[ImGuiCol_Separator]           = ImVec4(0.68f, 0.54f, 0.22f, 0.42f);
        c[ImGuiCol_TableHeaderBg]       = ImVec4(0.15f, 0.13f, 0.12f, 1.00f);
        c[ImGuiCol_TableBorderStrong]   = ImVec4(0.58f, 0.46f, 0.20f, 0.56f);
        c[ImGuiCol_TableBorderLight]    = ImVec4(0.30f, 0.27f, 0.24f, 0.42f);
    }

    void RenownUI::FinishKeybindCapture(std::uint32_t a_vk)
    {
        auto& cfg = Config::GetSingleton();
        cfg.toggleKeyVK = a_vk;
        cfg.Save();
        _capturingKeybind.store(false, std::memory_order_release);
        PushStatus(std::format("Codex hotkey rebound to [{}].", Config::VirtualKeyToLabel(a_vk)), false);
    }

    void RenownUI::PushStatus(std::string a_msg, bool a_isError)
    {
        std::scoped_lock lock(_statusMutex);
        _statusMessage = std::move(a_msg);
        _statusIsError = a_isError;
        _statusUntilTime = ImGui::GetCurrentContext() ? (ImGui::GetTime() + 6.0) : 6.0;
    }

    void RenownUI::RenderMainCodex()
    {
        const auto& cfg = Config::GetSingleton();
        const auto& loc = Localization::GetSingleton();
        const auto snap = RenownManager::GetSingleton().GetUISnapshot();

        const auto& io = ImGui::GetIO();
        const float winW = std::min(io.DisplaySize.x * 0.88f, 1340.0f * cfg.uiScale);
        const float winH = std::min(io.DisplaySize.y * 0.88f, 820.0f * cfg.uiScale);

        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(winW, winH), ImGuiCond_Always);

        constexpr ImGuiWindowFlags kFlags =
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoTitleBar;

        if (!ImGui::Begin("TamrielRenownCodex", nullptr, kFlags)) {
            ImGui::End();
            return;
        }

        if (_fontTitle) ImGui::PushFont(_fontTitle);
        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.38f, 1.0f), "%s", loc.Tr("ui.title", "TAMRIEL RENOWN"));
        if (_fontTitle) ImGui::PopFont();

        ImGui::SameLine();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 6.0f);
        ImGui::TextColored(ImVec4(0.68f, 0.72f, 0.80f, 1.0f),
            "v1.0.0  |  %s: %s  |  %s %.1f  |  %s: %s",
            loc.Tr("ui.hold", "Hold"),
            snap.inKnownHold ? GetHoldName(snap.currentHold) : "Wilderness",
            loc.Tr("ui.day", "Day"),
            snap.currentGameDay,
            loc.Tr("ui.purse", "Purse"),
            FormatGold(snap.playerGold).c_str());

        if (snap.wearingDisguiseHood && cfg.enableHoodedAnonymity) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.78f, 0.68f, 0.98f, 1.0f), " | [Hooded Anonymity Active]");
        }
        if (snap.estatesModLoaded || snap.exchangeModLoaded) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.38f, 0.92f, 0.62f, 1.0f), " | [Tamriel Suite Linked]");
        }

        const auto& renderer = OverlayRenderer::GetSingleton();
        const std::string keyTag = (renderer.IsNativeHotkeyEnabled() && cfg.toggleKeyVK != 0)
            ? Config::VirtualKeyToLabel(cfg.toggleKeyVK)
            : std::string("ESC");
        const std::string closeLabel = std::format("{} [{}]", loc.Tr("ui.close", "Close"), keyTag);
        const float closeW = ImGui::CalcTextSize(closeLabel.c_str()).x + 28.0f;
        const bool hubLoaded = ResonanceHubBridge::IsHubLoaded();
        const float hubW = hubLoaded ? 148.0f : 0.0f;
        const float totalRightW = closeW + (hubLoaded ? (hubW + 8.0f) : 0.0f);
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - totalRightW);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 4.0f);
        if (hubLoaded) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.32f, 0.25f, 0.11f, 0.96f));
            if (ImGui::Button("< Resonance Hub", ImVec2(hubW, 30.0f))) {
                ResonanceHubBridge::ReturnToHub([]() { OverlayRenderer::GetSingleton().SetOpen(false); });
            }
            ImGui::PopStyleColor();
            ImGui::SameLine();
        }
        if (ImGui::Button(closeLabel.c_str(), ImVec2(closeW, 30.0f))) {
            OverlayRenderer::GetSingleton().SetOpen(false);
        }

        ImGui::Separator();

        RenderOverviewBanner(snap);

        {
            std::scoped_lock lock(_statusMutex);
            if (!_statusMessage.empty() && ImGui::GetTime() <= _statusUntilTime) {
                const ImVec4 col = _statusIsError
                    ? ImVec4(0.98f, 0.44f, 0.40f, 1.0f)
                    : ImVec4(0.42f, 0.92f, 0.62f, 1.0f);
                ImGui::TextColored(col, ">> %s", _statusMessage.c_str());
            }
        }

        if (ImGui::BeginTabBar("RenownTabs")) {
            if (ImGui::BeginTabItem(loc.Tr("tab.holds", "Nine Holds & Solstheim Standing"))) {
                RenderHoldsStandingTab(snap);
                ImGui::EndTabItem();
            }
            const std::string tTitles = std::format("{} ({}/{})", loc.Tr("tab.titles", "Epithets, Titles & Factions"), snap.unlockedTitleCount, kTitleCount);
            if (ImGui::BeginTabItem(tTitles.c_str())) {
                RenderTitlesAndFactionsTab(snap);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem(loc.Tr("tab.chronicle", "Deeds Chronicle & Penance"))) {
                RenderChronicleAndPenanceTab(snap);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem(loc.Tr("tab.settings", "Settings & Presets"))) {
                RenderSettingsTab(snap);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }

        ImGui::End();
    }

    void RenownUI::RenderOverviewBanner(const UISnapshot& a_snap)
    {
        const char* activeTitle = GetArchetypeName(a_snap.archetype);
        if (a_snap.selectedTitleIdx >= 0 && a_snap.selectedTitleIdx < static_cast<int>(kTitleCount) &&
            ((a_snap.unlockedTitleMask & (1u << static_cast<std::uint32_t>(a_snap.selectedTitleIdx))) != 0u)) {
            activeTitle = kTitleCatalog[static_cast<std::size_t>(a_snap.selectedTitleIdx)].name;
        }

        ImGui::BeginChild("RenownBanner", ImVec2(0.0f, 94.0f), ImGuiChildFlags_Border);
        if (ImGui::BeginTable("RenownKpi", 4, ImGuiTableFlags_SizingStretchSame)) {
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(ImVec4(0.72f, 0.66f, 0.56f, 1.0f), "KNOWN ACROSS SKYRIM AS");
            ImGui::TextColored(ArchetypeColor(a_snap.archetype), "%s", activeTitle);
            ImGui::TextDisabled("Archetype: %s", GetArchetypeName(a_snap.archetype));

            ImGui::TableSetColumnIndex(1);
            ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "HEROIC FAME: %.0f", a_snap.fame);
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.86f, 0.68f, 0.24f, 1.0f));
            ImGui::ProgressBar(std::clamp(a_snap.fame / 500.0f, 0.0f, 1.0f), ImVec2(-1.0f, 16.0f), "");
            ImGui::PopStyleColor();
            ImGui::TextDisabled("Dragons: %d | Cleared: %d | Quests: %d",
                a_snap.dragonsSlain, a_snap.dungeonsCleared, a_snap.questsCredited);

            ImGui::TableSetColumnIndex(2);
            ImGui::TextColored(ImVec4(0.96f, 0.38f, 0.40f, 1.0f), "DARK INFAMY: %.0f", a_snap.infamy);
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.78f, 0.20f, 0.24f, 1.0f));
            ImGui::ProgressBar(std::clamp(a_snap.infamy / 500.0f, 0.0f, 1.0f), ImVec2(-1.0f, 16.0f), "");
            ImGui::PopStyleColor();
            ImGui::TextDisabled("Daedric Pacts: %d | Charity Deeds: %d", a_snap.daedricPacts, a_snap.donationsMade);

            ImGui::TableSetColumnIndex(3);
            ImGui::TextColored(ImVec4(0.56f, 0.84f, 0.98f, 1.0f), "ACTIVE HOLD AURA");
            if (a_snap.aura.hoodedDisguise) {
                ImGui::TextColored(ImVec4(0.78f, 0.68f, 0.98f, 1.0f), "Concealed Under Hood");
                ImGui::TextDisabled("Hold notoriety penalties suppressed");
            } else if (!a_snap.aura.active) {
                ImGui::TextDisabled("Pure Roleplay Mode (No Stat Buffs)");
                ImGui::TextDisabled("Enable Passive Auras in Settings");
            } else {
                ImGui::TextWrapped("%s", a_snap.aura.summary.c_str());
            }

            ImGui::EndTable();
        }
        ImGui::EndChild();
    }

    void RenownUI::RenderHoldsStandingTab(const UISnapshot& a_snap)
    {
        ImGui::TextColored(ImVec4(0.90f, 0.86f, 0.76f, 1.0f), "%s", GetArchetypeDesc(a_snap.archetype));
        ImGui::Spacing();

        constexpr ImGuiTableFlags kFlags =
            ImGuiTableFlags_Borders |
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_SizingStretchProp;

        if (ImGui::BeginTable("HoldsStandingTbl", 7, kFlags, ImVec2(0.0f, 0.0f))) {
            ImGui::TableSetupColumn("Hold & Capital", ImGuiTableColumnFlags_WidthStretch, 1.5f);
            ImGui::TableSetupColumn("Standing (-100..+100)", ImGuiTableColumnFlags_WidthStretch, 1.5f);
            ImGui::TableSetupColumn("Local Rank", ImGuiTableColumnFlags_WidthStretch, 1.3f);
            ImGui::TableSetupColumn("Dragons", ImGuiTableColumnFlags_WidthFixed, 68.0f);
            ImGui::TableSetupColumn("Clears", ImGuiTableColumnFlags_WidthFixed, 62.0f);
            ImGui::TableSetupColumn("Live Bounty", ImGuiTableColumnFlags_WidthFixed, 92.0f);
            ImGui::TableSetupColumn("Local Sentiment / Politics", ImGuiTableColumnFlags_WidthStretch, 1.6f);
            ImGui::TableHeadersRow();

            for (std::size_t h = 0; h < kHoldCount; ++h) {
                const auto& row = a_snap.holds[h];
                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                ImGui::TextColored(row.playerHere ? ImVec4(0.98f, 0.82f, 0.38f, 1.0f) : ImVec4(0.92f, 0.90f, 0.85f, 1.0f),
                    "%s%s (%s)", row.playerHere ? "* " : "", GetHoldName(row.hold), GetHoldCapital(row.hold));

                ImGui::TableSetColumnIndex(1);
                const float norm = std::clamp((row.standing + 100.0f) / 200.0f, 0.0f, 1.0f);
                const ImVec4 barCol = row.standing >= 15.0f
                    ? ImVec4(0.24f, 0.74f, 0.44f, 0.90f)
                    : (row.standing <= -10.0f ? ImVec4(0.78f, 0.22f, 0.24f, 0.90f) : ImVec4(0.55f, 0.54f, 0.48f, 0.85f));
                ImGui::PushStyleColor(ImGuiCol_PlotHistogram, barCol);
                const std::string barTxt = std::format("{:+.0f}", row.standing);
                ImGui::ProgressBar(norm, ImVec2(-1.0f, 18.0f), barTxt.c_str());
                ImGui::PopStyleColor();

                ImGui::TableSetColumnIndex(2);
                ImGui::TextColored(HoldRankColor(row.rank), "%s", GetHoldRankName(row.rank));

                ImGui::TableSetColumnIndex(3);
                ImGui::Text("%d", row.dragonsSlain);

                ImGui::TableSetColumnIndex(4);
                ImGui::Text("%d", row.dungeonsCleared);

                ImGui::TableSetColumnIndex(5);
                ImGui::TextColored(row.liveBounty > 0 ? ImVec4(0.96f, 0.38f, 0.38f, 1.0f) : ImVec4(0.58f, 0.64f, 0.60f, 1.0f),
                    "%s", FormatGold(row.liveBounty).c_str());

                ImGui::TableSetColumnIndex(6);
                ImGui::TextDisabled("%s", row.politicsNote);
            }
            ImGui::EndTable();
        }
    }

    void RenownUI::RenderTitlesAndFactionsTab(const UISnapshot& a_snap)
    {
        const float leftW = ImGui::GetContentRegionAvail().x * 0.66f;

        ImGui::BeginChild("TitlesList", ImVec2(leftW, 0.0f), ImGuiChildFlags_Border);
        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "UNLOCKABLE HERALDRY TITLES & EPITHETS");
        ImGui::SameLine();
        if (ImGui::SmallButton("Use Auto Archetype")) {
            RenownManager::GetSingleton().QueueSelectTitle(-1);
        }
        ImGui::Separator();

        if (ImGui::BeginTable("TitlesTbl", 3, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
            ImGui::TableSetupColumn("Title / Epithet", ImGuiTableColumnFlags_WidthStretch, 1.3f);
            ImGui::TableSetupColumn("Unlock Condition & Lore", ImGuiTableColumnFlags_WidthStretch, 2.4f);
            ImGui::TableSetupColumn("Equip", ImGuiTableColumnFlags_WidthFixed, 96.0f);
            ImGui::TableHeadersRow();

            for (std::size_t i = 0; i < kTitleCount; ++i) {
                const auto& def = kTitleCatalog[i];
                const bool unlocked = ((a_snap.unlockedTitleMask & (1u << static_cast<std::uint32_t>(i))) != 0u);
                const bool equipped = (a_snap.selectedTitleIdx == static_cast<int>(i));

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                if (unlocked) {
                    const ImVec4 col = def.isDark ? ImVec4(0.96f, 0.44f, 0.48f, 1.0f) : ImVec4(0.98f, 0.82f, 0.38f, 1.0f);
                    ImGui::TextColored(col, "%s", def.name);
                } else {
                    ImGui::TextDisabled("%s (Locked)", def.name);
                }

                ImGui::TableSetColumnIndex(1);
                ImGui::TextWrapped("%s", def.unlockRule);
                if (unlocked) {
                    ImGui::TextDisabled("\"%s\"", def.flavorQuote);
                }

                ImGui::TableSetColumnIndex(2);
                if (equipped) {
                    ImGui::TextColored(ImVec4(0.40f, 0.92f, 0.60f, 1.0f), "ACTIVE");
                } else if (unlocked) {
                    const std::string btn = std::format("Wear##ttl_{}", i);
                    if (ImGui::Button(btn.c_str(), ImVec2(-1.0f, 26.0f))) {
                        RenownManager::GetSingleton().QueueSelectTitle(static_cast<std::int8_t>(i));
                    }
                } else {
                    ImGui::TextDisabled("Locked");
                }
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();

        ImGui::SameLine();

        ImGui::BeginChild("FactionsPanel", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Border);
        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "KNOWN ALLEGIANCES & DEEDS");
        ImGui::Separator();

        auto factionBadge = [](const char* a_label, bool a_member, bool a_dark) {
            if (a_member) {
                ImGui::TextColored(a_dark ? ImVec4(0.96f, 0.42f, 0.46f, 1.0f) : ImVec4(0.40f, 0.92f, 0.60f, 1.0f), "[MEMBER] %s", a_label);
            } else {
                ImGui::TextDisabled("[  --  ] %s", a_label);
            }
        };

        factionBadge("The Companions (Whiterun)", a_snap.inCompanions, false);
        factionBadge("College of Winterhold", a_snap.inCollege, false);
        factionBadge("Imperial Legion", a_snap.inImperial, false);
        factionBadge("Stormcloak Rebellion", a_snap.inStormcloaks, false);
        factionBadge("The Dawnguard", a_snap.inDawnguard, false);
        ImGui::Spacing();
        factionBadge("Thieves Guild (Riften)", a_snap.inThievesGuild, true);
        factionBadge("Dark Brotherhood", a_snap.inDarkBrotherhood, true);
        factionBadge("Volkihar Vampire Court", a_snap.inVolkihar, true);
        factionBadge("Circle Werewolf Blood", a_snap.isWerewolf, true);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.56f, 0.84f, 0.98f, 1.0f), "COMBAT & EXPLORATION RECORD");
        ImGui::Text("Dragons Slain: %d", a_snap.dragonsSlain);
        ImGui::Text("Undead Purged: %d", a_snap.undeadSlain);
        ImGui::Text("Bandits Defeated: %d", a_snap.banditsSlain);
        ImGui::Text("Forsworn Defeated: %d", a_snap.forswornSlain);
        ImGui::Text("Dungeons / Mines Cleared: %d", a_snap.dungeonsCleared);
        ImGui::Text("Major Quests Credited: %d", a_snap.questsCredited);
        ImGui::Text("Daedric Pacts Completed: %d", a_snap.daedricPacts);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "MID-SAVE RETROACTIVE SYNC");
        ImGui::TextWrapped("Already mid-playthrough? Scan completed vanilla/DLC quests and faction memberships anytime:");
        if (ImGui::Button("Sync Completed Quests & Factions", ImVec2(-1.0f, 30.0f))) {
            RenownManager::GetSingleton().QueueRunRetroactiveSync();
        }
        ImGui::EndChild();
    }

    void RenownUI::RenderChronicleAndPenanceTab(const UISnapshot& a_snap)
    {
        const float leftW = ImGui::GetContentRegionAvail().x * 0.42f;

        // Left: Temple Charity, Bards' Ballads & Rumor Preview
        ImGui::BeginChild("PenanceActions", ImVec2(leftW, 0.0f), ImGuiChildFlags_Border);
        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "TEMPLE CHARITY & REDEMPTION");
        ImGui::TextWrapped("Make a generous offering to the Temples of the Nine Divines. Cleanses -25 Dark Infamy and restores +8 Standing across Holds where you are distrusted.");
        const bool canCharity = (a_snap.playerGold >= a_snap.charityCost) && (a_snap.infamy >= 1.0f);
        const std::string charityLbl = std::format("Donate Temple Alms ({})", FormatGold(a_snap.charityCost));
        ImGui::BeginDisabled(!canCharity);
        if (ImGui::Button(charityLbl.c_str(), ImVec2(-1.0f, 32.0f))) {
            RenownManager::GetSingleton().QueueDonateTempleCharity();
        }
        ImGui::EndDisabled();
        if (a_snap.infamy < 1.0f) {
            ImGui::TextDisabled("Your conscience is clear (0 Infamy to cleanse).");
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.56f, 0.84f, 0.98f, 1.0f), "COMMISSION BARD BALLADS & TOWN CRIERS");
        ImGui::TextWrapped("Sponsor traveling bards and town criers in a chosen Hold to spread tales of your deeds (+10 Hold Standing & +8 Fame).");

        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::BeginCombo("##BalladHold", GetHoldName(static_cast<HoldId>(_selectedBalladHold)))) {
            for (int h = 0; h < static_cast<int>(kHoldCount); ++h) {
                if (ImGui::Selectable(GetHoldName(static_cast<HoldId>(h)), _selectedBalladHold == h)) {
                    _selectedBalladHold = h;
                }
            }
            ImGui::EndCombo();
        }

        const bool canBallad = a_snap.playerGold >= a_snap.balladCost;
        const std::string balladLbl = std::format("Sponsor Ballads in {} ({})",
            GetHoldName(static_cast<HoldId>(_selectedBalladHold)), FormatGold(a_snap.balladCost));
        ImGui::BeginDisabled(!canBallad);
        if (ImGui::Button(balladLbl.c_str(), ImVec2(-1.0f, 32.0f))) {
            RenownManager::GetSingleton().QueueCommissionBardBallad(static_cast<HoldId>(_selectedBalladHold));
        }
        ImGui::EndDisabled();

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.82f, 0.70f, 0.98f, 1.0f), "AMBIENT TAVERN & GUARD RUMORS");
        ImGui::TextWrapped("Hear what citizens in your current Hold are whispering about your legend right now:");
        if (ImGui::Button("Listen to Current Hold Rumor", ImVec2(-1.0f, 30.0f))) {
            RenownManager::GetSingleton().QueueTriggerSampleRumor();
        }
        ImGui::EndChild();

        ImGui::SameLine();

        // Right: Deed & Rumor Chronicle
        ImGui::BeginChild("ChronicleLog", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Border);
        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "CHRONICLE OF DEEDS & REPUTATION");
        ImGui::Separator();

        if (a_snap.chronicle.empty()) {
            ImGui::TextDisabled("No recorded deeds yet. Slay a dragon, clear a dungeon, or run Retroactive Sync!");
        } else {
            for (auto it = a_snap.chronicle.rbegin(); it != a_snap.chronicle.rend(); ++it) {
                ImGui::TextColored(ImVec4(0.60f, 0.62f, 0.68f, 1.0f), "[Day %.1f]", it->gameDay);
                ImGui::SameLine();
                ImGui::TextColored(ChronicleKindColor(it->kind), "%s", it->text.c_str());
            }
        }
        ImGui::EndChild();
    }

    void RenownUI::RenderSettingsTab(const UISnapshot&)
    {
        auto& cfg = Config::GetSingleton();
        bool changed = false;

        ImGui::BeginChild("RenownSettings", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Border);

        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "ONE-CLICK ROLEPLAY PRESETS");
        if (ImGui::Button("Balanced Legend (Recommended)", ImVec2(250.0f, 32.0f))) {
            cfg.ApplyPreset(RenownPreset::BalancedLegend);
            cfg.Save();
            RenownManager::GetSingleton().ReloadConfigAndRefresh();
            PushStatus("Applied Balanced Legend preset.", false);
        }
        ImGui::SameLine();
        if (ImGui::Button("Gritty Realism", ImVec2(170.0f, 32.0f))) {
            cfg.ApplyPreset(RenownPreset::GrittyRealism);
            cfg.Save();
            RenownManager::GetSingleton().ReloadConfigAndRefresh();
            PushStatus("Applied Gritty Realism preset.", false);
        }
        ImGui::SameLine();
        if (ImGui::Button("Pure Roleplay (No Stat Buffs)", ImVec2(240.0f, 32.0f))) {
            cfg.ApplyPreset(RenownPreset::PureRoleplayOnly);
            cfg.Save();
            RenownManager::GetSingleton().ReloadConfigAndRefresh();
            PushStatus("Applied Pure Roleplay preset (all passive stat deltas cleared cleanly).", false);
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "GENERAL & HOTKEY");

        changed |= ImGui::Checkbox("Enable Tamriel Renown", &cfg.enabled);
        changed |= ImGui::Checkbox("Pause Game While Codex Is Open", &cfg.pauseGameWhenOpen);
        changed |= ImGui::Checkbox("Show Milestone & Rumor Notifications", &cfg.enableNotifications);

        const bool capturing = _capturingKeybind.load(std::memory_order_acquire);
        const std::string keyLbl = capturing
            ? "Press any key now... (ESC to cancel)"
            : std::format("Codex Hotkey: [{}]  (Click to Rebind)", Config::VirtualKeyToLabel(cfg.toggleKeyVK));
        if (ImGui::Button(keyLbl.c_str(), ImVec2(340.0f, 30.0f))) {
            if (capturing) CancelKeybindCapture();
            else StartKeybindCapture();
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(160.0f);
        changed |= ImGui::SliderFloat("UI Scale", &cfg.uiScale, 0.80f, 1.35f, "%.2fx");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "GAMEPLAY SYSTEMS & TUNING");

        changed |= ImGui::Checkbox("Enable Hold & Archetype Passive Auras (+Speech / +Sneak / Shout)", &cfg.enablePassiveAuras);
        changed |= ImGui::Checkbox("Enable Infamy Speech Penalty in Honest Holds", &cfg.enableInfamyPenalties);
        changed |= ImGui::Checkbox("Enable Ambient City & Tavern Rumors", &cfg.enableAmbientRumors);
        changed |= ImGui::Checkbox("Enable Hooded Anonymity (Mask/Hood Hides Notoriety)", &cfg.enableHoodedAnonymity);
        changed |= ImGui::Checkbox("Enable Civil War Hold Politics Modifiers", &cfg.enableCivilWarPolitics);
        changed |= ImGui::Checkbox("Auto-Sync Past Quests on First Mid-Save Load", &cfg.enableRetroactiveSync);

        ImGui::SetNextItemWidth(340.0f);
        changed |= ImGui::SliderFloat("Fame Gain Multiplier", &cfg.fameGainMultiplier, 0.25f, 3.00f, "%.2fx");
        ImGui::SetNextItemWidth(340.0f);
        changed |= ImGui::SliderFloat("Infamy Gain Multiplier", &cfg.infamyGainMultiplier, 0.25f, 3.00f, "%.2fx");
        ImGui::SetNextItemWidth(340.0f);
        changed |= ImGui::SliderFloat("Hold Standing Gain Multiplier", &cfg.holdStandingMultiplier, 0.25f, 3.00f, "%.2fx");
        ImGui::SetNextItemWidth(340.0f);
        changed |= ImGui::SliderFloat("Charity & Bard Ballad Cost Multiplier", &cfg.penanceCostMultiplier, 0.25f, 3.00f, "%.2fx");
        ImGui::SetNextItemWidth(340.0f);
        changed |= ImGui::SliderFloat("Ambient Rumor Cooldown", &cfg.rumorCooldownMinutes, 1.0f, 20.0f, "%.0f min");

        if (changed) {
            cfg.Save();
            RenownManager::GetSingleton().ReloadConfigAndRefresh();
        }

        ImGui::EndChild();
    }
}
