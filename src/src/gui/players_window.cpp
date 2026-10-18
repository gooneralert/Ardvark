#include "pch.h"
#include "players_window.h"
#include "matcha_tool.h"
#include "imgui.h"
#include "core/player/PlayerHandler.h"
#include "core/globals/Globals.h"
#include "core/memory/Memory.h"
#include "core/roblox/classes/Classes.h"
#include "core/roblox/offsets/Offsets.h"
#include "features/misc/PlayerAvatars.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_set>
#include <vector>

namespace gui
{
    static std::uint64_t g_sel = 0;
    static std::int64_t g_sel_uid = 0;
    static char g_sel_user[64]{};
    static char g_sel_disp[64]{};
    static std::unordered_set<std::uint64_t> g_friends;
    static std::uint64_t g_target = 0;
    static std::uint64_t g_spectate = 0;
    static std::uint64_t g_spec_prev_subj = 0;
    static std::int32_t g_spec_prev_type = 0;

    struct row_t
    {
        std::uint64_t addr;
        std::int64_t uid;
        std::string user;
        std::string disp;
    };

    static void set_sel(const row_t& r)
    {
        g_sel = r.addr;
        g_sel_uid = r.uid;
        std::snprintf(g_sel_user, sizeof(g_sel_user), "%s", r.user.c_str());
        std::snprintf(g_sel_disp, sizeof(g_sel_disp), "%s", r.disp.c_str());
    }

    static const char* status_for(const Cheat::PlayerCache& c)
    {
        if (c.is_corpse)
            return "dead";
        if (g_friends.count(c.address))
            return "friend";
        std::uint64_t local_team = Cheat::PlayerHandler::LocalTeamFolder();
        if (local_team && Cheat::PlayerHandler::IsTeammate(c, local_team))
            return "teammate";
        if (!c.is_player)
            return "bot";
        if (local_team && c.team_folder && c.team_folder != local_team)
            return "frag";
        return "neutral";
    }

    static ImU32 status_col(const char* st)
    {
        if (std::strcmp(st, "friend") == 0 || std::strcmp(st, "teammate") == 0)
            return col::green;
        if (std::strcmp(st, "frag") == 0)
            return col::red;
        if (std::strcmp(st, "dead") == 0)
            return col::dim;
        return col::bright;
    }

    static void do_teleport(const Cheat::PlayerCache& c)
    {
        if (!c.humanoidRootPart || !Cheat::Globals::Players)
            return;

        std::uint64_t local = g_Memory.Read<std::uint64_t>(
            Cheat::Globals::Players->address + ::Player::LocalPlayer);
        if (!g_Memory.IsValid(local))
            return;

        std::uint64_t lchar = g_Memory.Read<std::uint64_t>(
            local + ::Player::ModelInstance);
        if (!g_Memory.IsValid(lchar))
            return;

        Cheat::Instance ch(lchar);
        auto hrp = ch.FindFirstChild("HumanoidRootPart");
        if (!hrp || !g_Memory.IsValid(hrp->address))
            hrp = ch.FindFirstChild("Torso");
        if (!hrp || !g_Memory.IsValid(hrp->address))
            return;

        Vector3 pos = Cheat::BasePart(c.humanoidRootPart->address).GetPosition();
        pos.y += 3.f;
        Cheat::BasePart(hrp->address).SetPosition(pos);
    }

