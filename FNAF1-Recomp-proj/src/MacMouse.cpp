#include "MacMouse.h"
#include "PakAssets.h"

namespace fnaf {
namespace mouse {

namespace {

Snapshot g_now;

bool In(float x, float y, float left, float top, float w, float h)
{
    return x >= left && x < left + w && y >= top && y < top + h;
}

} // namespace

void HandleEvent(const SDL_Event& event, int windowW, int windowH)
{
    if (event.type == SDL_EVENT_WINDOW_MOUSE_LEAVE) {
        g_now.inside = false;
        return;
    }
    float x, y;
    if (event.type == SDL_EVENT_MOUSE_MOTION) {
        x = event.motion.x;
        y = event.motion.y;
        g_now.moved = true;
    } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
               event.button.button == SDL_BUTTON_LEFT) {
        x = event.button.x;
        y = event.button.y;
        g_now.clicked = true;
    } else {
        return;
    }
    if (windowW <= 0 || windowH <= 0) return;
    // The 16:9 picture is letterboxed inside any window shape.
    float scale = (float)windowW / 1280.0f;
    if ((float)windowH / 720.0f < scale) scale = (float)windowH / 720.0f;
    const float offX = ((float)windowW - 1280.0f * scale) * 0.5f;
    const float offY = ((float)windowH - 720.0f * scale) * 0.5f;
    g_now.x = (x - offX) / scale;
    g_now.y = (y - offY) / scale;
    g_now.inside = g_now.x >= 0.0f && g_now.x <= 1280.0f &&
                   g_now.y >= 0.0f && g_now.y <= 720.0f;
}

Snapshot Take()
{
    const Snapshot out = g_now;
    g_now.moved = false;
    g_now.clicked = false;
    return out;
}

// The DOOR and LIGHT squares where the side panels draw them (scene y about
// 314-370 and 395-451 on the left, 10 px lower on the right), with their
// labels. The original's 62x120 click objects sit higher than the drawn
// squares, so these follow what is on screen. "Active 26" is the nose.
OfficeButton OfficeButtonAt(float x, float y)
{
    if (In(x, y, 23.0f, 300.0f, 62.0f, 85.0f)) return OFFICE_LEFT_DOOR;
    if (In(x, y, 23.0f, 388.0f, 62.0f, 82.0f)) return OFFICE_LEFT_LIGHT;
    if (In(x, y, 1517.0f, 310.0f, 62.0f, 82.0f)) return OFFICE_RIGHT_DOOR;
    if (In(x, y, 1517.0f, 395.0f, 62.0f, 80.0f)) return OFFICE_RIGHT_LIGHT;
    if (In(x, y, 670.0f, 232.0f, 16.0f, 16.0f)) return OFFICE_NOSE;
    return OFFICE_NONE;
}

// Hover zones "left low/high", "fast left" and their right twins stack
// (groups 83-88): 2, then 5 more, then 5 more.
float PanSpeed(float x)
{
    float d = 0.0f;
    if (x < 519.0f) d -= 2.0f;
    if (x < 303.0f) d -= 5.0f;
    if (x < 146.0f) d -= 5.0f;
    if (x >= 739.0f) d += 2.0f;
    if (x >= 988.0f) d += 5.0f;
    if (x >= 1136.0f) d += 5.0f;
    return d;
}

// "flip up" (img_156 at (442,691), hotspot (367,38)); "flip down" re-arms it.
bool MonitorBar(bool& armed, float x, float y)
{
    if (y < 640.0f) {
        armed = true;
        return false;
    }
    if (!armed || !In(x, y, 75.0f, 653.0f, 792.0f, 82.0f)) return false;
    armed = false;
    return true;
}

int CameraAt(float x, float y)
{
    for (int i = 0; i < 11; ++i) {
        const PakMapBtn b = PakMapButtonOf(i);
        if (In(x, y, b.x - 29.0f, b.y - 19.0f, 60.0f, 40.0f)) return i;
    }
    return -1;
}

bool MuteCallAt(float x, float y)
{
    return In(x, y, 27.0f, 22.0f, 121.0f, 31.0f);
}

// The four title words, by their images' hotspots.
int TitleRowAt(float x, float y)
{
    if (In(x, y, 174.0f, 404.0f, 203.0f, 33.0f)) return 0;
    if (In(x, y, 173.0f, 475.0f, 204.0f, 34.0f)) return 1;
    if (In(x, y, 172.0f, 549.0f, 226.0f, 44.0f)) return 2;
    if (In(x, y, 171.0f, 617.0f, 306.0f, 44.0f)) return 3;
    return -1;
}

bool CustomArrowAt(float x, float y, int& row, int& step)
{
    static const float plus[4] = { 311.0f, 593.0f, 876.0f, 1154.0f };
    static const float minus[4] = { 122.0f, 406.0f, 690.0f, 969.0f };
    for (int i = 0; i < 4; ++i) {
        const bool up = In(x, y, plus[i], 470.0f, 34.0f, 52.0f);
        if (up || In(x, y, minus[i], 470.0f, 34.0f, 52.0f)) {
            row = i;
            step = up ? 1 : -1;
            return true;
        }
    }
    return false;
}

bool CustomStartAt(float x, float y)
{
    return In(x, y, 1044.0f, 603.0f, 186.0f, 58.0f);
}

} // namespace mouse
} // namespace fnaf
