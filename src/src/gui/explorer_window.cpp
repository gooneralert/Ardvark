#include "pch.h"
#include "glass.h"
#include "explorer_window.h"
#include "properties_window.h"
#include "icons.h"
#include "widgets/text.h"
#include "widgets/input.h"
#include "matcha_tool.h"
#include "imgui.h"
#include "imgui_internal.h"

#include "core/globals/Globals.h"
#include "core/roblox/classes/Classes.h"
#include "features/explorer/ValueBase.h"

#include <atomic>
#include <cfloat>
#include <cstdio>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#undef GetClassName

namespace
{
#include "features/explorer/ExplorerTree.h"
#include "features/explorer/ExplorerSearch.h"

    static const ImVec4 border_outer = ImColor(col::border);   // matcha card hairline
    static const ImVec4 border_inner = ImColor(col::outline);  // matcha panel hairline

    struct ctx_target
    {
        std::uint64_t address = 0;
        std::string name;
        std::string cls;
        std::string path;
        int children = 0;
        bool valid = false;
    };

    void fill_prop(gui::properties_target& out, std::uint64_t addr, const std::string& name, const std::string& cls, const std::string& path, int children)
    {
        out.name = name;
        out.cls = cls;
        out.path = path;
        out.address = addr;
        out.children = children;
        if (addr && children <= 0)
        {
            Cheat::Instance inst(addr);
            out.children = (int)inst.GetChildren().size();
        }
    }

    void fill_prop(gui::properties_target& out, const ctx_target& t)
    {
        fill_prop(out, t.address, t.name, t.cls, t.path, t.children);
    }

    void open_ctx(ctx_target& ctx, std::uint64_t addr, const std::string& name, const std::string& cls, const std::string& path, ImVec2& ctx_pos)
    {
        ctx.address = addr;
        ctx.name = name;
        ctx.cls = cls;
        ctx.path = path;
        ctx.children = 0;
        if (addr)
        {
            Cheat::Instance inst(addr);
            ctx.children = (int)inst.GetChildren().size();
        }
        ctx.valid = true;
        ctx_pos = ImGui::GetMousePos();
        ImGui::OpenPopup("##ex_ctx_menu");
    }

    void select_node(std::uint64_t& selected_addr, gui::properties_target& prop, bool& properties_open,
        std::uint64_t addr, const std::string& name, const std::string& cls, const std::string& path, int children)
    {
        selected_addr = addr;
        fill_prop(prop, addr, name, cls, path, children);
        properties_open = true;
    }

    void render_node(Node& node, int depth, std::uint64_t& selected_addr, ctx_target& ctx, ImVec2& ctx_pos,
        gui::properties_target& prop, bool& properties_open)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        constexpr float row_h = 22.f;
        constexpr float indent = 15.f;
        constexpr float icon_size = 14.f;

        bool has_children = node.loaded ? !node.children.empty() : node.has_kids;
        bool selected = (selected_addr == node.address);

        ImVec2 row_pos = ImGui::GetCursorScreenPos();
        float avail_w = ImGui::GetContentRegionAvail().x;
        ImVec2 row_max(row_pos.x + avail_w, row_pos.y + row_h);
        float arrow_x = row_pos.x + depth * indent + 2.f;
        float arrow_max_x = arrow_x + indent + 4.f;

        ImGui::PushID((void*)(uintptr_t)node.address);
        ImGui::Selectable("##row", selected, ImGuiSelectableFlags_AllowDoubleClick, ImVec2(avail_w, row_h));
        bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
        bool right_clicked = ImGui::IsItemClicked(ImGuiMouseButton_Right);
        bool hovered = ImGui::IsItemHovered();
        bool dbl = ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && hovered;
        ImGui::PopID();

        if (clicked)
        {
            float mx = ImGui::GetIO().MousePos.x;
            bool on_arrow = has_children && mx >= arrow_x && mx < arrow_max_x;
            if (on_arrow)
            {
                node.open = !node.open;
                if (node.open)
                    LoadChildren(node);
                selected_addr = node.address;
            }
            else
            {
                select_node(selected_addr, prop, properties_open, node.address, node.name, node.cls,
                    BuildPath(node.address), node.loaded ? (int)node.children.size() : -1);
                if (dbl && has_children)
                {
                    node.open = !node.open;
                    if (node.open)
                        LoadChildren(node);
                }
            }
        }
        if (right_clicked)
        {
            selected_addr = node.address;
            open_ctx(ctx, node.address, node.name, node.cls, BuildPath(node.address), ctx_pos);
        }

