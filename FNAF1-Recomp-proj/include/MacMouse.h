// macOS mouse controls. The original is mouse driven; these are its hover and
// click areas in the 1280x720 window, taken from the frame data.
#ifndef FNAF_MAC_MOUSE_H
#define FNAF_MAC_MOUSE_H

#include <SDL3/SDL.h>

namespace fnaf {
namespace mouse {

struct Snapshot {
    float x, y;       // 1280x720 window coordinates
    bool inside;      // the pointer is over the window
    bool moved;       // it moved since the last frame
    bool clicked;     // left button went down since the last frame
    Snapshot() : x(0), y(0), inside(false), moved(false), clicked(false) {}
};

// Feed window events in; Take() returns the frame's state and clears the
// one-frame flags.
void HandleEvent(const SDL_Event& event, int windowW, int windowH);
Snapshot Take();

enum OfficeButton {
    OFFICE_NONE, OFFICE_LEFT_DOOR, OFFICE_LEFT_LIGHT,
    OFFICE_RIGHT_DOOR, OFFICE_RIGHT_LIGHT, OFFICE_NOSE
};

// x/y in office scene coordinates (the 1600x720 room before pan and bend).
OfficeButton OfficeButtonAt(float x, float y);

// Office pan in pixels per 60 Hz frame for a pointer at window x.
float PanSpeed(float x);

// The monitor flips when the pointer enters the bar, and again only after it
// has left upwards.
bool MonitorBar(bool& armed, float x, float y);

int CameraAt(float x, float y);       // CameraId on the map, or -1
bool MuteCallAt(float x, float y);
int TitleRowAt(float x, float y);     // 0 New, 1 Continue, 2 6th, 3 Custom, -1
// Customize screen: true on an arrow, with the animatronic row and -1/+1.
bool CustomArrowAt(float x, float y, int& row, int& step);
bool CustomStartAt(float x, float y);

} // namespace mouse
} // namespace fnaf

#endif
