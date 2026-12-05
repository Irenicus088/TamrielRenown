// SPDX-License-Identifier: GPL-3.0-or-later
// Reusable Zero-Dependency SKSE Menu Framework (v2 & v3) Bridge + Dual-Backend ImGui Proxy.
// Dynamically resolves SKSEMenuFramework.dll cimgui exports via GetProcAddress so the plugin
// runs cleanly BOTH WITH SKSE Menu Framework (100% PureDark DLSS / FrameGen / ENB / ReShade /
// HDR / TRP / VR native safe — zero D3D11 SwapChain hook!) AND WITHOUT it (standalone DX11 fallback).

#pragma once

#include <imgui.h>
#include <Windows.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>

namespace SmfUi
{
    // Exact binary layout of SKSEMenuFramework::Model::WindowInterface (verified against SMF v2 & v3)
    struct WindowInterface
    {
        std::atomic<bool> IsOpen{ false };
        std::atomic<bool> BlockUserInput{ true };
    };

    namespace Detail
    {
        using RenderFn                    = void(__stdcall*)();
        using AddSectionItemFn            = void(__cdecl*)(const char*, RenderFn);
        using AddWindowFn                 = WindowInterface*(__cdecl*)(RenderFn);
        using RegisterHudElementFn        = std::int64_t(__cdecl*)(RenderFn);
        using MainMenuControlFn           = bool(__cdecl*)();
        using GetMenuFrameworkVerFn       = float(__cdecl*)();

        using igBeginFn                        = bool(__cdecl*)(const char*, bool*, ImGuiWindowFlags);
        using igEndFn                          = void(__cdecl*)();
        using igBeginChildStrFn                = bool(__cdecl*)(const char*, const ImVec2, ImGuiChildFlags, ImGuiWindowFlags);
        using igEndChildFn                     = void(__cdecl*)();
        using igBeginDisabledFn                = void(__cdecl*)(bool);
        using igEndDisabledFn                  = void(__cdecl*)();
        using igBeginTabBarFn                  = bool(__cdecl*)(const char*, ImGuiTabBarFlags);
        using igEndTabBarFn                    = void(__cdecl*)();
        using igBeginTabItemFn                 = bool(__cdecl*)(const char*, bool*, ImGuiTabItemFlags);
        using igEndTabItemFn                   = void(__cdecl*)();
        using igBeginTableFn                   = bool(__cdecl*)(const char*, int, ImGuiTableFlags, const ImVec2, float);
        using igEndTableFn                     = void(__cdecl*)();
        using igTableSetupColumnFn             = void(__cdecl*)(const char*, ImGuiTableColumnFlags, float, ImGuiID);
        using igTableHeadersRowFn              = void(__cdecl*)();
        using igTableNextRowFn                 = void(__cdecl*)(ImGuiTableRowFlags, float);
        using igTableNextColumnFn              = bool(__cdecl*)();
        using igTableSetColumnIndexFn          = bool(__cdecl*)(int);
        using igTableSetBgColorFn              = void(__cdecl*)(ImGuiTableBgTarget, ImU32, int);
        using igBeginTooltipFn                 = bool(__cdecl*)();
        using igEndTooltipFn                   = void(__cdecl*)();
        using igBeginComboFn                   = bool(__cdecl*)(const char*, const char*, ImGuiComboFlags);
        using igEndComboFn                     = void(__cdecl*)();
        using igButtonFn                       = bool(__cdecl*)(const char*, const ImVec2);
        using igSmallButtonFn                  = bool(__cdecl*)(const char*);
        using igCheckboxFn                     = bool(__cdecl*)(const char*, bool*);
        using igCollapsingHeaderFn             = bool(__cdecl*)(const char*, ImGuiTreeNodeFlags);
        using igComboStrArrFn                  = bool(__cdecl*)(const char*, int*, const char* const[], int, int);
        using igComboStrFn                     = bool(__cdecl*)(const char*, int*, const char*, int);
        using igDragFloatFn                    = bool(__cdecl*)(const char*, float*, float, float, float, const char*, ImGuiSliderFlags);
        using igDragIntFn                      = bool(__cdecl*)(const char*, int*, float, int, int, const char*, ImGuiSliderFlags);
        using igSliderFloatFn                  = bool(__cdecl*)(const char*, float*, float, float, const char*, ImGuiSliderFlags);
        using igSliderIntFn                    = bool(__cdecl*)(const char*, int*, int, int, const char*, ImGuiSliderFlags);
        using igInputTextFn                    = bool(__cdecl*)(const char*, char*, std::size_t, ImGuiInputTextFlags, ImGuiInputTextCallback, void*);
        using igInputTextWithHintFn            = bool(__cdecl*)(const char*, const char*, char*, std::size_t, ImGuiInputTextFlags, ImGuiInputTextCallback, void*);
        using igSelectableBoolFn               = bool(__cdecl*)(const char*, bool, ImGuiSelectableFlags, const ImVec2);
        using igSelectableBoolPtrFn            = bool(__cdecl*)(const char*, bool*, ImGuiSelectableFlags, const ImVec2);
        using igProgressBarFn                  = void(__cdecl*)(float, const ImVec2, const char*);
        using igImageFn                        = void(__cdecl*)(void*, const ImVec2, const ImVec2, const ImVec2, const ImVec4, const ImVec4);
        using igSetNextWindowPosFn             = void(__cdecl*)(const ImVec2, ImGuiCond, const ImVec2);
        using igSetNextWindowSizeFn            = void(__cdecl*)(const ImVec2, ImGuiCond);
        using igSetNextWindowSizeConstraintsFn = void(__cdecl*)(const ImVec2, const ImVec2, ImGuiSizeCallback, void*);
        using igSetNextWindowBgAlphaFn         = void(__cdecl*)(float);
        using igSetWindowFontScaleFn           = void(__cdecl*)(float);
        using igGetTimeFn                      = double(__cdecl*)();
        using igCalcTextSizeFn                 = void(__cdecl*)(ImVec2*, const char*, const char*, bool, float);
        using igGetContentRegionAvailFn        = void(__cdecl*)(ImVec2*);
        using igGetWindowContentRegionMaxFn    = void(__cdecl*)(ImVec2*);
        using igGetCursorPosXFn                = float(__cdecl*)();
        using igGetCursorPosYFn                = float(__cdecl*)();
        using igSetCursorPosXFn                = void(__cdecl*)(float);
        using igSetCursorPosYFn                = void(__cdecl*)(float);
        using igGetWindowWidthFn               = float(__cdecl*)();
        using igAlignTextToFramePaddingFn      = void(__cdecl*)();
        using igIndentFn                       = void(__cdecl*)(float);
        using igUnindentFn                     = void(__cdecl*)(float);
        using igIsItemHoveredFn                = bool(__cdecl*)(ImGuiHoveredFlags);
        using igPushIDStrFn                    = void(__cdecl*)(const char*);
        using igPushIDIntFn                    = void(__cdecl*)(int);
        using igPopIDFn                        = void(__cdecl*)();
        using igPushStyleColorVec4Fn           = void(__cdecl*)(ImGuiCol, const ImVec4);
        using igPopStyleColorFn                = void(__cdecl*)(int);
        using igPushStyleVarFloatFn            = void(__cdecl*)(ImGuiStyleVar, float);
        using igPushStyleVarVec2Fn             = void(__cdecl*)(ImGuiStyleVar, const ImVec2);
        using igPopStyleVarFn                  = void(__cdecl*)(int);
        using igPushTextWrapPosFn              = void(__cdecl*)(float);
        using igPopTextWrapPosFn               = void(__cdecl*)();
        using igSameLineFn                     = void(__cdecl*)(float, float);
        using igSeparatorFn                    = void(__cdecl*)();
        using igSetNextItemWidthFn             = void(__cdecl*)(float);
        using igSpacingFn                      = void(__cdecl*)();
        using igTextUnformattedFn              = void(__cdecl*)(const char*, const char*);
        using igTreeNodeStrFn                  = bool(__cdecl*)(const char*);
        using igTreePopFn                      = void(__cdecl*)();

