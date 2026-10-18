#include "pch.h"
#include "glass.h"
#include "esp_preview_window.h"
#include "matcha_tool.h"
#include "imgui.h"
#include "features/visuals/ESPPreview.h"

namespace gui
{
    void render_esp_preview_window(bool* open, ImVec2 anchor_pos, ImVec2 anchor_size, float anim)
    {
        if (!open || !*open)
            return;

        constexpr float title_h = 30.f;
        constexpr float margin = 8.f;
        constexpr float gap = 8.f;

        // размер держим свой, к меню привязана только позиция
        constexpr float win_w = 356.f;
        constexpr float win_h = 504.f;

        // slide-out: at anim=0 the window sits fully behind the main GUI and
        // emerges to the right as anim approaches 1
        const float slide = (1.f - anim) * (win_w + gap + 12.f);
        ImGui::SetNextWindowPos(ImVec2(anchor_pos.x + anchor_size.x + gap - slide, anchor_pos.y), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(win_w, win_h), ImGuiCond_Always);

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, anim);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.f, 0.f, 0.f, 0.f));  // bg drawn manually so it can be masked
        matcha_tool::push_scope();
        bool visible = ImGui::Begin("##esp_preview_window", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar
            | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);
        ImGui::PopStyleColor();

        if (!visible)
        {
            matcha_tool::pop_scope();
            ImGui::End();
            ImGui::PopStyleVar();   // alpha
            return;
        }

        ImVec2 wp = ImGui::GetWindowPos();
        ImVec2 ws = ImGui::GetWindowSize();
        ImDrawList* draw = ImGui::GetWindowDrawList();

        // Mask: nothing is drawn left of the menu's right edge, so the panel
        // looks like it slides out from underneath the menu instead of showing
        // through its translucent backdrop.
        const float reveal_x = anchor_pos.x + anchor_size.x;
        const ImVec2 clip_min(reveal_x, wp.y - 2.f);
        const ImVec2 clip_max(wp.x + ws.x + 2.f, wp.y + ws.y + 2.f);
        draw->PushClipRect(clip_min, clip_max, false);

        // the glass pass has no ImGui clip list, so hand it the mask rect
        // directly while the matcha card is drawn
        glass::set_clip(clip_min.x, clip_min.y, clip_max.x, clip_max.y);
        matcha_tool::rect body = matcha_tool::card("esp preview", open, title_h, margin);
        glass::clear_clip();

        ImGui::SetCursorPos(ImVec2(body.x, body.y));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.f, 0.f, 0.f, 0.f));
        ImGui::BeginChild("##esp_preview_body", ImVec2(body.w, body.h),
            ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar);
        // the child has its own draw list, so the mask has to be applied to it
        // as well, otherwise the preview would bleed over the menu
        ImGui::GetWindowDrawList()->PushClipRect(clip_min, clip_max, false);
        Cheat::Visuals::ESPPreview::Render();
        ImGui::GetWindowDrawList()->PopClipRect();
        ImGui::EndChild();
        ImGui::PopStyleColor();

        draw->PopClipRect();
        matcha_tool::pop_scope();
        ImGui::End();
        ImGui::PopStyleVar();   // alpha
    }
}
