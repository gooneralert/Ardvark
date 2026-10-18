#include "pch.h"
#include "fonts.h"
#include "misc/imgui_freetype.h"
#include "font_fredoka_one.h"
#include "font_proxima_soft_bold.h"
#include "font_tahoma.h"
#include "font_tahoma_bold.h"
#include "font_proggyclean.h"
#include "font_visitor.h"

#include <Windows.h>
#include <string>
#include <cstring>

namespace fonts {

    ImFont* fredoka_one = nullptr;
    ImFont* proxima_soft_bold = nullptr;
    // heavier weight for the wordmark, loaded from .ttf next to the exe
    // (see add_proxima)
    ImFont* proxima_soft_extrabold = nullptr;
    ImFont* imgui = nullptr;
    ImFont* tahoma_bold = nullptr;
    ImFont* proggy_clean = nullptr;
    ImFont* visitor = nullptr;
    ImFont* verdana = nullptr;
    ImFont* menu = nullptr;

    ImFont* tahoma = nullptr;
    ImFont* music_regular = nullptr;
    ImFont* music_bold = nullptr;
    ImFont* esp = nullptr;
    ImFont* esp_bold = nullptr;

    // Inter: the face the Matcha UI remake draws with (see add_inter). These are
    // the menu's own font - ui()/ui_bold() prefer them, the wordmark and the
    // section/tab headers pin them explicitly.
    ImFont* inter_regular = nullptr;
    ImFont* inter_semi_bold = nullptr;

    static void cfg_aa(ImFontConfig& c, float size, bool own_data)
    {
        c = ImFontConfig();
        c.PixelSnapH = false;
        c.OversampleH = 3;
        c.OversampleV = 2;
        c.RasterizerMultiply = 1.15f;
        c.FontDataOwnedByAtlas = own_data;
        c.FontLoaderFlags = ImGuiFreeTypeLoaderFlags_LightHinting;
        c.SizePixels = size;
    }

    static ImFont* add_system(ImGuiIO& io, const char* file, float size, const ImWchar* ranges)
    {
        char path[MAX_PATH]{};
        if (GetWindowsDirectoryA(path, MAX_PATH) <= 0)
            return nullptr;
        strcat_s(path, "\\Fonts\\");
        strcat_s(path, file);

        ImFontConfig cfg;
        cfg_aa(cfg, size, true);
        return io.Fonts->AddFontFromFileTTF(path, size, &cfg, ranges);
    }

    static void merge_cyr(ImGuiIO& io, float size, const ImWchar* ranges_cyr)
    {
        ImFontConfig cfg;
        cfg_aa(cfg, size, false);
        cfg.MergeMode = true;
        io.Fonts->AddFontFromMemoryTTF(Tahoma, sizeof(Tahoma), size, &cfg, ranges_cyr);
    }

    // Lucide - the icon face the Matcha UI remake merges into Inter (the tab
    // rail glyphs, combo chevrons, footer icons). The remake ships the .ttf in
    // its assets/fonts folder; the post-build step copies it next to the exe.
    // Merged onto whichever Inter weight was just added so the shared matcha
    // widgets draw their glyphs in the overlay context too.
    static void merge_lucide(ImGuiIO& io, float size, const std::string& dir)
    {
        const std::string tries[3] = {
            dir + "assets\\fonts\\lucide.ttf",
            dir + "..\\..\\src\\gui\\matcha-ui\\assets\\fonts\\lucide.ttf",
            std::string("src/gui/matcha-ui/assets/fonts/lucide.ttf"),
        };

        for (const std::string& p : tries)
        {
            ImFontConfig cfg;
            cfg.MergeMode = true;
            cfg.GlyphOffset = { 0, 1 };
            cfg.Flags = ImFontFlags_NoLoadError;   // probing three paths
            if (io.Fonts->AddFontFromFileTTF(p.c_str(), size, &cfg))
                return;
        }
    }

