// Hit areas and event handling of the macOS mouse controls.
#include "MacMouse.h"

#include <cstdio>

using namespace fnaf::mouse;

static int g_failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++g_failures; } } while (0)

int main()
{
    CHECK(OfficeButtonAt(54, 342) == OFFICE_LEFT_DOOR);
    CHECK(OfficeButtonAt(54, 423) == OFFICE_LEFT_LIGHT);
    CHECK(OfficeButtonAt(1548, 351) == OFFICE_RIGHT_DOOR);
    CHECK(OfficeButtonAt(1548, 433) == OFFICE_RIGHT_LIGHT);
    CHECK(OfficeButtonAt(678, 240) == OFFICE_NOSE);
    CHECK(OfficeButtonAt(640, 360) == OFFICE_NONE);
    CHECK(OfficeButtonAt(54, 260) == OFFICE_NONE);   // wall above the panel

    CHECK(PanSpeed(640) == 0.0f);
    CHECK(PanSpeed(400) == -2.0f);
    CHECK(PanSpeed(10) == -12.0f);
    CHECK(PanSpeed(800) == 2.0f);
    CHECK(PanSpeed(1270) == 12.0f);

    bool armed = false;
    CHECK(!MonitorBar(armed, 500, 700));   // resting on the bar does nothing
    CHECK(!MonitorBar(armed, 500, 400));
    CHECK(MonitorBar(armed, 500, 700));
    CHECK(!MonitorBar(armed, 500, 700));   // once per entry
    CHECK(!MonitorBar(armed, 500, 600));
    CHECK(MonitorBar(armed, 500, 700));
    CHECK(!MonitorBar(armed, 500, 600));
    CHECK(!MonitorBar(armed, 1000, 700));  // right of the bar

    CHECK(CameraAt(983, 353) == 0);
    CHECK(CameraAt(1195, 437) == 10);
    CHECK(CameraAt(100, 100) == -1);
    CHECK(MuteCallAt(87, 37));
    CHECK(TitleRowAt(275, 420) == 0);
    CHECK(TitleRowAt(324, 639) == 3);
    CHECK(TitleRowAt(900, 420) == -1);
    int row = -1, step = 0;
    CHECK(CustomArrowAt(320, 490, row, step) && row == 0 && step == 1);
    CHECK(CustomArrowAt(975, 490, row, step) && row == 3 && step == -1);
    CHECK(!CustomArrowAt(640, 100, row, step));
    CHECK(CustomStartAt(1100, 630));

    // events: window points are scaled to 1280x720, flags last one frame
    SDL_Event e;
    SDL_zero(e);
    e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.x = 320;
    e.button.y = 180;
    HandleEvent(e, 640, 360);
    Snapshot s = Take();
    CHECK(s.clicked && s.inside && s.x == 640.0f && s.y == 360.0f);
    s = Take();
    CHECK(!s.clicked && s.inside);
    SDL_zero(e);
    e.type = SDL_EVENT_WINDOW_MOUSE_LEAVE;
    HandleEvent(e, 640, 360);
    CHECK(!Take().inside);

    std::printf("%s\n", g_failures ? "mouse tests failed" : "mouse tests passed");
    return g_failures ? 1 : 0;
}