        struct ApiTable
        {
            AddSectionItemFn                 addSectionItem{ nullptr };
            AddWindowFn                      addWindow{ nullptr };
            RegisterHudElementFn             registerHudElement{ nullptr };
            MainMenuControlFn                closeMainMenu{ nullptr };
            GetMenuFrameworkVerFn            getVersion{ nullptr };

            igBeginFn                        begin{ nullptr };
            igEndFn                          end{ nullptr };
            igBeginChildStrFn                beginChild{ nullptr };
            igEndChildFn                     endChild{ nullptr };
            igBeginDisabledFn                beginDisabled{ nullptr };
            igEndDisabledFn                  endDisabled{ nullptr };
            igBeginTabBarFn                  beginTabBar{ nullptr };
            igEndTabBarFn                    endTabBar{ nullptr };
            igBeginTabItemFn                 beginTabItem{ nullptr };
            igEndTabItemFn                   endTabItem{ nullptr };
            igBeginTableFn                   beginTable{ nullptr };
            igEndTableFn                     endTable{ nullptr };
            igTableSetupColumnFn             tableSetupColumn{ nullptr };
            igTableHeadersRowFn              tableHeadersRow{ nullptr };
            igTableNextRowFn                 tableNextRow{ nullptr };
            igTableNextColumnFn              tableNextColumn{ nullptr };
            igTableSetColumnIndexFn          tableSetColumnIndex{ nullptr };
            igTableSetBgColorFn              tableSetBgColor{ nullptr };
            igBeginTooltipFn                 beginTooltip{ nullptr };
            igEndTooltipFn                   endTooltip{ nullptr };
            igBeginComboFn                   beginCombo{ nullptr };
            igEndComboFn                     endCombo{ nullptr };
            igButtonFn                       button{ nullptr };
            igSmallButtonFn                  smallButton{ nullptr };
            igCheckboxFn                     checkbox{ nullptr };
            igCollapsingHeaderFn             collapsingHeader{ nullptr };
            igComboStrArrFn                  comboArr{ nullptr };
            igComboStrFn                     comboStr{ nullptr };
            igDragFloatFn                    dragFloat{ nullptr };
            igDragIntFn                      dragInt{ nullptr };
            igSliderFloatFn                  sliderFloat{ nullptr };
            igSliderIntFn                    sliderInt{ nullptr };
            igInputTextFn                    inputText{ nullptr };
            igInputTextWithHintFn            inputTextWithHint{ nullptr };
            igSelectableBoolFn               selectableBool{ nullptr };
            igSelectableBoolPtrFn            selectableBoolPtr{ nullptr };
            igProgressBarFn                  progressBar{ nullptr };
            igImageFn                        image{ nullptr };
            igSetNextWindowPosFn             setNextWindowPos{ nullptr };
            igSetNextWindowSizeFn            setNextWindowSize{ nullptr };
            igSetNextWindowSizeConstraintsFn setNextWindowSizeConstraints{ nullptr };
            igSetNextWindowBgAlphaFn         setNextWindowBgAlpha{ nullptr };
            igSetWindowFontScaleFn           setWindowFontScale{ nullptr };
            igGetTimeFn                      getTime{ nullptr };
            igCalcTextSizeFn                 calcTextSize{ nullptr };
            igGetContentRegionAvailFn        getContentRegionAvail{ nullptr };
            igGetWindowContentRegionMaxFn    getWindowContentRegionMax{ nullptr };
            igGetCursorPosXFn                getCursorPosX{ nullptr };
            igGetCursorPosYFn                getCursorPosY{ nullptr };
            igSetCursorPosXFn                setCursorPosX{ nullptr };
            igSetCursorPosYFn                setCursorPosY{ nullptr };
            igGetWindowWidthFn               getWindowWidth{ nullptr };
            igAlignTextToFramePaddingFn      alignTextToFramePadding{ nullptr };
            igIndentFn                       indent{ nullptr };
            igUnindentFn                     unindent{ nullptr };
            igIsItemHoveredFn                isItemHovered{ nullptr };
            igPushIDStrFn                    pushIDStr{ nullptr };
            igPushIDIntFn                    pushIDInt{ nullptr };
            igPopIDFn                        popID{ nullptr };
            igPushStyleColorVec4Fn           pushStyleColor{ nullptr };
            igPopStyleColorFn                popStyleColor{ nullptr };
            igPushStyleVarFloatFn            pushStyleVarFloat{ nullptr };
            igPushStyleVarVec2Fn             pushStyleVarVec2{ nullptr };
            igPopStyleVarFn                  popStyleVar{ nullptr };
            igPushTextWrapPosFn              pushTextWrapPos{ nullptr };
            igPopTextWrapPosFn               popTextWrapPos{ nullptr };
            igSameLineFn                     sameLine{ nullptr };
            igSeparatorFn                    separator{ nullptr };
            igSetNextItemWidthFn             setNextItemWidth{ nullptr };
            igSpacingFn                      spacing{ nullptr };
            igTextUnformattedFn              textUnformatted{ nullptr };
            igTreeNodeStrFn                  treeNode{ nullptr };
            igTreePopFn                      treePop{ nullptr };
        };