    // Proxima Soft weights that ship as .ttf beside the exe (the post-build copy
    // puts them in a "fonts" folder) with the source tree as a fallback - the
    // same pattern the music player's Inter fonts use. Returns `def` when none
    // of the paths exist, so the caller always has a usable font.
    static ImFont* add_proxima(ImGuiIO& io, const char* file, float size,
                               const ImWchar* ranges, const ImWchar* ranges_cyr,
                               ImFont* def)
    {
        char base[MAX_PATH] = {};
        GetModuleFileNameA(nullptr, base, MAX_PATH);
        char* slash = strrchr(base, '\\');
        if (slash) *(slash + 1) = 0;
        const std::string dir = base;

        const std::string tries[3] = {
            dir + "fonts\\" + file,
            dir + "..\\..\\src\\gui\\resources\\fonts\\" + file,
            std::string("src/gui/resources/fonts/") + file,
        };

        for (const std::string& p : tries)
        {
            ImFontConfig cfg;
            cfg_aa(cfg, size, true);
            if (ImFont* f = io.Fonts->AddFontFromFileTTF(p.c_str(), size, &cfg, ranges))
            {
                merge_cyr(io, size, ranges_cyr);
                return f;
            }
        }
        return def;
    }

    // -------------------------------------------------------------------------
    // Inter - the face the Matcha UI remake draws its whole menu with. The
    // remake embeds the two .ttf files as byte arrays; the same files ship in
    // resources/fonts here (the post-build step copies them into "fonts\" next
    // to the exe), with the remake's own rasterization settings: pixel-snapped
    // pen, 2x oversampling, light hinting + forced autohint. Falls back to
    // `def` so a missing file can never leave the menu fontless.
    // -------------------------------------------------------------------------
    static ImFont* add_inter(ImGuiIO& io, const char* file, float size, float multiply,
                             const ImWchar* ranges, const ImWchar* ranges_cyr,
                             ImFont* def)
    {
        char base[MAX_PATH] = {};
        GetModuleFileNameA(nullptr, base, MAX_PATH);
        char* slash = strrchr(base, '\\');
        if (slash) *(slash + 1) = 0;
        const std::string dir = base;

        const std::string tries[4] = {
            dir + "fonts\\" + file,
            dir + "..\\..\\src\\gui\\resources\\fonts\\" + file,
            std::string("src/gui/resources/fonts/") + file,
            dir + "..\\..\\src\\music-player\\assets\\fonts\\" + file,
        };

        for (const std::string& p : tries)
        {
            ImFontConfig cfg;
            cfg = ImFontConfig();
            cfg.PixelSnapH          = true;   // whole-pixel glyph positions
            cfg.OversampleH         = 2;
            cfg.OversampleV         = 2;
            cfg.RasterizerMultiply  = multiply;
            cfg.FontDataOwnedByAtlas = true;
            cfg.Flags               = ImFontFlags_NoLoadError;  // probing 4 paths
            cfg.FontLoaderFlags     = ImGuiFreeTypeLoaderFlags_LightHinting |
                                      ImGuiFreeTypeLoaderFlags_ForceAutoHint;
            cfg.SizePixels          = size;
            if (ImFont* f = io.Fonts->AddFontFromFileTTF(p.c_str(), size, &cfg, ranges))
            {
                merge_lucide(io, size, dir);
                merge_cyr(io, size, ranges_cyr);
                return f;
            }
        }
        return def;
    }