        if (hovered && !selected)
            dl->AddRectFilled(row_pos, row_max, col::white(12));
        if (selected)
            dl->AddRectFilled(row_pos, row_max, col::white(20));

        if (has_children)
            ImGui::RenderArrow(dl, ImVec2(arrow_x, row_pos.y + row_h * 0.5f - 4.f), col::text,
                node.open ? ImGuiDir_Down : ImGuiDir_Right, 0.8f);

        float icon_x = row_pos.x + depth * indent + indent + 4.f;
        gui::draw_icon(dl, node.cls, ImVec2(icon_x, row_pos.y + (row_h - icon_size) * 0.5f), icon_size);

        float text_x = icon_x + icon_size + 5.f;
        float text_y = row_pos.y + (row_h - ImGui::GetTextLineHeight()) * 0.5f;
        ImU32 text_col = selected ? col::accent : col::text;
        const char* label = node.name.empty() ? "?" : node.name.c_str();
        dl->AddText(ImVec2(text_x, text_y), text_col, label);

        if (Cheat::ValueBase::IsClass(node.cls))
        {
            std::string val = Cheat::ValueBase::Format(node.address, node.cls);
            if (!val.empty())
            {
                float lx = text_x + ImGui::CalcTextSize(label).x + 6.f;
                std::string suffix = "= " + val;
                dl->AddText(ImVec2(lx, text_y), col::green, suffix.c_str());
            }
        }

        ImGui::SetCursorScreenPos(ImVec2(row_pos.x, row_pos.y + row_h));

