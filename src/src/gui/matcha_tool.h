#pragma once
// -----------------------------------------------------------------------------
// matcha_tool.h - the shared chrome for the secondary overlay windows (lua,
// players, explorer, servers, properties, esp preview).
//
// The main menu is matcha's (gui/matcha-ui): a dark translucent card, an Inter
// face, hairlines at white(30), boxes at white(15) and the reddish accent. The
// tool windows are rebuilt on top of the same kit so they read as one UI:
//
//      matcha_tool::push_scope();                 // Inter + matcha ImGuiStyle
//      matcha_tool::rect b = matcha_tool::card("players", open);
//      ui::begin_area(b.x, b.y, b.w, b.h);        // matcha panel area
//      ui::begin_panel("players");  ...  ui::end_panel();
//      ui::begin_box("##box");      ...  ui::end_box();
//      matcha_tool::pop_scope();
//
// Every control inside (checkbox, slider, combo, input, button, list, row,
// value, chip, keybind, color) is matcha's ui:: widget, so the tool windows and
// the menu share one widget language.
// -----------------------------------------------------------------------------

#include "imgui.h"
#include "imgui_internal.h"
#include "glass.h"
#include "matcha-ui/src/widgets.h"
#include "resources/fonts/fonts.h"

namespace matcha_tool
{
    // --- ImGui style scope ---------------------------------------------------
    // matcha's mmenu::init() style, applied to the scope and restored on pop.
    // Unlike the menu (which owns its own ImGui context), the tool windows live
    // in the overlay context, so the previous style is saved and put back. The
    // style Alpha is deliberately left alone - the windows fade with it.
    inline ImGuiStyle g_saved_style;
    inline bool       g_style_active = false;

    inline void apply_style(ImGuiStyle& s)
    {
        s.WindowPadding           = ImVec2(0.f, 0.f);
        s.WindowBorderSize        = 0.f;
        s.ItemSpacing             = ImVec2(8.f, 8.f);
        s.ChildRounding           = 6.f;
        s.ChildBorderSize         = 1.f;
        s.PopupRounding           = 4.f;
        s.PopupBorderSize         = 1.f;
        s.FrameRounding           = 4.f;
        s.FrameBorderSize         = 1.f;
        s.ScrollbarSize           = 4.f;
        s.ScrollbarRounding       = 2.f;

        ImVec4* c = s.Colors;
        c[ImGuiCol_Text]             = ImColor(col::text);
        c[ImGuiCol_TextDisabled]     = ImColor(col::dim);
        c[ImGuiCol_ChildBg]          = ImColor(col::panel);
        c[ImGuiCol_PopupBg]          = ImColor(col::popup);
        c[ImGuiCol_Border]           = ImColor(col::outline);
        c[ImGuiCol_FrameBg]          = c[ImGuiCol_FrameBgActive] = ImColor(col::control);
        c[ImGuiCol_FrameBgHovered]   = ImColor(col::hovered);
        c[ImGuiCol_Button]           = c[ImGuiCol_ButtonActive] = ImColor(col::button);
        c[ImGuiCol_ButtonHovered]    = ImColor(col::hovered);
        c[ImGuiCol_Header]           = ImColor(col::white(20));
        c[ImGuiCol_HeaderHovered]    = ImColor(col::white(12));
        c[ImGuiCol_HeaderActive]     = ImColor(col::white(24));
        c[ImGuiCol_TextSelectedBg]   = ImColor(181, 96, 96, 90);
        c[ImGuiCol_ScrollbarBg]      = ImVec4(0.f, 0.f, 0.f, 0.f);
        c[ImGuiCol_ScrollbarGrab]    = c[ImGuiCol_ScrollbarGrabHovered] =
                                       c[ImGuiCol_ScrollbarGrabActive] = ImColor(col::check);
    }

    inline void push_scope()
    {
        g_saved_style = ImGui::GetStyle();
        apply_style(ImGui::GetStyle());
        g_style_active = true;
        ImGui::PushFont(fonts::menu_regular(), fonts::menu_size());
    }

    inline void pop_scope()
    {
        ImGui::PopFont();
        if (g_style_active)
        {
            ImGui::GetStyle() = g_saved_style;
            g_style_active = false;
        }
    }

    // --- window chrome -------------------------------------------------------
    struct rect { float x, y, w, h; };