        struct BridgeState
        {
            ApiTable            api{};
            std::atomic<bool>   registered{ false };
            std::atomic<bool>   connected{ false };
            std::atomic<bool>   popupAvailable{ false };
            std::atomic<bool>   hudRegistered{ false };
            WindowInterface*    popupWin{ nullptr };
            float               version{ 0.0f };
            std::function<void()> sectionCallback;
            std::function<void()> popupCallback;
            std::function<void()> hudCallback;
        };

        inline BridgeState& State() noexcept
        {
            static BridgeState s;
            return s;
        }

        inline bool& InSmfRenderFlag() noexcept
        {
            thread_local bool flag = false;
            return flag;
        }

        struct ScopedRender
        {
            bool prev;
            ScopedRender() noexcept : prev(InSmfRenderFlag()) { InSmfRenderFlag() = true; }
            ~ScopedRender() noexcept { InSmfRenderFlag() = prev; }
            ScopedRender(const ScopedRender&) = delete;
            ScopedRender& operator=(const ScopedRender&) = delete;
        };

        template <class T>
        inline bool LoadProc(HMODULE a_mod, const char* a_name, T& a_out) noexcept
        {
            a_out = reinterpret_cast<T>(GetProcAddress(a_mod, a_name));
            return a_out != nullptr;
        }

        inline void __stdcall SectionThunk()
        {
            auto& s = State();
            if (!s.connected.load(std::memory_order_acquire) || !s.sectionCallback) return;
            ScopedRender guard;
            s.sectionCallback();
        }

        inline void __stdcall PopupThunk()
        {
            auto& s = State();
            if (!s.connected.load(std::memory_order_acquire) || !s.popupWin || !s.popupCallback) return;
            if (!s.popupWin->IsOpen.load(std::memory_order_acquire)) return;
            ScopedRender guard;
            s.popupCallback();
        }

        inline void __stdcall HudThunk()
        {
            auto& s = State();
            if (!s.connected.load(std::memory_order_acquire) || !s.hudCallback) return;
            ScopedRender guard;
            s.hudCallback();
        }
    }

    inline bool IsConnected() noexcept      { return Detail::State().connected.load(std::memory_order_acquire); }
    inline bool IsPopupAvailable() noexcept { return Detail::State().popupAvailable.load(std::memory_order_acquire); }
    inline bool IsHudRegistered() noexcept  { return Detail::State().hudRegistered.load(std::memory_order_acquire); }
    inline bool IsInSmfRender() noexcept    { return Detail::InSmfRenderFlag(); }
    inline float GetVersion() noexcept      { return Detail::State().version; }

    inline bool IsPopupOpen() noexcept
    {
        auto* win = Detail::State().popupWin;
        return win && win->IsOpen.load(std::memory_order_acquire);
    }

    inline void SetPopupOpen(bool a_open) noexcept
    {
        auto* win = Detail::State().popupWin;
        if (!win) return;
        win->BlockUserInput.store(true, std::memory_order_release);
        win->IsOpen.store(a_open, std::memory_order_release);
    }

    inline void CloseMainMenu() noexcept
    {
        if (Detail::State().api.closeMainMenu) {
            Detail::State().api.closeMainMenu();
        }
    }