        if (node.open && node.loaded)
        {
            int shown = (int)node.children.size();
            if (shown > 800) shown = 800;
            for (int i = 0; i < shown; ++i)
                render_node(node.children[i], depth + 1, selected_addr, ctx, ctx_pos, prop, properties_open);
            if ((int)node.children.size() > shown)
            {
                ImGui::SetCursorPosX(depth * indent + 28.f);
                ImGui::TextColored(ImColor(col::dim), "... %d more (use search)", (int)node.children.size() - shown);
            }
        }
    }

    void render_search_row(const SearchResult& r, int idx, std::uint64_t& selected_addr, ctx_target& ctx, ImVec2& ctx_pos,
        gui::properties_target& prop, bool& properties_open)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        constexpr float row_h = 22.f;
        constexpr float icon_size = 14.f;

        bool selected = (selected_addr == r.address);
        ImVec2 row_pos = ImGui::GetCursorScreenPos();
        float avail_w = ImGui::GetContentRegionAvail().x;
        ImVec2 row_max(row_pos.x + avail_w, row_pos.y + row_h);

        ImGui::PushID(idx);
        bool clicked = ImGui::Selectable("##srow", selected, 0, ImVec2(avail_w, row_h));
        bool right_clicked = ImGui::IsItemClicked(ImGuiMouseButton_Right);
        bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();

        if (clicked)
            select_node(selected_addr, prop, properties_open, r.address, r.name, r.cls, r.path, -1);
        if (right_clicked)
        {
            selected_addr = r.address;
            open_ctx(ctx, r.address, r.name, r.cls, r.path, ctx_pos);
        }

        if (hovered && !selected)
            dl->AddRectFilled(row_pos, row_max, col::white(12));
        if (selected)
            dl->AddRectFilled(row_pos, row_max, col::white(20));

        float icon_x = row_pos.x + 8.f;
        gui::draw_icon(dl, r.cls, ImVec2(icon_x, row_pos.y + (row_h - icon_size) * 0.5f), icon_size);

        float text_x = icon_x + icon_size + 5.f;
        float text_y = row_pos.y + (row_h - ImGui::GetTextLineHeight()) * 0.5f;
        ImU32 text_col = selected ? col::accent : col::text;
        const char* label = r.name.empty() ? "?" : r.name.c_str();
        dl->AddText(ImVec2(text_x, text_y), text_col, label);

        if (Cheat::ValueBase::IsClass(r.cls))
        {
            std::string val = Cheat::ValueBase::Format(r.address, r.cls);
            if (!val.empty())
            {
                float lx = text_x + ImGui::CalcTextSize(label).x + 6.f;
                std::string suffix = "= " + val;
                dl->AddText(ImVec2(lx, text_y), col::green, suffix.c_str());
            }
        }

        ImGui::SetCursorScreenPos(ImVec2(row_pos.x, row_pos.y + row_h));
    }

    void draw_explorer(bool* open)
    {
        if (!open || !*open)
            return;

        static std::uint64_t selected_addr = 0;
        static ctx_target ctx;
        static ImVec2 ctx_pos(0.f, 0.f);
        static bool properties_open = false;
        static gui::properties_target prop_target;
        static char search_buf[128] = "";

        EnsureRoot();

        constexpr float title_h = 30.f;
        constexpr float margin = 8.f;

        ImVec2 center = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(ImVec2(center.x + 80.f, center.y - 40.f), ImGuiCond_Once, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(320.f, 480.f), ImGuiCond_Once);
        ImGui::SetNextWindowSizeConstraints(ImVec2(220.f, 260.f), ImVec2(FLT_MAX, FLT_MAX));

        matcha_tool::push_scope();
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.f, 0.f, 0.f, 0.f));
        bool visible = ImGui::Begin("##explorer_window", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | 0);
        ImGui::PopStyleColor();

        if (!visible)
        {
            matcha_tool::pop_scope();
            ImGui::End();
            return;
        }

        ImVec2 wp = ImGui::GetWindowPos();
        ImVec2 ws = ImGui::GetWindowSize();
        matcha_tool::rect body = matcha_tool::card("explorer", open, title_h, margin);
        if (!*open)
            properties_open = false;

        float body_top = body.y;
        float body_h = body.h;
        float body_w = body.w;

        ImGui::SetCursorPos(ImVec2(body.x, body.y));
        ImGui::PushStyleColor(ImGuiCol_Border, col::outline);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.f, 0.f, 0.f, 0.f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
        ImGui::BeginChild("##explorer_body", ImVec2(body_w, body_h), ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar);
        ImGui::PopStyleVar();

        constexpr float search_pad = 6.f;
        constexpr float header_h = 22.f;

        ImGui::SetCursorPos(ImVec2(search_pad, search_pad));
        bool changed = ui::input("##explorer_search", search_buf, sizeof(search_buf), "search...");

        if (ImGui::IsItemDeactivatedAfterEdit() && search_buf[0])
            StartSearch(search_buf);
        if (changed && search_buf[0] == '\0' && g_search_on)
            StopSearch();
        if (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_Enter, false) && search_buf[0])
            StartSearch(search_buf);

        float search_bottom = search_pad + ImGui::GetItemRectSize().y;
        float panel_top = search_bottom + search_pad;
        float panel_h = body_h - panel_top - search_pad;
        float panel_w = body_w - search_pad * 2.f;

        ImGui::SetCursorPos(ImVec2(search_pad, panel_top));
        ImGui::PushStyleColor(ImGuiCol_Border, border_inner);
        ImGui::BeginChild("##explorer_panel", ImVec2(panel_w, panel_h), ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar);
        {
            ImVec2 pp = ImGui::GetWindowPos();
            ImVec2 psz = ImGui::GetWindowSize();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 hts = ImGui::CalcTextSize("datamodel");
            dl->AddText(ImVec2(pp.x + 8.f, pp.y + (header_h - hts.y) * 0.5f), col::text, "datamodel");
            dl->AddLine(ImVec2(pp.x + 1.f, pp.y + header_h), ImVec2(pp.x + psz.x - 1.f, pp.y + header_h), col::divider);

            ImGui::SetCursorPos(ImVec2(0.f, header_h));
            ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.f, 0.f, 0.f, 0.f));
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.f, 0.f, 0.f, 0.f));
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.f, 0.f, 0.f, 0.f));
            ImGui::BeginChild("##explorer_tree", ImVec2(psz.x, psz.y - header_h), ImGuiChildFlags_None);

            if (g_search_on)
            {
                std::lock_guard<std::mutex> lk(g_search_mtx);
                if (g_searching.load())
                    ImGui::TextColored(ImColor(col::dim), "searching...");
                if (g_search_results.empty() && !g_searching.load())
                    ImGui::TextColored(ImColor(col::dim), "no matches");

                ImGuiListClipper clipper;
                clipper.Begin((int)g_search_results.size(), 22.f);
                while (clipper.Step())
                {
                    for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                        render_search_row(g_search_results[i], i, selected_addr, ctx, ctx_pos, prop_target, properties_open);
                }
            }
            else if (g_root.address)
            {
                if (!g_root.loaded)
                    LoadChildren(g_root);
                for (auto& c : g_root.children)
                    render_node(c, 0, selected_addr, ctx, ctx_pos, prop_target, properties_open);
            }
            else
            {
                ImGui::TextColored(ImColor(col::dim), "not attached / no datamodel");
            }

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
            ImGui::PushStyleColor(ImGuiCol_PopupBg, col::popup);
            ImGui::PushStyleColor(ImGuiCol_Border, col::outline);
            ImGui::SetNextWindowPos(ctx_pos, ImGuiCond_Appearing);
            if (ImGui::BeginPopup("##ex_ctx_menu"))
            {
                if (ctx.valid)
                {
                    ImDrawList* pdl = ImGui::GetWindowDrawList();
                    constexpr float row_h = 24.f;
                    constexpr float pad_x = 10.f;
                    constexpr float w = 170.f;
                    ImVec2 pwp = ImGui::GetWindowPos();

                    float header_top = 8.f;
                    float name_h = ImGui::GetTextLineHeight();
                    const char* nm = ctx.name.empty() ? "?" : ctx.name.c_str();
                    pdl->AddText(ImVec2(pwp.x + pad_x, pwp.y + header_top), col::bright, nm);
                    pdl->AddText(ImVec2(pwp.x + pad_x, pwp.y + header_top + name_h + 2.f), col::text, ctx.cls.c_str());
                    float ctx_header_h = header_top + name_h * 2.f + 2.f + 8.f;
                    pdl->AddLine(ImVec2(pwp.x, pwp.y + ctx_header_h), ImVec2(pwp.x + w, pwp.y + ctx_header_h), col::divider);

                    ImGui::SetCursorPos(ImVec2(0.f, ctx_header_h));

                    auto ctx_row = [&](const char* label) -> bool {
                        ImGui::PushID(label);
                        ImVec2 rp = ImGui::GetCursorScreenPos();
                        ImVec2 rmax(rp.x + w, rp.y + row_h);
                        bool row_clicked = ImGui::Selectable("##r", false, 0, ImVec2(w, row_h));
                        bool hov = ImGui::IsItemHovered();
                        ImGui::PopID();
                        if (hov)
                            pdl->AddRectFilled(rp, rmax, col::white(20));
                        pdl->AddText(ImVec2(rp.x + pad_x, rp.y + (row_h - ImGui::GetTextLineHeight()) * 0.5f), col::text, label);
                        return row_clicked;
                    };

                    if (ctx_row("properties"))
                    {
                        fill_prop(prop_target, ctx);
                        properties_open = true;
                        ImGui::CloseCurrentPopup();
                    }
                    if (ctx_row("copy name"))
                    {
                        ImGui::SetClipboardText(ctx.name.c_str());
                        ImGui::CloseCurrentPopup();
                    }
                    if (ctx_row("copy class"))
                    {
                        ImGui::SetClipboardText(ctx.cls.c_str());
                        ImGui::CloseCurrentPopup();
                    }
                    if (ctx_row("copy path"))
                    {
                        ImGui::SetClipboardText(ctx.path.c_str());
                        ImGui::CloseCurrentPopup();
                    }
                    if (ctx_row("copy address"))
                    {
                        char buf[32];
                        std::snprintf(buf, sizeof(buf), "0x%llX", (unsigned long long)ctx.address);
                        ImGui::SetClipboardText(buf);
                        ImGui::CloseCurrentPopup();
                    }
                }
                ImGui::EndPopup();
            }
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar();

            ImGui::EndChild();
            ImGui::PopStyleColor(3);
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();

        ImGui::EndChild();
        ImGui::PopStyleColor(2);
        matcha_tool::pop_scope();
        ImGui::End();

        if (properties_open)
            gui::render_properties_window(&properties_open, wp, ws, prop_target);
    }

    void shutdown_impl()
    {
        StopSearch();
        g_root = Node{};
        g_root_addr = 0;
    }
}

namespace gui
{
    void explorer_init()
    {
    }

    void explorer_shutdown()
    {
        shutdown_impl();
    }

    void render_explorer_window(bool* open)
    {
        draw_explorer(open);
    }
}
