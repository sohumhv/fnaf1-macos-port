#include "InputSystem.h"

#include <cstdio>

using namespace fnaf;

static int failures = 0;

static void Check(bool condition, const char* message)
{
    if (!condition) {
        std::printf("FAIL: %s\n", message);
        ++failures;
    }
}

int main()
{
    GameInput output;
    ControllerSnapshot state;
    state.connected = true;
    UpdateInputFromSnapshot(output, state);
    Check(output.lookDir == 0.0f && !output.cameraToggle,
          "neutral snapshot remains neutral");

    state.leftX = 0.20f;
    state.rightY = -1.5f;
    UpdateInputFromSnapshot(output, state);
    Check(output.lookDir == 0.0f, "stick deadzone is applied");
    Check(output.aimY == -1.0f, "axis values are clamped");

    state.leftX = -0.75f;
    state.leftTrigger = 0.8f;
    state.buttons = CONTROLLER_BUTTON_A | CONTROLLER_BUTTON_LEFT_SHOULDER |
                    CONTROLLER_BUTTON_DPAD_RIGHT;
    UpdateInputFromSnapshot(output, state);
    Check(output.lookDir == -0.75f && output.leftDoorAxis == 0.8f,
          "analog axes and trigger are forwarded");
    Check(output.cameraToggle && output.leftLightToggle && output.cameraRight,
          "button press edges are reported");
    Check(output.aHeld && output.leftShoulderHeld,
          "held-button levels are reported");

    UpdateInputFromSnapshot(output, state);
    Check(!output.cameraToggle && !output.leftLightToggle && !output.cameraRight,
          "held buttons do not repeat edge events");

    state.buttons = 0;
    state.leftTrigger = 0.0f;
    UpdateInputFromSnapshot(output, state);
    state.buttons = CONTROLLER_BUTTON_A | CONTROLLER_BUTTON_LEFT_SHOULDER;
    state.leftTrigger = 1.0f;
    UpdateInputFromSnapshot(output, state);
    Check(output.cameraToggle && output.leftLightToggle && output.leftDoorToggle,
          "released controls can trigger a new edge");

    state.connected = false;
    UpdateInputFromSnapshot(output, state);
    Check(output.lookDir == 0.0f && !output.aHeld && !output.leftDoorAxis,
          "disconnect clears analog and held input");

    state.connected = true;
    state.buttons = CONTROLLER_BUTTON_A;
    UpdateInputFromSnapshot(output, state);
    Check(output.cameraToggle, "reconnect starts with a fresh edge state");

    if (failures != 0) return 1;
    std::puts("Input mapping checks passed.");
    return 0;
}