    inline bool Register(
        const char* a_sectionPath,
        std::function<void()> a_onSectionRender,
        std::function<void()> a_onPopupRender,
        std::function<void()> a_onHudRender = nullptr)
    {
        auto& s = Detail::State();
        if (s.registered.exchange(true, std::memory_order_acq_rel)) {
            return s.connected.load(std::memory_order_acquire);
        }

        HMODULE mod = GetModuleHandleW(L"SKSEMenuFramework.dll");
        if (!mod) mod = GetModuleHandleW(L"SKSEMenuFramework");
        if (!mod) {
            return false;
        }

        auto& a = s.api;
        bool ok = true;
        ok &= Detail::LoadProc(mod, "AddSectionItem",                   a.addSectionItem);
        ok &= Detail::LoadProc(mod, "igBegin",                          a.begin);
        ok &= Detail::LoadProc(mod, "igEnd",                            a.end);
        ok &= Detail::LoadProc(mod, "igBeginChild_Str",                 a.beginChild);
        ok &= Detail::LoadProc(mod, "igEndChild",                       a.endChild);
        ok &= Detail::LoadProc(mod, "igBeginDisabled",                  a.beginDisabled);
        ok &= Detail::LoadProc(mod, "igEndDisabled",                    a.endDisabled);
        ok &= Detail::LoadProc(mod, "igBeginTabBar",                    a.beginTabBar);
        ok &= Detail::LoadProc(mod, "igEndTabBar",                      a.endTabBar);
        ok &= Detail::LoadProc(mod, "igBeginTabItem",                   a.beginTabItem);
        ok &= Detail::LoadProc(mod, "igEndTabItem",                     a.endTabItem);
        ok &= Detail::LoadProc(mod, "igBeginTable",                     a.beginTable);
        ok &= Detail::LoadProc(mod, "igEndTable",                       a.endTable);
        ok &= Detail::LoadProc(mod, "igTableSetupColumn",               a.tableSetupColumn);
        ok &= Detail::LoadProc(mod, "igTableHeadersRow",                a.tableHeadersRow);
        ok &= Detail::LoadProc(mod, "igTableNextRow",                   a.tableNextRow);
        ok &= Detail::LoadProc(mod, "igTableNextColumn",                a.tableNextColumn);
        ok &= Detail::LoadProc(mod, "igTableSetColumnIndex",            a.tableSetColumnIndex);
        ok &= Detail::LoadProc(mod, "igTableSetBgColor",                a.tableSetBgColor);
        ok &= Detail::LoadProc(mod, "igBeginTooltip",                   a.beginTooltip);
        ok &= Detail::LoadProc(mod, "igEndTooltip",                     a.endTooltip);
        ok &= Detail::LoadProc(mod, "igBeginCombo",                     a.beginCombo);
        ok &= Detail::LoadProc(mod, "igEndCombo",                       a.endCombo);
        ok &= Detail::LoadProc(mod, "igButton",                         a.button);
        ok &= Detail::LoadProc(mod, "igSmallButton",                    a.smallButton);
        ok &= Detail::LoadProc(mod, "igCheckbox",                       a.checkbox);
        ok &= Detail::LoadProc(mod, "igCollapsingHeader_TreeNodeFlags", a.collapsingHeader);
        ok &= Detail::LoadProc(mod, "igCombo_Str_arr",                  a.comboArr);
        ok &= Detail::LoadProc(mod, "igCombo_Str",                      a.comboStr);
        ok &= Detail::LoadProc(mod, "igDragFloat",                      a.dragFloat);
        ok &= Detail::LoadProc(mod, "igDragInt",                        a.dragInt);
        ok &= Detail::LoadProc(mod, "igSliderFloat",                    a.sliderFloat);
        ok &= Detail::LoadProc(mod, "igSliderInt",                      a.sliderInt);
        ok &= Detail::LoadProc(mod, "igInputText",                      a.inputText);
        ok &= Detail::LoadProc(mod, "igInputTextWithHint",              a.inputTextWithHint);
        ok &= Detail::LoadProc(mod, "igSelectable_Bool",                a.selectableBool);
        ok &= Detail::LoadProc(mod, "igSelectable_BoolPtr",             a.selectableBoolPtr);
        ok &= Detail::LoadProc(mod, "igProgressBar",                    a.progressBar);
        ok &= Detail::LoadProc(mod, "igImage",                          a.image);
        ok &= Detail::LoadProc(mod, "igSetNextWindowPos",               a.setNextWindowPos);
        ok &= Detail::LoadProc(mod, "igSetNextWindowSize",              a.setNextWindowSize);
        ok &= Detail::LoadProc(mod, "igSetNextWindowSizeConstraints",   a.setNextWindowSizeConstraints);
        ok &= Detail::LoadProc(mod, "igSetNextWindowBgAlpha",           a.setNextWindowBgAlpha);
        ok &= Detail::LoadProc(mod, "igGetTime",                        a.getTime);
        ok &= Detail::LoadProc(mod, "igCalcTextSize",                   a.calcTextSize);
        ok &= Detail::LoadProc(mod, "igGetContentRegionAvail",          a.getContentRegionAvail);
        ok &= Detail::LoadProc(mod, "igGetWindowContentRegionMax",      a.getWindowContentRegionMax);
        ok &= Detail::LoadProc(mod, "igGetCursorPosX",                  a.getCursorPosX);
        ok &= Detail::LoadProc(mod, "igGetCursorPosY",                  a.getCursorPosY);
        ok &= Detail::LoadProc(mod, "igSetCursorPosX",                  a.setCursorPosX);
        ok &= Detail::LoadProc(mod, "igSetCursorPosY",                  a.setCursorPosY);
        ok &= Detail::LoadProc(mod, "igGetWindowWidth",                 a.getWindowWidth);
        ok &= Detail::LoadProc(mod, "igAlignTextToFramePadding",        a.alignTextToFramePadding);
        ok &= Detail::LoadProc(mod, "igIndent",                         a.indent);
        ok &= Detail::LoadProc(mod, "igUnindent",                       a.unindent);
        ok &= Detail::LoadProc(mod, "igIsItemHovered",                  a.isItemHovered);
        ok &= Detail::LoadProc(mod, "igPushID_Str",                     a.pushIDStr);
        ok &= Detail::LoadProc(mod, "igPushID_Int",                     a.pushIDInt);
        ok &= Detail::LoadProc(mod, "igPopID",                          a.popID);
        ok &= Detail::LoadProc(mod, "igPushStyleColor_Vec4",            a.pushStyleColor);
        ok &= Detail::LoadProc(mod, "igPopStyleColor",                  a.popStyleColor);
        ok &= Detail::LoadProc(mod, "igPushStyleVar_Float",             a.pushStyleVarFloat);
        ok &= Detail::LoadProc(mod, "igPushStyleVar_Vec2",              a.pushStyleVarVec2);
        ok &= Detail::LoadProc(mod, "igPopStyleVar",                    a.popStyleVar);
        ok &= Detail::LoadProc(mod, "igPushTextWrapPos",                a.pushTextWrapPos);
        ok &= Detail::LoadProc(mod, "igPopTextWrapPos",                 a.popTextWrapPos);
        ok &= Detail::LoadProc(mod, "igSameLine",                       a.sameLine);
        ok &= Detail::LoadProc(mod, "igSeparator",                      a.separator);
        ok &= Detail::LoadProc(mod, "igSetNextItemWidth",               a.setNextItemWidth);
        ok &= Detail::LoadProc(mod, "igSpacing",                        a.spacing);
        ok &= Detail::LoadProc(mod, "igTextUnformatted",                a.textUnformatted);
        ok &= Detail::LoadProc(mod, "igTreeNode_Str",                   a.treeNode);
        ok &= Detail::LoadProc(mod, "igTreePop",                        a.treePop);

        if (!ok) {
            return false;
        }

        (void)Detail::LoadProc(mod, "AddWindow",               a.addWindow);
        (void)Detail::LoadProc(mod, "RegisterHudElement",      a.registerHudElement);
        (void)Detail::LoadProc(mod, "CloseMainMenu",           a.closeMainMenu);
        (void)Detail::LoadProc(mod, "igSetWindowFontScale",    a.setWindowFontScale);
        if (Detail::LoadProc(mod, "GetMenuFrameworkVersion", a.getVersion)) {
            s.version = a.getVersion();
        }

        s.sectionCallback = std::move(a_onSectionRender);
        s.popupCallback   = std::move(a_onPopupRender);
        s.hudCallback     = std::move(a_onHudRender);
        s.connected.store(true, std::memory_order_release);

        if (a_sectionPath && a_sectionPath[0] && s.sectionCallback) {
            a.addSectionItem(a_sectionPath, Detail::SectionThunk);
        }
        if (a.addWindow && s.popupCallback) {
            s.popupWin = a.addWindow(Detail::PopupThunk);
            if (s.popupWin) {
                s.popupWin->IsOpen.store(false, std::memory_order_release);
                s.popupWin->BlockUserInput.store(true, std::memory_order_release);
                s.popupAvailable.store(true, std::memory_order_release);
            }
        }
        if (a.registerHudElement && s.hudCallback) {
            const auto id = a.registerHudElement(Detail::HudThunk);
            if (id >= 0) {
                s.hudRegistered.store(true, std::memory_order_release);
            }
        }

        return true;
    }

