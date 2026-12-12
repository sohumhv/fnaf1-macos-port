/**
 * GraphicsSettings.h — the optional display settings (all default to the
 * original look): v-sync, render resolution, anti-aliasing, fullscreen.
 *
 * The game is drawn at its native 1280x720 layout; "resolution" only changes
 * how many pixels that layout is rendered with, and the result is letterboxed
 * to any window shape. Persisted in fnaf_gfx.ini next to the saves.
 */
#ifndef FNAF_GRAPHICS_SETTINGS_H
#define FNAF_GRAPHICS_SETTINGS_H

namespace fnaf {

struct GraphicsSettings {
    bool vsync;        // present on the display refresh (default on)
    int  resolution;   // 0 = 1280x720, 1 = Full HD 1920x1080, 2 = QHD 2560x1440
    int  aa;           // 0 = off, 1 = MSAA 4x
    bool fullscreen;

    enum { RESOLUTION_COUNT = 3, AA_COUNT = 2 };

    GraphicsSettings() : vsync(true), resolution(0), aa(0), fullscreen(false) {}

    int Width() const  { static const int w[RESOLUTION_COUNT] = { 1280, 1920, 2560 }; return w[Clamp(resolution)]; }
    int Height() const { static const int h[RESOLUTION_COUNT] = { 720, 1080, 1440 }; return h[Clamp(resolution)]; }
    int Samples() const { return aa == 1 ? 4 : 1; }
    static const char* ResolutionName(int r) {
        static const char* n[RESOLUTION_COUNT] = { "HD 1280x720", "Full HD 1920x1080", "QHD 2560x1440" };
        return n[Clamp(r)];
    }
    static const char* AaName(int a) { return a == 1 ? "MSAA 4x" : "Off"; }
    static int Clamp(int r) { return r < 0 ? 0 : (r >= RESOLUTION_COUNT ? RESOLUTION_COUNT - 1 : r); }

    static bool Load(GraphicsSettings& out);
    static bool Save(const GraphicsSettings& in);
};

} // namespace fnaf

#endif