    // Draws the matcha card (translucent fill + hairline + title bar + close).
    // The title bar copies the main menu's 44 px branded header: accent brand,
    // dot separator, title, badge and the close button on the right.
    // Returns the body area, in window-local coordinates.
    inline rect card(const char* title, bool* open, float title_h = 44.f, float margin = 8.f)
    {
        const ImVec2 wp = ImGui::GetWindowPos();
        const ImVec2 ws = ImGui::GetWindowSize();
        ImDrawList*  dl = ImGui::GetWindowDrawList();
        const float  fa = ImGui::GetStyle().Alpha;

        // manually drawn primitives ignore style.Alpha, so scale their alpha by
        // the window's fade here to keep the card fading like the glass did.
        const auto fade = [fa](ImU32 c) -> ImU32
        {
            const ImU32 a = (c & IM_COL32_A_MASK) >> IM_COL32_A_SHIFT;
            return (c & ~IM_COL32_A_MASK) | ((ImU32)(a * fa) << IM_COL32_A_SHIFT);
        };

        // frosted backdrop (the glass pass carves a blur hole here) then the
        // matcha card fill, exactly like mmenu::render's own card
        glass::add_rect(wp.x, wp.y, ws.x, ws.y, 8.f, fa);
        dl->AddRectFilled(wp, ImVec2(wp.x + ws.x, wp.y + ws.y), fade(IM_COL32(30, 30, 39, 176)), 8.f);
        dl->AddRect(wp, ImVec2(wp.x + ws.x, wp.y + ws.y), fade(col::border), 8.f);

        // title bar: white(15) -> white(9) gradient, closed by matcha's divider
        dl->AddRectFilledMultiColor(ImVec2(wp.x + 1.f, wp.y + 1.f),
                                    ImVec2(wp.x + ws.x - 1.f, wp.y + title_h),
                                    fade(col::white(15)), fade(col::white(15)),
                                    fade(col::white(9)), fade(col::white(9)));
        dl->AddLine(ImVec2(wp.x + 1.f, wp.y + title_h),
                    ImVec2(wp.x + ws.x - 1.f, wp.y + title_h), fade(col::divider));

        // branded title row (matcha main menu): Ardvark + dot + title + badge
        const float cy = wp.y + title_h * 0.5f;
        const float ty = cy - ImGui::GetFontSize() * 0.5f;
        float tx = wp.x + 18.f;
        dl->AddText(ImVec2(tx, ty), fade(col::accent), "Ardvark");
        tx += ImGui::CalcTextSize("Ardvark").x;
        dl->AddCircleFilled(ImVec2(tx + 6.f, cy), 1.5f, fade(col::white(18)));
        tx += 11.f;
        dl->AddText(ImVec2(tx, ty), fade(col::text), title);
        tx += ImGui::CalcTextSize(title).x + 7.f;

        {
            const char* badge = "Pro";
            const float bw = ImGui::CalcTextSize(badge).x + 16.f;
            const ImVec2 bmin(tx, cy - 8.f);
            const ImVec2 bmax(bmin.x + bw, bmin.y + 16.f);
            dl->AddRectFilled(bmin, bmax, fade(col::tint), 4.f);
            dl->AddRect(bmin, bmax, fade(IM_COL32(181, 96, 96, 32)), 4.f);
            dl->AddText(ImVec2(bmin.x + 8.f, cy - ImGui::GetFontSize() * 0.5f), fade(col::accent), badge);
        }

        // close button: a geometric X that brightens on hover
        float close_x = 0.f;
        if (open)
        {
            close_x = wp.x + ws.x - 22.f;
            ImGui::SetCursorScreenPos(ImVec2(close_x - 10.f, wp.y));
            ImGui::InvisibleButton("##mt_close", ImVec2(32.f, title_h));
            const bool xh = ImGui::IsItemHovered();
            if (ImGui::IsItemClicked())
                *open = false;
            const ImU32 xc = fade(xh ? col::bright : col::dim);
            dl->AddLine(ImVec2(close_x - 4.f, cy - 4.f), ImVec2(close_x + 4.f, cy + 4.f), xc, 1.5f);
            dl->AddLine(ImVec2(close_x - 4.f, cy + 4.f), ImVec2(close_x + 4.f, cy - 4.f), xc, 1.5f);
        }

        return { margin, title_h + margin, ws.x - margin * 2.f, ws.y - title_h - margin * 2.f };
    }

    // Panels are outlined, not filled (matcha draws them over the page bg), so
    // the opaque style ChildBg is cleared for the body and only boxes fill.
    inline void body_bg_begin() { ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.f, 0.f, 0.f, 0.f)); }
    inline void body_bg_end()   { ImGui::PopStyleColor(); }

    // --- panels / boxes ------------------------------------------------------
    // matcha panel: 14 px side padding, a title + hairline header, body starts
    // 40 px down. `scroll` keeps the scrollbar (lists, the tree, the editor);
    // otherwise the panel is a fixed, non-scrolling host like begin_panel.
    inline void panel_begin(const char* id, const char* title, const ImVec2& size, bool scroll = false)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.f, 0.f));
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoSavedSettings;
        if (!scroll)
            flags |= ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        ImGui::BeginChild(id, size, ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding, flags);
        ImGui::PopStyleVar();

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        ImDrawList*  dl = w->DrawList;
        dl->AddText(ImVec2(w->WorkRect.Min.x, w->Pos.y + 11.f), col::text, title);
        dl->AddLine(ImVec2(w->WorkRect.Min.x, w->Pos.y + 30.f),
                    ImVec2(w->WorkRect.Max.x, w->Pos.y + 30.f), col::divider);
        ImGui::SetCursorPosY(40.f);
    }

    inline void panel_end()
    {
        ImGui::EndChild();
    }

    inline void box_begin(const char* id, float height = 0.f, float padding = 14.f)
    {
        ui::begin_box(id, height, padding);
    }

    inline void box_end()
    {
        ui::end_box();
    }

    // matcha info row: label on the left, value right-aligned (ui::row sets the
    // row, ui::value draws the trailing value).
    inline void row(const char* label, const char* value, ImU32 value_col = col::bright)
    {
        ui::row(label);
        ui::value(value, value_col);
    }

    inline void row(const char* label, ImU32 label_col, const char* value, ImU32 value_col)
    {
        ui::row(label, label_col);
        ui::value(value, value_col);
    }
}