    void load(ImGuiIO& io)
    {
        io.Fonts->SetFontLoader(ImGuiFreeType::GetFontLoader());
        io.Fonts->FontLoaderFlags = ImGuiFreeTypeLoaderFlags_LightHinting;

        const ImWchar* ranges_def = io.Fonts->GetGlyphRangesDefault();
        const ImWchar* ranges_cyr = io.Fonts->GetGlyphRangesCyrillic();

        menu = io.Fonts->AddFontDefault();
        merge_cyr(io, 13.f, ranges_cyr);

        ImFontConfig fk;
        cfg_aa(fk, 15.f, false);
        fredoka_one = io.Fonts->AddFontFromMemoryTTF(
            FredokaOne, sizeof(FredokaOne), 15.f, &fk, ranges_def);
        merge_cyr(io, 15.f, ranges_cyr);

        ImFontConfig psb;
        cfg_aa(psb, 14.f, false);
        proxima_soft_bold = io.Fonts->AddFontFromMemoryTTF(
            ProximaSoftBold, sizeof(ProximaSoftBold), 14.f, &psb, ranges_def);
        merge_cyr(io, 14.f, ranges_cyr);

        // heavier weight for the wordmark, from disk (falls back to the embedded
        // Bold when the .ttf is not next to the build).
        // NOTE: the "Light" and "SemiBold" downloads came back as the *Italic*
        // faces (post.italicAngle -12.5, style name "Light Italic" /
        // "SemiBold Italic"), so they are deliberately NOT registered - a full
        // italic menu was the result. Re-download the upright weights to add them.
        proxima_soft_extrabold = add_proxima(io, "ProximaSoft-ExtraBold.ttf", 15.f,
                                             ranges_def, ranges_cyr, proxima_soft_bold);

        ImFontConfig tah;
        cfg_aa(tah, 14.f, false);
        tahoma = io.Fonts->AddFontFromMemoryTTF(
            Tahoma, sizeof(Tahoma), 14.f, &tah, ranges_cyr);
        imgui = tahoma;
        if (!imgui)
        {
            imgui = add_system(io, "segoeui.ttf", 14.f, ranges_cyr);
            tahoma = imgui;
        }
        if (!imgui)
        {
            ImFontConfig def;
            cfg_aa(def, 14.f, true);
            imgui = io.Fonts->AddFontDefault(&def);
            merge_cyr(io, 14.f, ranges_cyr);
            tahoma = imgui;
        }

        ImFontConfig bold;
        cfg_aa(bold, 14.f, false);
        tahoma_bold = io.Fonts->AddFontFromMemoryTTF(
            TahomaBold, sizeof(TahomaBold), 14.f, &bold, ranges_def);
        merge_cyr(io, 14.f, ranges_cyr);

        ImFontConfig prog;
        cfg_aa(prog, 13.f, false);
        proggy_clean = io.Fonts->AddFontFromMemoryTTF(
            ProggyClean, sizeof(ProggyClean), 13.f, &prog, ranges_def);
        merge_cyr(io, 13.f, ranges_cyr);

        ImFontConfig vis;
        cfg_aa(vis, 12.f, false);
        visitor = io.Fonts->AddFontFromMemoryTTF(
            Visitor, sizeof(Visitor), 12.f, &vis, ranges_def);
        merge_cyr(io, 12.f, ranges_cyr);

        verdana = add_system(io, "verdana.ttf", 14.f, ranges_cyr);
        if (!verdana)
            verdana = tahoma;

        esp = fredoka_one ? fredoka_one : tahoma;
        esp_bold = tahoma_bold ? tahoma_bold : tahoma;

        // music player fonts: Inter (SIL OFL) from disk, falling back to tahoma
        {
            char base[MAX_PATH] = {};
            GetModuleFileNameA(nullptr, base, MAX_PATH);
            char* slash = strrchr(base, '\\');
            if (slash) *(slash + 1) = 0;
            const std::string dir = base;

            ImFontConfig mreg;
            cfg_aa(mreg, 18.f, true);
            music_regular = io.Fonts->AddFontFromFileTTF(
                (dir + "..\\..\\src\\music-player\\assets\\fonts\\Inter-Regular.ttf").c_str(),
                18.f, &mreg, ranges_def);
            if (!music_regular)
                music_regular = io.Fonts->AddFontFromFileTTF(
                    "src/music-player/assets/fonts/Inter-Regular.ttf", 18.f, &mreg, ranges_def);

            ImFontConfig mbold;
            cfg_aa(mbold, 18.f, true);
            music_bold = io.Fonts->AddFontFromFileTTF(
                (dir + "..\\..\\src\\music-player\\assets\\fonts\\Inter-SemiBold.ttf").c_str(),
                18.f, &mbold, ranges_def);
            if (!music_bold)
                music_bold = io.Fonts->AddFontFromFileTTF(
                    "src/music-player/assets/fonts/Inter-SemiBold.ttf", 18.f, &mbold, ranges_def);
        }
        if (!music_regular) music_regular = tahoma;
        if (!music_bold)    music_bold = tahoma_bold ? tahoma_bold : tahoma;

        // Inter (Matcha UI remake face). Loaded at the same 14 px the legacy UI
        // faces use so every layout that pushes fonts::ui() keeps its metrics;
        // the menu itself pushes it at fonts::menu_size() (13 px) - see
        // gui.cpp render_menu_window.
        inter_regular = add_inter(io, "Inter-Regular.ttf", 14.f, 1.15f,
                                  ranges_def, ranges_cyr, nullptr);
        inter_semi_bold = add_inter(io, "Inter-SemiBold.ttf", 14.f, 1.10f,
                                    ranges_def, ranges_cyr, nullptr);
        // both stay null when neither the shipped nor the source path exists;
        // fonts::menu_regular()/menu_bold() then fall back to the legacy UI font

        io.FontDefault = menu ? menu : (imgui ? imgui : tahoma);
    }

}