    static void do_spectate(const Cheat::PlayerCache& c, bool on)
    {
        if (!Cheat::Globals::Workspace)
            return;

        auto cam = Cheat::Globals::Workspace->GetCurrentCamera();
        if (!cam || !g_Memory.IsValid(cam->address))
            return;

        if (on)
        {
            if (!c.humanoid || !g_Memory.IsValid(c.humanoid->address))
                return;

            g_spec_prev_subj = g_Memory.Read<std::uint64_t>(
                cam->address + ::Camera::CameraSubject);
            g_spec_prev_type = g_Memory.Read<std::int32_t>(
                cam->address + ::Camera::CameraType);

            g_Memory.Write<std::uint64_t>(
                cam->address + ::Camera::CameraSubject,
                c.humanoid->address);
            g_Memory.Write<std::int32_t>(
                cam->address + ::Camera::CameraType, 5);
            g_spectate = c.address;
        }
        else
        {
            if (g_Memory.IsValid(g_spec_prev_subj))
            {
                g_Memory.Write<std::uint64_t>(
                    cam->address + ::Camera::CameraSubject,
                    g_spec_prev_subj);
            }
            g_Memory.Write<std::int32_t>(
                cam->address + ::Camera::CameraType,
                g_spec_prev_type);
            g_spectate = 0;
            g_spec_prev_subj = 0;
        }
    }

