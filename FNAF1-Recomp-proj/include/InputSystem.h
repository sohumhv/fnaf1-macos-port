/**
 * InputSystem.h: platform-neutral game controls and controller snapshots
 * VS2010-compatible
 */

#ifndef FNAF_INPUT_SYSTEM_H
#define FNAF_INPUT_SYSTEM_H

#include "Types.h"
#include "MenuSystem.h"

namespace fnaf {

#define INPUT_DEADZONE 0.24f

enum ControllerButton {
    CONTROLLER_BUTTON_A             = 1u << 0,
    CONTROLLER_BUTTON_B             = 1u << 1,
    CONTROLLER_BUTTON_X             = 1u << 2,
    CONTROLLER_BUTTON_Y             = 1u << 3,
    CONTROLLER_BUTTON_START         = 1u << 4,
    CONTROLLER_BUTTON_DPAD_UP       = 1u << 5,
    CONTROLLER_BUTTON_DPAD_DOWN     = 1u << 6,
    CONTROLLER_BUTTON_DPAD_LEFT     = 1u << 7,
    CONTROLLER_BUTTON_DPAD_RIGHT    = 1u << 8,
    CONTROLLER_BUTTON_LEFT_SHOULDER = 1u << 9,
    CONTROLLER_BUTTON_RIGHT_SHOULDER= 1u << 10,
    CONTROLLER_BUTTON_LEFT_STICK    = 1u << 11,
    CONTROLLER_BUTTON_RIGHT_STICK   = 1u << 12,
    CONTROLLER_BUTTON_GUIDE         = 1u << 13
};

struct ControllerSnapshot {
    bool connected;
    float leftX;
    float leftY;
    float rightX;
    float rightY;
    float leftTrigger;
    float rightTrigger;
    unsigned int buttons;

    ControllerSnapshot()
        : connected(false), leftX(0), leftY(0), rightX(0), rightY(0),
          leftTrigger(0), rightTrigger(0), buttons(0) {}
};

struct GameInput {
    float lookDir;          // -1.0 left, 0 center, 1.0 right (Left Stick X)
    float lookDirY;         // v2.60: Left Stick Y (-1 down, +1 up; deadzoned)
    float aimX;             // v2.157: Right Stick X (-1 left, 1 right; deadzoned)
    float aimY;             // v2.157: Right Stick Y (-1 down, 1 up; deadzoned)
    bool leftLightToggle;   // LB toggle
    bool rightLightToggle;  // RB toggle
    bool leftDoorToggle;    // LT toggle (>128)
    bool rightDoorToggle;   // RT toggle (>128)
    float leftDoorAxis;     // v2.21: LT analog (0..1) — "analog door" test feature
    float rightDoorAxis;    // v2.21: RT analog (0..1)
    bool cameraToggle;      // A toggle
    bool cameraUp;
    bool cameraDown;
    bool cameraLeft;
    bool cameraRight;
    bool pause;             // Start
    bool back;              // B
    bool leftShoulderHeld;  // LB level (debug combos / sprite browser)
    bool rightShoulderHeld; // RB level
    bool tunerToggle;       // v2.7.11: L3+R3 edge (PERSPECTIVE tuner enter/exit)
    bool yToggle;           // v2.7.11: Y button edge (tuner knob reset)
    bool xHeld;             // v2.54: X button level (title hold-to-wipe save)
    bool aHeld;             // v2.60: A button level (FNAF2 cursor click/hold)
    bool bHeld;             // v2.157: B button level (SL's "step back" hold)
    bool guidePressed;      // v2.77: the GUIDE (big X) button edge — the
                            // console's normal "leave the game" key (the
                            // user asked: exit via Guide; the boot selector
                            // stays a start-screen-only thing)

    GameInput() : lookDir(0), lookDirY(0), aimX(0), aimY(0),
                  leftLightToggle(false), rightLightToggle(false),
                  leftDoorToggle(false), rightDoorToggle(false),
                  leftDoorAxis(0), rightDoorAxis(0),
                  cameraToggle(false), cameraUp(false), cameraDown(false),
                  cameraLeft(false), cameraRight(false), pause(false), back(false),
                  leftShoulderHeld(false), rightShoulderHeld(false),
                  tunerToggle(false), yToggle(false), xHeld(false), aHeld(false),
                  bHeld(false), guidePressed(false) {}
};

// Convert a platform-neutral controller snapshot to game controls.
void UpdateInputFromSnapshot(GameInput& out, const ControllerSnapshot& state);

// Poll the active platform's input backend and fill GameInput.
// The SDL3 desktop mapping uses WASD for movement, JLIK for the right stick,
// arrow keys for the D-pad, and Q/E/1/2/Space/Backspace/Return for actions.
void UpdateInput(GameInput& out);
void ShutdownInput();

// Also expose low-level MenuInput for menu (reuse GameInput)
MenuInput PollMenuInputFromGameInput(const GameInput& gi);

} // namespace fnaf

#endif // FNAF_INPUT_SYSTEM_H