    // ---- Dual-Backend ImGui Proxy Functions ----
    inline bool Begin(const char* a_name, bool* a_pOpen = nullptr, ImGuiWindowFlags a_flags = 0)
    {
        if (IsInSmfRender()) return Detail::State().api.begin(a_name, a_pOpen, a_flags);
        return ImGui::Begin(a_name, a_pOpen, a_flags);
    }
    inline void End()
    {
        if (IsInSmfRender()) { Detail::State().api.end(); return; }
        ImGui::End();
    }
    inline bool BeginChild(const char* a_strId, const ImVec2& a_size = ImVec2(0.0f, 0.0f), ImGuiChildFlags a_childFlags = 0, ImGuiWindowFlags a_windowFlags = 0)
    {
        if (IsInSmfRender()) return Detail::State().api.beginChild(a_strId, a_size, a_childFlags, a_windowFlags);
        return ImGui::BeginChild(a_strId, a_size, a_childFlags, a_windowFlags);
    }
    inline void EndChild()
    {
        if (IsInSmfRender()) { Detail::State().api.endChild(); return; }
        ImGui::EndChild();
    }
    inline void BeginDisabled(bool a_disabled = true)
    {
        if (IsInSmfRender()) { Detail::State().api.beginDisabled(a_disabled); return; }
        ImGui::BeginDisabled(a_disabled);
    }
    inline void EndDisabled()
    {
        if (IsInSmfRender()) { Detail::State().api.endDisabled(); return; }
        ImGui::EndDisabled();
    }
    inline bool BeginTabBar(const char* a_strId, ImGuiTabBarFlags a_flags = 0)
    {
        if (IsInSmfRender()) return Detail::State().api.beginTabBar(a_strId, a_flags);
        return ImGui::BeginTabBar(a_strId, a_flags);
    }
    inline void EndTabBar()
    {
        if (IsInSmfRender()) { Detail::State().api.endTabBar(); return; }
        ImGui::EndTabBar();
    }
    inline bool BeginTabItem(const char* a_label, bool* a_pOpen = nullptr, ImGuiTabItemFlags a_flags = 0)
    {
        if (IsInSmfRender()) return Detail::State().api.beginTabItem(a_label, a_pOpen, a_flags);
        return ImGui::BeginTabItem(a_label, a_pOpen, a_flags);
    }
    inline void EndTabItem()
    {
        if (IsInSmfRender()) { Detail::State().api.endTabItem(); return; }
        ImGui::EndTabItem();
    }
    inline bool BeginTable(const char* a_strId, int a_column, ImGuiTableFlags a_flags = 0, const ImVec2& a_outerSize = ImVec2(0.0f, 0.0f), float a_innerWidth = 0.0f)
    {
        if (IsInSmfRender()) return Detail::State().api.beginTable(a_strId, a_column, a_flags, a_outerSize, a_innerWidth);
        return ImGui::BeginTable(a_strId, a_column, a_flags, a_outerSize, a_innerWidth);
    }
    inline void EndTable()
    {
        if (IsInSmfRender()) { Detail::State().api.endTable(); return; }
        ImGui::EndTable();
    }
    inline void TableSetupColumn(const char* a_label, ImGuiTableColumnFlags a_flags = 0, float a_initWidthOrWeight = 0.0f, ImGuiID a_userId = 0)
    {
        if (IsInSmfRender()) { Detail::State().api.tableSetupColumn(a_label, a_flags, a_initWidthOrWeight, a_userId); return; }
        ImGui::TableSetupColumn(a_label, a_flags, a_initWidthOrWeight, a_userId);
    }
    inline void TableHeadersRow()
    {
        if (IsInSmfRender()) { Detail::State().api.tableHeadersRow(); return; }
        ImGui::TableHeadersRow();
    }
    inline void TableNextRow(ImGuiTableRowFlags a_rowFlags = 0, float a_minRowHeight = 0.0f)
    {
        if (IsInSmfRender()) { Detail::State().api.tableNextRow(a_rowFlags, a_minRowHeight); return; }
        ImGui::TableNextRow(a_rowFlags, a_minRowHeight);
    }
    inline bool TableNextColumn()
    {
        if (IsInSmfRender()) return Detail::State().api.tableNextColumn();
        return ImGui::TableNextColumn();
    }
    inline bool TableSetColumnIndex(int a_col)
    {
        if (IsInSmfRender()) return Detail::State().api.tableSetColumnIndex(a_col);
        return ImGui::TableSetColumnIndex(a_col);
    }
    inline void TableSetBgColor(ImGuiTableBgTarget a_target, ImU32 a_col, int a_colN = -1)
    {
        if (IsInSmfRender()) { Detail::State().api.tableSetBgColor(a_target, a_col, a_colN); return; }
        ImGui::TableSetBgColor(a_target, a_col, a_colN);
    }
    inline bool BeginTooltip()
    {
        if (IsInSmfRender()) return Detail::State().api.beginTooltip();
        return ImGui::BeginTooltip();
    }
    inline void EndTooltip()
    {
        if (IsInSmfRender()) { Detail::State().api.endTooltip(); return; }
        ImGui::EndTooltip();
    }
    inline void SetTooltip(const char* a_fmt, ...)
    {
        char buf[4096];
        va_list args;
        va_start(args, a_fmt);
        std::vsnprintf(buf, sizeof(buf), a_fmt, args);
        va_end(args);
        if (IsInSmfRender()) {
            if (Detail::State().api.beginTooltip()) {
                Detail::State().api.textUnformatted(buf, nullptr);
                Detail::State().api.endTooltip();
            }
        } else {
            ImGui::SetTooltip("%s", buf);
        }
    }
    inline bool BeginCombo(const char* a_label, const char* a_previewValue, ImGuiComboFlags a_flags = 0)
    {
        if (IsInSmfRender()) return Detail::State().api.beginCombo(a_label, a_previewValue, a_flags);
        return ImGui::BeginCombo(a_label, a_previewValue, a_flags);
    }
    inline void EndCombo()
    {
        if (IsInSmfRender()) { Detail::State().api.endCombo(); return; }
        ImGui::EndCombo();
    }
    inline bool Button(const char* a_label, const ImVec2& a_size = ImVec2(0.0f, 0.0f))
    {
        if (IsInSmfRender()) return Detail::State().api.button(a_label, a_size);
        return ImGui::Button(a_label, a_size);
    }
    inline bool SmallButton(const char* a_label)
    {
        if (IsInSmfRender()) return Detail::State().api.smallButton(a_label);
        return ImGui::SmallButton(a_label);
    }
    inline bool Checkbox(const char* a_label, bool* a_v)
    {
        if (IsInSmfRender()) return Detail::State().api.checkbox(a_label, a_v);
        return ImGui::Checkbox(a_label, a_v);
    }
    inline bool CollapsingHeader(const char* a_label, ImGuiTreeNodeFlags a_flags = 0)
    {
        if (IsInSmfRender()) return Detail::State().api.collapsingHeader(a_label, a_flags);
        return ImGui::CollapsingHeader(a_label, a_flags);
    }
    inline bool Combo(const char* a_label, int* a_currentItem, const char* const a_items[], int a_itemsCount, int a_popupMaxHeightInItems = -1)
    {
        if (IsInSmfRender()) return Detail::State().api.comboArr(a_label, a_currentItem, a_items, a_itemsCount, a_popupMaxHeightInItems);
        return ImGui::Combo(a_label, a_currentItem, a_items, a_itemsCount, a_popupMaxHeightInItems);
    }
    inline bool Combo(const char* a_label, int* a_currentItem, const char* a_itemsSeparatedByZeros, int a_popupMaxHeightInItems = -1)
    {
        if (IsInSmfRender()) return Detail::State().api.comboStr(a_label, a_currentItem, a_itemsSeparatedByZeros, a_popupMaxHeightInItems);
        return ImGui::Combo(a_label, a_currentItem, a_itemsSeparatedByZeros, a_popupMaxHeightInItems);
    }
    inline bool DragFloat(const char* a_label, float* a_v, float a_vSpeed = 1.0f, float a_vMin = 0.0f, float a_vMax = 0.0f, const char* a_format = "%.3f", ImGuiSliderFlags a_flags = 0)
    {
        if (IsInSmfRender()) return Detail::State().api.dragFloat(a_label, a_v, a_vSpeed, a_vMin, a_vMax, a_format, a_flags);
        return ImGui::DragFloat(a_label, a_v, a_vSpeed, a_vMin, a_vMax, a_format, a_flags);
    }
    inline bool DragInt(const char* a_label, int* a_v, float a_vSpeed = 1.0f, int a_vMin = 0, int a_vMax = 0, const char* a_format = "%d", ImGuiSliderFlags a_flags = 0)
    {
        if (IsInSmfRender()) return Detail::State().api.dragInt(a_label, a_v, a_vSpeed, a_vMin, a_vMax, a_format, a_flags);
        return ImGui::DragInt(a_label, a_v, a_vSpeed, a_vMin, a_vMax, a_format, a_flags);
    }
    inline bool SliderFloat(const char* a_label, float* a_v, float a_vMin, float a_vMax, const char* a_format = "%.3f", ImGuiSliderFlags a_flags = 0)
    {
        if (IsInSmfRender()) return Detail::State().api.sliderFloat(a_label, a_v, a_vMin, a_vMax, a_format, a_flags);
        return ImGui::SliderFloat(a_label, a_v, a_vMin, a_vMax, a_format, a_flags);
    }
    inline bool SliderInt(const char* a_label, int* a_v, int a_vMin, int a_vMax, const char* a_format = "%d", ImGuiSliderFlags a_flags = 0)
    {
        if (IsInSmfRender()) return Detail::State().api.sliderInt(a_label, a_v, a_vMin, a_vMax, a_format, a_flags);
        return ImGui::SliderInt(a_label, a_v, a_vMin, a_vMax, a_format, a_flags);
    }
    inline bool InputText(const char* a_label, char* a_buf, std::size_t a_bufSize, ImGuiInputTextFlags a_flags = 0, ImGuiInputTextCallback a_callback = nullptr, void* a_userData = nullptr)
    {
        if (IsInSmfRender()) return Detail::State().api.inputText(a_label, a_buf, a_bufSize, a_flags, a_callback, a_userData);
        return ImGui::InputText(a_label, a_buf, a_bufSize, a_flags, a_callback, a_userData);
    }
    inline bool InputTextWithHint(const char* a_label, const char* a_hint, char* a_buf, std::size_t a_bufSize, ImGuiInputTextFlags a_flags = 0, ImGuiInputTextCallback a_callback = nullptr, void* a_userData = nullptr)
    {
        if (IsInSmfRender()) return Detail::State().api.inputTextWithHint(a_label, a_hint, a_buf, a_bufSize, a_flags, a_callback, a_userData);
        return ImGui::InputTextWithHint(a_label, a_hint, a_buf, a_bufSize, a_flags, a_callback, a_userData);
    }
    inline bool Selectable(const char* a_label, bool a_selected = false, ImGuiSelectableFlags a_flags = 0, const ImVec2& a_size = ImVec2(0.0f, 0.0f))
    {
        if (IsInSmfRender()) return Detail::State().api.selectableBool(a_label, a_selected, a_flags, a_size);
        return ImGui::Selectable(a_label, a_selected, a_flags, a_size);
    }
    inline bool Selectable(const char* a_label, bool* a_pSelected, ImGuiSelectableFlags a_flags = 0, const ImVec2& a_size = ImVec2(0.0f, 0.0f))
    {
        if (IsInSmfRender()) return Detail::State().api.selectableBoolPtr(a_label, a_pSelected, a_flags, a_size);
        return ImGui::Selectable(a_label, a_pSelected, a_flags, a_size);
    }
    inline void ProgressBar(float a_fraction, const ImVec2& a_sizeArg = ImVec2(-FLT_MIN, 0.0f), const char* a_overlay = nullptr)
    {
        if (IsInSmfRender()) { Detail::State().api.progressBar(a_fraction, a_sizeArg, a_overlay); return; }
        ImGui::ProgressBar(a_fraction, a_sizeArg, a_overlay);
    }
    inline void Image(ImTextureID a_texId, const ImVec2& a_size, const ImVec2& a_uv0 = ImVec2(0.0f, 0.0f), const ImVec2& a_uv1 = ImVec2(1.0f, 1.0f), const ImVec4& a_tintCol = ImVec4(1.0f, 1.0f, 1.0f, 1.0f), const ImVec4& a_borderCol = ImVec4(0.0f, 0.0f, 0.0f, 0.0f))
    {
        if (IsInSmfRender()) {
            Detail::State().api.image((void*)(std::uintptr_t)(a_texId), a_size, a_uv0, a_uv1, a_tintCol, a_borderCol);
            return;
        }
        ImGui::Image(a_texId, a_size, a_uv0, a_uv1, a_tintCol, a_borderCol);
    }
    inline void SetNextWindowPos(const ImVec2& a_pos, ImGuiCond a_cond = 0, const ImVec2& a_pivot = ImVec2(0.0f, 0.0f))
    {
        if (IsInSmfRender()) { Detail::State().api.setNextWindowPos(a_pos, a_cond, a_pivot); return; }
        ImGui::SetNextWindowPos(a_pos, a_cond, a_pivot);
    }
    inline void SetNextWindowSize(const ImVec2& a_size, ImGuiCond a_cond = 0)
    {
        if (IsInSmfRender()) { Detail::State().api.setNextWindowSize(a_size, a_cond); return; }
        ImGui::SetNextWindowSize(a_size, a_cond);
    }
    inline void SetNextWindowSizeConstraints(const ImVec2& a_min, const ImVec2& a_max)
    {
        if (IsInSmfRender()) { Detail::State().api.setNextWindowSizeConstraints(a_min, a_max, nullptr, nullptr); return; }
        ImGui::SetNextWindowSizeConstraints(a_min, a_max);
    }
    inline void SetNextWindowBgAlpha(float a_alpha)
    {
        if (IsInSmfRender()) { Detail::State().api.setNextWindowBgAlpha(a_alpha); return; }
        ImGui::SetNextWindowBgAlpha(a_alpha);
    }
    inline void SetWindowFontScale(float a_scale)
    {
        if (IsInSmfRender()) {
            if (Detail::State().api.setWindowFontScale) Detail::State().api.setWindowFontScale(a_scale);
            return;
        }
        ImGui::SetWindowFontScale(a_scale);
    }
    inline ImVec2 GetDisplaySize()
    {
        if (IsInSmfRender()) {
            const auto sz = RE::BSGraphics::Renderer::GetScreenSize();
            if (sz.width > 0 && sz.height > 0) {
                return ImVec2(static_cast<float>(sz.width), static_cast<float>(sz.height));
            }
            return ImVec2(1920.0f, 1080.0f);
        }
        return ImGui::GetIO().DisplaySize;
    }
    inline double GetTime()
    {
        if (IsInSmfRender()) return Detail::State().api.getTime();
        return ImGui::GetTime();
    }
    inline ImVec2 CalcTextSize(const char* a_text, const char* a_textEnd = nullptr, bool a_hideAfterDoubleHash = false, float a_wrapWidth = -1.0f)
    {
        if (IsInSmfRender()) {
            ImVec2 out{};
            Detail::State().api.calcTextSize(&out, a_text, a_textEnd, a_hideAfterDoubleHash, a_wrapWidth);
            return out;
        }
        return ImGui::CalcTextSize(a_text, a_textEnd, a_hideAfterDoubleHash, a_wrapWidth);
    }
    inline ImVec2 GetContentRegionAvail()
    {
        if (IsInSmfRender()) {
            ImVec2 out{};
            Detail::State().api.getContentRegionAvail(&out);
            return out;
        }
        return ImGui::GetContentRegionAvail();
    }
    inline ImVec2 GetWindowContentRegionMax()
    {
        if (IsInSmfRender()) {
            ImVec2 out{};
            Detail::State().api.getWindowContentRegionMax(&out);
            return out;
        }
        return ImGui::GetWindowContentRegionMax();
    }
    inline float GetCursorPosX()
    {
        if (IsInSmfRender()) return Detail::State().api.getCursorPosX();
        return ImGui::GetCursorPosX();
    }
    inline float GetCursorPosY()
    {
        if (IsInSmfRender()) return Detail::State().api.getCursorPosY();
        return ImGui::GetCursorPosY();
    }
    inline void SetCursorPosX(float a_x)
    {
        if (IsInSmfRender()) { Detail::State().api.setCursorPosX(a_x); return; }
        ImGui::SetCursorPosX(a_x);
    }
    inline void SetCursorPosY(float a_y)
    {
        if (IsInSmfRender()) { Detail::State().api.setCursorPosY(a_y); return; }
        ImGui::SetCursorPosY(a_y);
    }
    inline float GetWindowWidth()
    {
        if (IsInSmfRender()) return Detail::State().api.getWindowWidth();
        return ImGui::GetWindowWidth();
    }
    inline void AlignTextToFramePadding()
    {
        if (IsInSmfRender()) { Detail::State().api.alignTextToFramePadding(); return; }
        ImGui::AlignTextToFramePadding();
    }
    inline void Indent(float a_w = 0.0f)
    {
        if (IsInSmfRender()) { Detail::State().api.indent(a_w); return; }
        ImGui::Indent(a_w);
    }
    inline void Unindent(float a_w = 0.0f)
    {
        if (IsInSmfRender()) { Detail::State().api.unindent(a_w); return; }
        ImGui::Unindent(a_w);
    }
    inline bool IsItemHovered(ImGuiHoveredFlags a_flags = 0)
    {
        if (IsInSmfRender()) return Detail::State().api.isItemHovered(a_flags);
        return ImGui::IsItemHovered(a_flags);
    }
    inline void PushID(const char* a_strId)
    {
        if (IsInSmfRender()) { Detail::State().api.pushIDStr(a_strId); return; }
        ImGui::PushID(a_strId);
    }
    inline void PushID(int a_intId)
    {
        if (IsInSmfRender()) { Detail::State().api.pushIDInt(a_intId); return; }
        ImGui::PushID(a_intId);
    }
    inline void PopID()
    {
        if (IsInSmfRender()) { Detail::State().api.popID(); return; }
        ImGui::PopID();
    }
    inline void PushFont(ImFont* a_font)
    {
        if (IsInSmfRender()) return;
        if (a_font) ImGui::PushFont(a_font);
    }
    inline void PopFont()
    {
        if (IsInSmfRender()) return;
        ImGui::PopFont();
    }
    inline void PushStyleColor(ImGuiCol a_idx, const ImVec4& a_col)
    {
        if (IsInSmfRender()) { Detail::State().api.pushStyleColor(a_idx, a_col); return; }
        ImGui::PushStyleColor(a_idx, a_col);
    }
    inline void PopStyleColor(int a_count = 1)
    {
        if (IsInSmfRender()) { Detail::State().api.popStyleColor(a_count); return; }
        ImGui::PopStyleColor(a_count);
    }
    inline void PushStyleVar(ImGuiStyleVar a_idx, float a_val)
    {
        if (IsInSmfRender()) { Detail::State().api.pushStyleVarFloat(a_idx, a_val); return; }
        ImGui::PushStyleVar(a_idx, a_val);
    }
    inline void PushStyleVar(ImGuiStyleVar a_idx, const ImVec2& a_val)
    {
        if (IsInSmfRender()) { Detail::State().api.pushStyleVarVec2(a_idx, a_val); return; }
        ImGui::PushStyleVar(a_idx, a_val);
    }
    inline void PopStyleVar(int a_count = 1)
    {
        if (IsInSmfRender()) { Detail::State().api.popStyleVar(a_count); return; }
        ImGui::PopStyleVar(a_count);
    }
    inline void PushTextWrapPos(float a_wrapLocalPosX = 0.0f)
    {
        if (IsInSmfRender()) { Detail::State().api.pushTextWrapPos(a_wrapLocalPosX); return; }
        ImGui::PushTextWrapPos(a_wrapLocalPosX);
    }
    inline void PopTextWrapPos()
    {
        if (IsInSmfRender()) { Detail::State().api.popTextWrapPos(); return; }
        ImGui::PopTextWrapPos();
    }
    inline void SameLine(float a_offsetFromStartX = 0.0f, float a_spacing = -1.0f)
    {
        if (IsInSmfRender()) { Detail::State().api.sameLine(a_offsetFromStartX, a_spacing); return; }
        ImGui::SameLine(a_offsetFromStartX, a_spacing);
    }
    inline void Separator()
    {
        if (IsInSmfRender()) { Detail::State().api.separator(); return; }
        ImGui::Separator();
    }
    inline void SetNextItemWidth(float a_w)
    {
        if (IsInSmfRender()) { Detail::State().api.setNextItemWidth(a_w); return; }
        ImGui::SetNextItemWidth(a_w);
    }
    inline void Spacing()
    {
        if (IsInSmfRender()) { Detail::State().api.spacing(); return; }
        ImGui::Spacing();
    }
    inline void TextUnformatted(const char* a_text, const char* a_textEnd = nullptr)
    {
        if (IsInSmfRender()) { Detail::State().api.textUnformatted(a_text, a_textEnd); return; }
        ImGui::TextUnformatted(a_text, a_textEnd);
    }
    inline void Text(const char* a_fmt, ...)
    {
        char buf[4096];
        va_list args;
        va_start(args, a_fmt);
        std::vsnprintf(buf, sizeof(buf), a_fmt, args);
        va_end(args);
        if (IsInSmfRender()) Detail::State().api.textUnformatted(buf, nullptr);
        else ImGui::TextUnformatted(buf);
    }
    inline void TextColored(const ImVec4& a_col, const char* a_fmt, ...)
    {
        char buf[4096];
        va_list args;
        va_start(args, a_fmt);
        std::vsnprintf(buf, sizeof(buf), a_fmt, args);
        va_end(args);
        if (IsInSmfRender()) {
            Detail::State().api.pushStyleColor(ImGuiCol_Text, a_col);
            Detail::State().api.textUnformatted(buf, nullptr);
            Detail::State().api.popStyleColor(1);
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text, a_col);
            ImGui::TextUnformatted(buf);
            ImGui::PopStyleColor(1);
        }
    }
    inline void TextDisabled(const char* a_fmt, ...)
    {
        char buf[4096];
        va_list args;
        va_start(args, a_fmt);
        std::vsnprintf(buf, sizeof(buf), a_fmt, args);
        va_end(args);
        const ImVec4 muted(0.58f, 0.62f, 0.68f, 1.0f);
        if (IsInSmfRender()) {
            Detail::State().api.pushStyleColor(ImGuiCol_Text, muted);
            Detail::State().api.textUnformatted(buf, nullptr);
            Detail::State().api.popStyleColor(1);
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text, muted);
            ImGui::TextUnformatted(buf);
            ImGui::PopStyleColor(1);
        }
    }
    inline void TextWrapped(const char* a_fmt, ...)
    {
        char buf[4096];
        va_list args;
        va_start(args, a_fmt);
        std::vsnprintf(buf, sizeof(buf), a_fmt, args);
        va_end(args);
        if (IsInSmfRender()) {
            Detail::State().api.pushTextWrapPos(0.0f);
            Detail::State().api.textUnformatted(buf, nullptr);
            Detail::State().api.popTextWrapPos();
        } else {
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(buf);
            ImGui::PopTextWrapPos();
        }
    }
    inline bool TreeNode(const char* a_label)
    {
        if (IsInSmfRender()) return Detail::State().api.treeNode(a_label);
        return ImGui::TreeNode(a_label);
    }
    inline void TreePop()
    {
        if (IsInSmfRender()) { Detail::State().api.treePop(); return; }
        ImGui::TreePop();
    }

    // Shared helper to build crisp high-res Latin + Cyrillic + Turkish/Polish/European font ranges (persistent static)
    inline const ImWchar* GetCrispUnicodeGlyphRanges(ImFontAtlas* a_fonts)
    {
        static ImVector<ImWchar> s_ranges;
        if (s_ranges.empty() && a_fonts) {
            ImFontGlyphRangesBuilder builder;
            builder.AddRanges(a_fonts->GetGlyphRangesDefault());
            builder.AddRanges(a_fonts->GetGlyphRangesCyrillic());
            static constexpr ImWchar kExtra[] = {
                0x00A0, 0x017F,  // Latin-1 Supplement + Latin Extended-A (TR, PL, DE, FR, ES)
                0x2010, 0x2026,  // Punctuation / dashes / bullets / ellipsis
                0x2190, 0x2193,  // Arrows
                0
            };
            builder.AddRanges(kExtra);
            builder.BuildRanges(&s_ranges);
        }
        return s_ranges.empty() ? nullptr : s_ranges.Data;
    }

    // Quick 1x / 1.5x / 2x font scale buttons for any dashboard header or settings bar
    inline bool DrawQuickFontButtons(float& a_fontScale, const char* a_idSuffix)
    {
        bool changed = false;
        TextDisabled("Font:");
        SameLine();
        static constexpr std::array<std::pair<const char*, float>, 3> kPresets = {{
            { "1x",   1.0f },
            { "1.5x", 1.5f },
            { "2x",   2.0f }
        }};
        for (const auto& [txt, val] : kPresets) {
            const bool active = std::abs(a_fontScale - val) < 0.08f;
            if (active) PushStyleColor(ImGuiCol_Button, ImVec4(0.42f, 0.33f, 0.14f, 0.98f));
            char idBuf[32];
            std::snprintf(idBuf, sizeof(idBuf), "%s##qf_%s", txt, a_idSuffix);
            if (SmallButton(idBuf)) {
                a_fontScale = val;
                changed = true;
            }
            if (active) PopStyleColor();
            SameLine();
        }
        return changed;
    }
}