    void render_players_window(bool* open)
    {
        if (!open || !*open)
            return;

        constexpr float title_h = 30.f;
        constexpr float margin = 8.f;
        constexpr float gap = 8.f;

        ImVec2 center = ImGui::GetMainViewport()->GetCenter();

        matcha_tool::push_scope();
        ImGui::SetNextWindowPos(ImVec2(center.x - 30.f, center.y + 30.f), ImGuiCond_Once, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(660.f, 440.f), ImGuiCond_Always);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.f, 0.f, 0.f, 0.f));
        bool visible = ImGui::Begin("##players_window", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoResize);
        ImGui::PopStyleColor();

        if (!visible)
        {
            matcha_tool::pop_scope();
            ImGui::End();
            return;
        }

        matcha_tool::rect body = matcha_tool::card("players", open, title_h, margin);
        matcha_tool::body_bg_begin();

        const float list_w = std::max(150.f, body.w * 0.30f);
        const float profile_w = body.w - list_w - gap;

        std::vector<row_t> rows;
        rows.reserve(Cheat::PlayerHandler::GetPlayerCount());
        Cheat::PlayerHandler::ForEachPlayer([&](const Cheat::PlayerCache& c)
        {
            if (!c.is_player)
                return;
            row_t r{};
            r.addr = c.address;
            r.uid = c.user_id;
            r.user = c.name.empty() ? "unknown" : c.name;
            r.disp = c.displayName.empty() ? r.user : c.displayName;
            rows.push_back(std::move(r));
        });

        if (rows.empty())
        {
            g_sel = 0;
            g_sel_uid = 0;
            g_sel_user[0] = 0;
            g_sel_disp[0] = 0;
        }
        else
        {
            bool still = false;
            for (const auto& r : rows)
            {
                if (r.addr == g_sel)
                {
                    still = true;
                    g_sel_uid = r.uid;
                    std::snprintf(g_sel_user, sizeof(g_sel_user), "%s", r.user.c_str());
                    std::snprintf(g_sel_disp, sizeof(g_sel_disp), "%s", r.disp.c_str());
                    break;
                }
            }
            if (!still)
                set_sel(rows[0]);
        }

        Cheat::PlayerCache cur{};
        bool have = false;
        if (g_sel)
        {
            cur = Cheat::PlayerHandler::GetCachedPlayer(g_sel);
            have = (cur.address == g_sel);
        }

        // --- left: the player list (matcha panel + list widget) ---------------
        ui::begin_area(body.x, body.y, list_w, body.h);
        ui::begin_panel("players", body.h);
        {
            std::vector<const char*> names;
            names.reserve(rows.size());
            int sel = -1;
            for (int i = 0; i < (int)rows.size(); ++i)
            {
                names.push_back(rows[i].disp.c_str());
                if (rows[i].addr == g_sel)
                    sel = i;
            }

            if (names.empty())
            {
                ui::row("no players", col::dim);
            }
            else
            {
                int chosen = sel;
                if (ui::list("##pl_list", names, chosen, ImGui::GetContentRegionAvail().y) && chosen >= 0)
                    set_sel(rows[chosen]);
            }
        }
        ui::end_panel();

        // --- right: the profile (matcha panel, custom head + rows + buttons) --
        ui::begin_area(body.x + list_w + gap, body.y, profile_w, body.h);
        ui::begin_panel("profile", body.h);
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            const float avail_x = ImGui::GetContentRegionAvail().x;
            const ImVec2 head = ImGui::GetCursorScreenPos();
            const float avatar = std::min(96.f, avail_x * 0.40f);
            const ImVec2 av_min = head;
            const ImVec2 av_max(head.x + avatar, head.y + avatar);

            dl->AddRectFilled(av_min, av_max, col::white(10), 8.f);
            dl->AddRect(av_min, av_max, col::outline, 8.f);

            if (have)
            {
                std::uint64_t paddr = cur.player_address ? cur.player_address : cur.address;
                if (g_Memory.IsValid(paddr))
                {
                    std::int64_t live = Cheat::Player(paddr).GetUserId();
                    if (live > 0)
                        g_sel_uid = live;
                }
                if (g_sel_uid <= 0 && g_sel_user[0])
                {
                    std::int64_t by_name = Cheat::Features::PlayerAvatars::LookupUserId(g_sel_user);
                    if (by_name > 0)
                        g_sel_uid = by_name;
                }
            }

            ID3D11ShaderResourceView* srv = Cheat::Features::PlayerAvatars::Get(g_sel_uid);
            if (srv)
            {
                dl->AddImageRounded(ImTextureID((uintptr_t)srv), av_min, av_max,
                                    ImVec2(0.f, 0.f), ImVec2(1.f, 1.f), IM_COL32(255, 255, 255, 255), 8.f);
            }
            else
            {
                const char* t = g_sel_disp[0] ? g_sel_disp : "?";
                ImVec2 ts = ImGui::CalcTextSize(t);
                dl->AddText(ImVec2(av_min.x + (avatar - ts.x) * 0.5f, av_min.y + (avatar - ts.y) * 0.5f), col::dim, t);
            }

            const float info_x = av_max.x + 12.f;
            float info_w = head.x + avail_x - info_x;
            if (info_w < 60.f)
                info_w = 60.f;

            float hp = 0.f, max_hp = 100.f;
            if (have && cur.humanoid && g_Memory.IsValid(cur.humanoid->address))
            {
                Cheat::Humanoid hum(cur.humanoid->address);
                hp = hum.GetHealth();
                max_hp = hum.GetMaxHealth();
                if (max_hp < 1.f)
                    max_hp = 100.f;
            }

            const char* disp = g_sel_disp[0] ? g_sel_disp : "-";
            char user_buf[72]{};
            if (g_sel_user[0])
                std::snprintf(user_buf, sizeof(user_buf), "@%s", g_sel_user);
            else
                std::snprintf(user_buf, sizeof(user_buf), "-");

            const char* st = have ? status_for(cur) : "-";

            dl->AddText(ImVec2(info_x, head.y), col::bright, disp);
            dl->AddText(ImVec2(info_x, head.y + ImGui::GetTextLineHeight() + 3.f), col::text, user_buf);

            const float bar_y = head.y + ImGui::GetTextLineHeight() * 2.f + 14.f;
            const ImVec2 bar_min(info_x, bar_y);
            const ImVec2 bar_max(info_x + info_w, bar_y + 14.f);
            dl->AddRectFilled(bar_min, bar_max, col::white(28), 3.f);
            const float frac = max_hp > 0.f ? std::clamp(hp / max_hp, 0.f, 1.f) : 0.f;
            if (frac > 0.f)
                dl->AddRectFilled(bar_min, ImVec2(bar_min.x + info_w * frac, bar_max.y), col::fill, 3.f);
            dl->AddRect(bar_min, bar_max, col::white(40), 3.f);
            char hp_text[32];
            std::snprintf(hp_text, sizeof(hp_text), "%.0f / %.0f", hp, max_hp);
            dl->AddText(ImVec2(bar_min.x + 4.f, bar_y - 1.f), col::bright, hp_text);

            const float head_h = std::max(avatar, ImGui::GetTextLineHeight() * 3.f + 26.f);
            ImGui::Dummy(ImVec2(0.f, head_h));

            char uid_buf[32]{};
            std::snprintf(uid_buf, sizeof(uid_buf), "%lld", (long long)g_sel_uid);

            float dist = 0.f;
            if (have && cur.humanoidRootPart && Cheat::Globals::Players)
            {
                std::uint64_t lp = g_Memory.Read<std::uint64_t>(
                    Cheat::Globals::Players->address + ::Player::LocalPlayer);
                Cheat::PlayerCache loc = Cheat::PlayerHandler::GetCachedPlayer(lp);
                if (loc.humanoidRootPart && g_Memory.IsValid(loc.humanoidRootPart->address)
                    && g_Memory.IsValid(cur.humanoidRootPart->address))
                {
                    Vector3 a = Cheat::BasePart(loc.humanoidRootPart->address).GetPosition();
                    Vector3 b = Cheat::BasePart(cur.humanoidRootPart->address).GetPosition();
                    float dx = a.x - b.x;
                    float dy = a.y - b.y;
                    float dz = a.z - b.z;
                    dist = sqrtf(dx * dx + dy * dy + dz * dz);
                }
            }
            char dist_buf[32]{};
            std::snprintf(dist_buf, sizeof(dist_buf), "%.0f studs", dist);

            const char* tool = "-";
            if (have && !cur.toolName.empty())
                tool = cur.toolName.c_str();

            char age_buf[32]{};
            char team_buf[64]{};
            std::snprintf(age_buf, sizeof(age_buf), "-");
            std::snprintf(team_buf, sizeof(team_buf), "-");
            if (have && cur.player_address && g_Memory.IsValid(cur.player_address))
            {
                Cheat::Player pl(cur.player_address);
                std::int32_t age = pl.GetAccountAge();
                std::snprintf(age_buf, sizeof(age_buf), "%d d", (int)age);

                std::uint64_t team = pl.GetTeam();
                if (g_Memory.IsValid(team))
                {
                    std::string tn = Cheat::Instance(team).GetName();
                    if (!tn.empty())
                        std::snprintf(team_buf, sizeof(team_buf), "%s", tn.c_str());
                }
            }

            const char* rig = have ? (cur.isR6 ? "r6" : "r15") : "-";

            matcha_tool::row("status", st, status_col(st));
            matcha_tool::row("team", team_buf);
            matcha_tool::row("userid", uid_buf);
            matcha_tool::row("rig", rig);
            matcha_tool::row("distance", dist_buf);
            matcha_tool::row("tool", tool);
            matcha_tool::row("age", age_buf);
            matcha_tool::row("user", g_sel_user[0] ? g_sel_user : "-");

            ui::spacing(6.f);

            const bool is_friend = g_sel && g_friends.count(g_sel);
            const bool is_tgt = g_sel && g_target == g_sel;
            const bool is_spec = g_sel && g_spectate == g_sel;

            const int r0 = ui::buttons({ is_friend ? "unfriend" : "friend", is_tgt ? "untarget" : "target" });
            if (r0 == 0 && g_sel)
            {
                if (is_friend)
                    g_friends.erase(g_sel);
                else
                    g_friends.insert(g_sel);
            }
            else if (r0 == 1 && g_sel)
            {
                g_target = is_tgt ? 0 : g_sel;
            }

            const int r1 = ui::buttons({ is_spec ? "unspectate" : "spectate", "teleport" });
            if (r1 == 0 && have)
                do_spectate(cur, !is_spec);
            else if (r1 == 1 && have)
                do_teleport(cur);
        }
        ui::end_panel();

        matcha_tool::body_bg_end();
        matcha_tool::pop_scope();
        ImGui::End();
    }
}
