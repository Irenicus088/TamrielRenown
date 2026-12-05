// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "RenownUI.h"
#include "Config.h"
#include "Localization.h"
#include "OverlayRenderer.h"
#include "RenownManager.h"
#include "ResonanceHubBridge.h"
#include "SmfUiBridge.h"

namespace UI = SmfUi;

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
        double NowSteadySeconds() noexcept
        {
            return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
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

        _fontRegular = loadFontWithUnicode(32.0f, wantCjk);
        _fontTitle   = loadFontWithUnicode(42.0f, wantCjk);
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
        _statusUntilTime = NowSteadySeconds() + 6.0;
    }

    void RenownUI::RenderMainCodex()
    {
        auto& cfg = Config::GetSingleton();
        const auto& loc = Localization::GetSingleton();
        const auto snap = RenownManager::GetSingleton().GetUISnapshot();
        const bool inSmf = SmfUi::IsInSmfRender();
        const float uiScale = std::clamp(cfg.uiScale, 0.80f, 1.80f);
        const float fontScale = std::clamp(cfg.fontScale, 0.80f, 2.20f);
        const float layoutScale = std::max(uiScale, 1.0f + (fontScale - 1.0f) * 0.55f);

        if (!inSmf) {
            constexpr float kBaseFontRatio = 16.5f / 32.0f;
            ImGui::GetIO().FontGlobalScale = fontScale * kBaseFontRatio;
        }

        const ImVec2 disp = UI::GetDisplaySize();
        const float winW = std::min(disp.x * 0.94f, 1340.0f * layoutScale);
        const float winH = std::min(disp.y * 0.92f, 820.0f * layoutScale);

        UI::SetNextWindowPos(ImVec2(disp.x * 0.5f, disp.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        UI::SetNextWindowSize(ImVec2(winW, winH), ImGuiCond_Always);

        if (inSmf) {
            UI::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.06f, 0.06f, 0.09f, 0.96f));
            UI::PushStyleColor(ImGuiCol_Border, ImVec4(0.76f, 0.58f, 0.24f, 0.72f));
            UI::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
            UI::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 14.0f));
        }

        constexpr ImGuiWindowFlags kFlags =
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoTitleBar;

        if (!UI::Begin("TamrielRenownCodex", nullptr, kFlags)) {
            UI::End();
            if (inSmf) { UI::PopStyleVar(2); UI::PopStyleColor(2); }
            return;
        }

        if (inSmf) {
            UI::SetWindowFontScale(fontScale);
        }

        if (_fontTitle) UI::PushFont(_fontTitle);
        UI::TextColored(ImVec4(0.96f, 0.80f, 0.38f, 1.0f), "%s", loc.Tr("ui.title", "TAMRIEL RENOWN"));
        if (_fontTitle) UI::PopFont();

        UI::SameLine();
        UI::AlignTextToFramePadding();
        UI::TextColored(ImVec4(0.68f, 0.72f, 0.80f, 1.0f),
            "v1.2.0  |  %s: %s  |  %s %.1f  |  %s: %s",
            loc.Tr("ui.hold", "Hold"),
            snap.inKnownHold ? GetHoldName(snap.currentHold) : "Wilderness",
            loc.Tr("ui.day", "Day"),
            snap.currentGameDay,
            loc.Tr("ui.purse", "Purse"),
            FormatGold(snap.playerGold).c_str());

        if (snap.wearingDisguiseHood && cfg.enableHoodedAnonymity) {
            UI::SameLine();
            UI::TextColored(ImVec4(0.78f, 0.68f, 0.98f, 1.0f), " | [Hooded Anonymity Active]");
        }
        if (snap.estatesModLoaded || snap.exchangeModLoaded) {
            UI::SameLine();
            UI::TextColored(ImVec4(0.38f, 0.92f, 0.62f, 1.0f), " | [Tamriel Suite Linked]");
        }

        if (SmfUi::DrawQuickFontButtons(cfg.fontScale, "tr_hdr")) {
            cfg.Save();
        }
        const auto& renderer = OverlayRenderer::GetSingleton();
        const std::string keyTag = (renderer.IsNativeHotkeyEnabled() && cfg.toggleKeyVK != 0)
            ? Config::VirtualKeyToLabel(cfg.toggleKeyVK)
            : std::string("ESC");
        const std::string closeLabel = std::format("{} [{}]", loc.Tr("ui.close", "Close"), keyTag);
        if (ResonanceHubBridge::IsHubLoaded()) {
            UI::PushStyleColor(ImGuiCol_Button, ImVec4(0.32f, 0.25f, 0.11f, 0.96f));
            if (UI::Button("< Resonance Hub")) {
                ResonanceHubBridge::ReturnToHub([]() { OverlayRenderer::GetSingleton().SetOpen(false); });
            }
            UI::PopStyleColor();
            UI::SameLine();
        }
        if (UI::Button(closeLabel.c_str())) {
            OverlayRenderer::GetSingleton().SetOpen(false);
        }

        UI::Separator();
        RenderTabsBody(snap);

        UI::End();
        if (inSmf) {
            UI::PopStyleVar(2);
            UI::PopStyleColor(2);
        }
    }

    void RenownUI::RenderForSMF()
    {
        auto& cfg = Config::GetSingleton();
        const float fontScale = std::clamp(cfg.fontScale, 0.80f, 2.20f);
        UI::SetWindowFontScale(fontScale);

        const auto snap = RenownManager::GetSingleton().GetUISnapshot();
        UI::TextColored(ImVec4(0.96f, 0.80f, 0.38f, 1.0f), "TAMRIEL RENOWN v1.2.0");
        UI::SameLine();
        UI::TextDisabled("|  %s  |  Purse: %s",
            snap.inKnownHold ? GetHoldName(snap.currentHold) : "Wilderness",
            FormatGold(snap.playerGold).c_str());
        if (SmfUi::DrawQuickFontButtons(cfg.fontScale, "tr_smf")) {
            cfg.Save();
        }
        UI::TextDisabled("");
        UI::Separator();

        RenderTabsBody(snap);
        UI::SetWindowFontScale(1.0f);
    }

    void RenownUI::RenderTabsBody(const UISnapshot& a_snap)
    {
        const auto& loc = Localization::GetSingleton();
        RenderOverviewBanner(a_snap);

        {
            std::scoped_lock lock(_statusMutex);
            if (!_statusMessage.empty() && NowSteadySeconds() <= _statusUntilTime) {
                const ImVec4 col = _statusIsError
                    ? ImVec4(0.98f, 0.44f, 0.40f, 1.0f)
                    : ImVec4(0.42f, 0.92f, 0.62f, 1.0f);
                UI::TextColored(col, ">> %s", _statusMessage.c_str());
            }
        }

        if (UI::BeginTabBar("RenownTabs")) {
            if (UI::BeginTabItem(loc.Tr("tab.holds", "Nine Holds & Solstheim Standing"))) {
                RenderHoldsStandingTab(a_snap);
                UI::EndTabItem();
            }
            const std::string tTitles = std::format("{} ({}/{})", loc.Tr("tab.titles", "Epithets, Titles & Factions"), a_snap.unlockedTitleCount, kTitleCount);
            if (UI::BeginTabItem(tTitles.c_str())) {
                RenderTitlesAndFactionsTab(a_snap);
                UI::EndTabItem();
            }
            if (UI::BeginTabItem(loc.Tr("tab.chronicle", "Deeds Chronicle & Penance"))) {
                RenderChronicleAndPenanceTab(a_snap);
                UI::EndTabItem();
            }
            if (UI::BeginTabItem(loc.Tr("tab.settings", "Settings & Presets"))) {
                RenderSettingsTab(a_snap);
                UI::EndTabItem();
            }
            UI::EndTabBar();
        }
    }

    void RenownUI::RenderOverviewBanner(const UISnapshot& a_snap)
    {
        const char* activeTitle = GetArchetypeName(a_snap.archetype);
        if (a_snap.selectedTitleIdx >= 0 && a_snap.selectedTitleIdx < static_cast<int>(kTitleCount) &&
            ((a_snap.unlockedTitleMask & (1u << static_cast<std::uint32_t>(a_snap.selectedTitleIdx))) != 0u)) {
            activeTitle = kTitleCatalog[static_cast<std::size_t>(a_snap.selectedTitleIdx)].name;
        }

        UI::BeginChild("RenownBanner", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY);
        if (UI::BeginTable("RenownKpi", 4, ImGuiTableFlags_SizingStretchSame)) {
            UI::TableNextRow();

            UI::TableSetColumnIndex(0);
            UI::TextColored(ImVec4(0.72f, 0.66f, 0.56f, 1.0f), "KNOWN ACROSS SKYRIM AS");
            UI::TextColored(ArchetypeColor(a_snap.archetype), "%s", activeTitle);
            UI::TextDisabled("Archetype: %s", GetArchetypeName(a_snap.archetype));

            UI::TableSetColumnIndex(1);
            UI::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "HEROIC FAME: %.0f", a_snap.fame);
            UI::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.86f, 0.68f, 0.24f, 1.0f));
            UI::ProgressBar(std::clamp(a_snap.fame / 500.0f, 0.0f, 1.0f), ImVec2(-1.0f, 16.0f), "");
            UI::PopStyleColor();
            UI::TextDisabled("Dragons: %d | Cleared: %d | Quests: %d",
                a_snap.dragonsSlain, a_snap.dungeonsCleared, a_snap.questsCredited);

            UI::TableSetColumnIndex(2);
            UI::TextColored(ImVec4(0.96f, 0.38f, 0.40f, 1.0f), "DARK INFAMY: %.0f", a_snap.infamy);
            UI::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.78f, 0.20f, 0.24f, 1.0f));
            UI::ProgressBar(std::clamp(a_snap.infamy / 500.0f, 0.0f, 1.0f), ImVec2(-1.0f, 16.0f), "");
            UI::PopStyleColor();
            UI::TextDisabled("Daedric Pacts: %d | Charity Deeds: %d", a_snap.daedricPacts, a_snap.donationsMade);

            UI::TableSetColumnIndex(3);
            UI::TextColored(ImVec4(0.56f, 0.84f, 0.98f, 1.0f), "ACTIVE HOLD AURA");
            if (a_snap.aura.hoodedDisguise) {
                UI::TextColored(ImVec4(0.78f, 0.68f, 0.98f, 1.0f), "Concealed Under Hood");
                UI::TextDisabled("Hold notoriety penalties suppressed");
            } else if (!a_snap.aura.active) {
                UI::TextDisabled("Pure Roleplay Mode (No Stat Buffs)");
                UI::TextDisabled("Enable Passive Auras in Settings");
            } else {
                UI::TextWrapped("%s", a_snap.aura.summary.c_str());
            }

            UI::EndTable();
        }
        UI::EndChild();
    }

    void RenownUI::RenderHoldsStandingTab(const UISnapshot& a_snap)
    {
        UI::TextColored(ImVec4(0.90f, 0.86f, 0.76f, 1.0f), "%s", GetArchetypeDesc(a_snap.archetype));
        UI::Spacing();

        constexpr ImGuiTableFlags kFlags =
            ImGuiTableFlags_Borders |
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_SizingStretchProp;

        if (UI::BeginTable("HoldsStandingTbl", 7, kFlags, ImVec2(0.0f, 0.0f))) {
            UI::TableSetupColumn("Hold & Capital", ImGuiTableColumnFlags_WidthStretch, 1.5f);
            UI::TableSetupColumn("Standing (-100..+100)", ImGuiTableColumnFlags_WidthStretch, 1.5f);
            UI::TableSetupColumn("Local Rank", ImGuiTableColumnFlags_WidthStretch, 1.3f);
            UI::TableSetupColumn("Dragons", ImGuiTableColumnFlags_WidthFixed, 68.0f);
            UI::TableSetupColumn("Clears", ImGuiTableColumnFlags_WidthFixed, 62.0f);
            UI::TableSetupColumn("Live Bounty", ImGuiTableColumnFlags_WidthFixed, 92.0f);
            UI::TableSetupColumn("Local Sentiment / Politics", ImGuiTableColumnFlags_WidthStretch, 1.6f);
            UI::TableHeadersRow();

            for (std::size_t h = 0; h < kHoldCount; ++h) {
                const auto& row = a_snap.holds[h];
                UI::TableNextRow();

                UI::TableSetColumnIndex(0);
                UI::TextColored(row.playerHere ? ImVec4(0.98f, 0.82f, 0.38f, 1.0f) : ImVec4(0.92f, 0.90f, 0.85f, 1.0f),
                    "%s%s (%s)", row.playerHere ? "* " : "", GetHoldName(row.hold), GetHoldCapital(row.hold));

                UI::TableSetColumnIndex(1);
                const float norm = std::clamp((row.standing + 100.0f) / 200.0f, 0.0f, 1.0f);
                const ImVec4 barCol = row.standing >= 15.0f
                    ? ImVec4(0.24f, 0.74f, 0.44f, 0.90f)
                    : (row.standing <= -10.0f ? ImVec4(0.78f, 0.22f, 0.24f, 0.90f) : ImVec4(0.55f, 0.54f, 0.48f, 0.85f));
                UI::PushStyleColor(ImGuiCol_PlotHistogram, barCol);
                const std::string barTxt = std::format("{:+.0f}", row.standing);
                UI::ProgressBar(norm, ImVec2(-1.0f, 18.0f), barTxt.c_str());
                UI::PopStyleColor();

                UI::TableSetColumnIndex(2);
                UI::TextColored(HoldRankColor(row.rank), "%s", GetHoldRankName(row.rank));

                UI::TableSetColumnIndex(3);
                UI::Text("%d", row.dragonsSlain);

                UI::TableSetColumnIndex(4);
                UI::Text("%d", row.dungeonsCleared);

                UI::TableSetColumnIndex(5);
                UI::TextColored(row.liveBounty > 0 ? ImVec4(0.96f, 0.38f, 0.38f, 1.0f) : ImVec4(0.58f, 0.64f, 0.60f, 1.0f),
                    "%s", FormatGold(row.liveBounty).c_str());

                UI::TableSetColumnIndex(6);
                UI::TextDisabled("%s", row.politicsNote);
            }
            UI::EndTable();
        }
    }

    void RenownUI::RenderTitlesAndFactionsTab(const UISnapshot& a_snap)
    {
        const float leftW = UI::GetContentRegionAvail().x * 0.66f;

        UI::BeginChild("TitlesList", ImVec2(leftW, 0.0f), ImGuiChildFlags_Border);
        UI::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "UNLOCKABLE HERALDRY TITLES & EPITHETS");
        UI::SameLine();
        if (UI::SmallButton("Use Auto Archetype")) {
            RenownManager::GetSingleton().QueueSelectTitle(-1);
        }
        UI::Separator();

        if (UI::BeginTable("TitlesTbl", 3, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
            UI::TableSetupColumn("Title / Epithet", ImGuiTableColumnFlags_WidthStretch, 1.3f);
            UI::TableSetupColumn("Unlock Condition & Lore", ImGuiTableColumnFlags_WidthStretch, 2.4f);
            UI::TableSetupColumn("Equip", ImGuiTableColumnFlags_WidthFixed, 96.0f);
            UI::TableHeadersRow();

            for (std::size_t i = 0; i < kTitleCount; ++i) {
                const auto& def = kTitleCatalog[i];
                const bool unlocked = ((a_snap.unlockedTitleMask & (1u << static_cast<std::uint32_t>(i))) != 0u);
                const bool equipped = (a_snap.selectedTitleIdx == static_cast<int>(i));

                UI::TableNextRow();
                UI::TableSetColumnIndex(0);
                if (unlocked) {
                    const ImVec4 col = def.isDark ? ImVec4(0.96f, 0.44f, 0.48f, 1.0f) : ImVec4(0.98f, 0.82f, 0.38f, 1.0f);
                    UI::TextColored(col, "%s", def.name);
                } else {
                    UI::TextDisabled("%s (Locked)", def.name);
                }

                UI::TableSetColumnIndex(1);
                UI::TextWrapped("%s", def.unlockRule);
                if (unlocked) {
                    UI::TextDisabled("\"%s\"", def.flavorQuote);
                }

                UI::TableSetColumnIndex(2);
                if (equipped) {
                    UI::TextColored(ImVec4(0.40f, 0.92f, 0.60f, 1.0f), "ACTIVE");
                } else if (unlocked) {
                    const std::string btn = std::format("Wear##ttl_{}", i);
                    if (UI::Button(btn.c_str(), ImVec2(-1.0f, 26.0f))) {
                        RenownManager::GetSingleton().QueueSelectTitle(static_cast<std::int8_t>(i));
                    }
                } else {
                    UI::TextDisabled("Locked");
                }
            }
            UI::EndTable();
        }
        UI::EndChild();

        UI::SameLine();

        UI::BeginChild("FactionsPanel", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Border);
        UI::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "KNOWN ALLEGIANCES & DEEDS");
        UI::Separator();

        auto factionBadge = [](const char* a_label, bool a_member, bool a_dark) {
            if (a_member) {
                UI::TextColored(a_dark ? ImVec4(0.96f, 0.42f, 0.46f, 1.0f) : ImVec4(0.40f, 0.92f, 0.60f, 1.0f), "[MEMBER] %s", a_label);
            } else {
                UI::TextDisabled("[  --  ] %s", a_label);
            }
        };

        factionBadge("The Companions (Whiterun)", a_snap.inCompanions, false);
        factionBadge("College of Winterhold", a_snap.inCollege, false);
        factionBadge("Imperial Legion", a_snap.inImperial, false);
        factionBadge("Stormcloak Rebellion", a_snap.inStormcloaks, false);
        factionBadge("The Dawnguard", a_snap.inDawnguard, false);
        UI::Spacing();
        factionBadge("Thieves Guild (Riften)", a_snap.inThievesGuild, true);
        factionBadge("Dark Brotherhood", a_snap.inDarkBrotherhood, true);
        factionBadge("Volkihar Vampire Court", a_snap.inVolkihar, true);
        factionBadge("Circle Werewolf Blood", a_snap.isWerewolf, true);

        UI::Spacing();
        UI::Separator();
        UI::TextColored(ImVec4(0.56f, 0.84f, 0.98f, 1.0f), "COMBAT & EXPLORATION RECORD");
        UI::Text("Dragons Slain: %d", a_snap.dragonsSlain);
        UI::Text("Undead Purged: %d", a_snap.undeadSlain);
        UI::Text("Bandits Defeated: %d", a_snap.banditsSlain);
        UI::Text("Forsworn Defeated: %d", a_snap.forswornSlain);
        UI::Text("Dungeons / Mines Cleared: %d", a_snap.dungeonsCleared);
        UI::Text("Major Quests Credited: %d", a_snap.questsCredited);
        UI::Text("Daedric Pacts Completed: %d", a_snap.daedricPacts);

        UI::Spacing();
        UI::Separator();
        UI::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "MID-SAVE RETROACTIVE SYNC");
        UI::TextWrapped("Already mid-playthrough? Scan completed vanilla/DLC quests and faction memberships anytime:");
        if (UI::Button("Sync Completed Quests & Factions", ImVec2(-1.0f, 30.0f))) {
            RenownManager::GetSingleton().QueueRunRetroactiveSync();
        }
        UI::EndChild();
    }

    void RenownUI::RenderChronicleAndPenanceTab(const UISnapshot& a_snap)
    {
        const float leftW = UI::GetContentRegionAvail().x * 0.42f;

        // Left: Temple Charity, Bards' Ballads & Rumor Preview
        UI::BeginChild("PenanceActions", ImVec2(leftW, 0.0f), ImGuiChildFlags_Border);
        UI::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "TEMPLE CHARITY & REDEMPTION");
        UI::TextWrapped("Make a generous offering to the Temples of the Nine Divines. Cleanses -25 Dark Infamy and restores +8 Standing across Holds where you are distrusted.");
        const bool canCharity = (a_snap.playerGold >= a_snap.charityCost) && (a_snap.infamy >= 1.0f);
        const std::string charityLbl = std::format("Donate Temple Alms ({})", FormatGold(a_snap.charityCost));
        UI::BeginDisabled(!canCharity);
        if (UI::Button(charityLbl.c_str(), ImVec2(-1.0f, 32.0f))) {
            RenownManager::GetSingleton().QueueDonateTempleCharity();
        }
        UI::EndDisabled();
        if (a_snap.infamy < 1.0f) {
            UI::TextDisabled("Your conscience is clear (0 Infamy to cleanse).");
        }

        UI::Spacing();
        UI::Separator();
        UI::TextColored(ImVec4(0.56f, 0.84f, 0.98f, 1.0f), "COMMISSION BARD BALLADS & TOWN CRIERS");
        UI::TextWrapped("Sponsor traveling bards and town criers in a chosen Hold to spread tales of your deeds (+10 Hold Standing & +8 Fame).");

        UI::SetNextItemWidth(-1.0f);
        if (UI::BeginCombo("##BalladHold", GetHoldName(static_cast<HoldId>(_selectedBalladHold)))) {
            for (int h = 0; h < static_cast<int>(kHoldCount); ++h) {
                if (UI::Selectable(GetHoldName(static_cast<HoldId>(h)), _selectedBalladHold == h)) {
                    _selectedBalladHold = h;
                }
            }
            UI::EndCombo();
        }

        const bool canBallad = a_snap.playerGold >= a_snap.balladCost;
        const std::string balladLbl = std::format("Sponsor Ballads in {} ({})",
            GetHoldName(static_cast<HoldId>(_selectedBalladHold)), FormatGold(a_snap.balladCost));
        UI::BeginDisabled(!canBallad);
        if (UI::Button(balladLbl.c_str(), ImVec2(-1.0f, 32.0f))) {
            RenownManager::GetSingleton().QueueCommissionBardBallad(static_cast<HoldId>(_selectedBalladHold));
        }
        UI::EndDisabled();

        UI::Spacing();
        UI::Separator();
        UI::TextColored(ImVec4(0.82f, 0.70f, 0.98f, 1.0f), "AMBIENT TAVERN & GUARD RUMORS");
        UI::TextWrapped("Hear what citizens in your current Hold are whispering about your legend right now:");
        if (UI::Button("Listen to Current Hold Rumor", ImVec2(-1.0f, 30.0f))) {
            RenownManager::GetSingleton().QueueTriggerSampleRumor();
        }
        UI::EndChild();

        UI::SameLine();

        // Right: Deed & Rumor Chronicle
        UI::BeginChild("ChronicleLog", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Border);
        UI::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "CHRONICLE OF DEEDS & REPUTATION");
        UI::Separator();

        if (a_snap.chronicle.empty()) {
            UI::TextDisabled("No recorded deeds yet. Slay a dragon, clear a dungeon, or run Retroactive Sync!");
        } else {
            for (auto it = a_snap.chronicle.rbegin(); it != a_snap.chronicle.rend(); ++it) {
                UI::TextColored(ImVec4(0.60f, 0.62f, 0.68f, 1.0f), "[Day %.1f]", it->gameDay);
                UI::SameLine();
                UI::TextColored(ChronicleKindColor(it->kind), "%s", it->text.c_str());
            }
        }
        UI::EndChild();
    }

    void RenownUI::RenderSettingsTab(const UISnapshot&)
    {
        auto& cfg = Config::GetSingleton();
        bool changed = false;

        UI::BeginChild("RenownSettings", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Border);

        UI::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "ONE-CLICK ROLEPLAY PRESETS");
        if (UI::Button("Balanced Legend (Recommended)", ImVec2(250.0f, 32.0f))) {
            cfg.ApplyPreset(RenownPreset::BalancedLegend);
            cfg.Save();
            RenownManager::GetSingleton().ReloadConfigAndRefresh();
            PushStatus("Applied Balanced Legend preset.", false);
        }
        UI::SameLine();
        if (UI::Button("Gritty Realism", ImVec2(170.0f, 32.0f))) {
            cfg.ApplyPreset(RenownPreset::GrittyRealism);
            cfg.Save();
            RenownManager::GetSingleton().ReloadConfigAndRefresh();
            PushStatus("Applied Gritty Realism preset.", false);
        }
        UI::SameLine();
        if (UI::Button("Pure Roleplay (No Stat Buffs)", ImVec2(240.0f, 32.0f))) {
            cfg.ApplyPreset(RenownPreset::PureRoleplayOnly);
            cfg.Save();
            RenownManager::GetSingleton().ReloadConfigAndRefresh();
            PushStatus("Applied Pure Roleplay preset (all passive stat deltas cleared cleanly).", false);
        }

        UI::Spacing();
        UI::Separator();
        UI::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "GENERAL & HOTKEY");

        changed |= UI::Checkbox("Enable Tamriel Renown", &cfg.enabled);
        changed |= UI::Checkbox("Pause Game While Codex Is Open", &cfg.pauseGameWhenOpen);
        changed |= UI::Checkbox("Show Milestone & Rumor Notifications", &cfg.enableNotifications);

        const bool capturing = _capturingKeybind.load(std::memory_order_acquire);
        const std::string keyLbl = capturing
            ? "Press any key now... (ESC to cancel)"
            : std::format("Codex Hotkey: [{}]  (Click to Rebind)", Config::VirtualKeyToLabel(cfg.toggleKeyVK));
        if (UI::Button(keyLbl.c_str())) {
            if (capturing) CancelKeybindCapture();
            else StartKeybindCapture();
        }
        UI::SetNextItemWidth(220.0f);
        changed |= UI::SliderFloat("Font Size Scale (up to 2x)", &cfg.fontScale, 0.80f, 2.20f, "%.2fx");
        UI::SameLine();
        if (SmfUi::DrawQuickFontButtons(cfg.fontScale, "tr_set")) {
            changed = true;
        }
        UI::TextDisabled("Crisp 2x text scaling");
        UI::SetNextItemWidth(220.0f);
        changed |= UI::SliderFloat("Window / Layout Scale", &cfg.uiScale, 0.80f, 1.80f, "%.2fx");
        UI::TextColored(SmfUi::IsConnected() ? ImVec4(0.42f, 0.92f, 0.60f, 1.0f) : ImVec4(0.62f, 0.64f, 0.68f, 1.0f),
            "SKSE Menu Framework: %s",
            SmfUi::IsConnected() ? "CONNECTED (Native Panel + Popup — DLSS/FrameGen/HDR Safe)" : "Not Installed (Built-in DX11 Overlay)");

        UI::Spacing();
        UI::Separator();
        UI::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "GAMEPLAY SYSTEMS & TUNING");

        changed |= UI::Checkbox("Enable Hold & Archetype Passive Auras (+Speech / +Sneak / Shout)", &cfg.enablePassiveAuras);
        changed |= UI::Checkbox("Enable Infamy Speech Penalty in Honest Holds", &cfg.enableInfamyPenalties);
        changed |= UI::Checkbox("Enable Ambient City & Tavern Rumors", &cfg.enableAmbientRumors);
        changed |= UI::Checkbox("Enable Hooded Anonymity (Mask/Hood Hides Notoriety)", &cfg.enableHoodedAnonymity);
        changed |= UI::Checkbox("Enable Civil War Hold Politics Modifiers", &cfg.enableCivilWarPolitics);
        changed |= UI::Checkbox("Auto-Sync Past Quests on First Mid-Save Load", &cfg.enableRetroactiveSync);

        UI::SetNextItemWidth(340.0f);
        changed |= UI::SliderFloat("Fame Gain Multiplier", &cfg.fameGainMultiplier, 0.25f, 3.00f, "%.2fx");
        UI::SetNextItemWidth(340.0f);
        changed |= UI::SliderFloat("Infamy Gain Multiplier", &cfg.infamyGainMultiplier, 0.25f, 3.00f, "%.2fx");
        UI::SetNextItemWidth(340.0f);
        changed |= UI::SliderFloat("Hold Standing Gain Multiplier", &cfg.holdStandingMultiplier, 0.25f, 3.00f, "%.2fx");
        UI::SetNextItemWidth(340.0f);
        changed |= UI::SliderFloat("Charity & Bard Ballad Cost Multiplier", &cfg.penanceCostMultiplier, 0.25f, 3.00f, "%.2fx");
        UI::SetNextItemWidth(340.0f);
        changed |= UI::SliderFloat("Ambient Rumor Cooldown", &cfg.rumorCooldownMinutes, 1.0f, 20.0f, "%.0f min");

        if (changed) {
            cfg.Save();
            RenownManager::GetSingleton().ReloadConfigAndRefresh();
        }

        UI::EndChild();
    }
}
