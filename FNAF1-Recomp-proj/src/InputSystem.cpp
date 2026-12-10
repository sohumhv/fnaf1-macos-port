/**
 * InputSystem.cpp: platform input adapters and game-control mapping
 * VS2010-compatible game-control mapping
 */

#include "InputSystem.h"
#include <cmath>

#if defined(FNAF_MACOS)
#include <SDL3/SDL.h>
#else
#include <xtl.h>
#ifndef XINPUT_GAMEPAD_X
#define XINPUT_GAMEPAD_X 0x4000
#endif
#ifndef XINPUT_GAMEPAD_BIGBUTTON
#define XINPUT_GAMEPAD_BIGBUTTON 0x0800
#endif
#ifndef XINPUT_GAMEPAD_LEFT_THUMB
#define XINPUT_GAMEPAD_LEFT_THUMB 0x0040
#endif
#ifndef XINPUT_GAMEPAD_RIGHT_THUMB
#define XINPUT_GAMEPAD_RIGHT_THUMB 0x0080
#endif
#endif

namespace fnaf {

static float ClampAxis(float value)
{
    if (value > 1.0f) return 1.0f;
    if (value < -1.0f) return -1.0f;
    if (fabs(value) < INPUT_DEADZONE) return 0.0f;
    return value;
}

void UpdateInputFromSnapshot(GameInput& out, const ControllerSnapshot& state)
{
    static unsigned int previousButtons = 0;
    static bool previousLeftTrigger = false;
    static bool previousRightTrigger = false;

    out = GameInput();
    if (!state.connected) {
        previousButtons = 0;
        previousLeftTrigger = false;
        previousRightTrigger = false;
        return;
    }

    out.lookDir = ClampAxis(state.leftX);
    out.lookDirY = ClampAxis(state.leftY);
    out.aimX = ClampAxis(state.rightX);
    out.aimY = ClampAxis(state.rightY);

    const bool leftShoulder = (state.buttons & CONTROLLER_BUTTON_LEFT_SHOULDER) != 0;
    const bool rightShoulder = (state.buttons & CONTROLLER_BUTTON_RIGHT_SHOULDER) != 0;
    out.leftShoulderHeld = leftShoulder;
    out.rightShoulderHeld = rightShoulder;
    out.leftLightToggle = leftShoulder &&
        (previousButtons & CONTROLLER_BUTTON_LEFT_SHOULDER) == 0;
    out.rightLightToggle = rightShoulder &&
        (previousButtons & CONTROLLER_BUTTON_RIGHT_SHOULDER) == 0;

    float leftTrigger = state.leftTrigger;
    float rightTrigger = state.rightTrigger;
    if (leftTrigger < 0.0f) leftTrigger = 0.0f;
    if (leftTrigger > 1.0f) leftTrigger = 1.0f;
    if (rightTrigger < 0.0f) rightTrigger = 0.0f;
    if (rightTrigger > 1.0f) rightTrigger = 1.0f;
    const bool leftTriggerDown = leftTrigger > (128.0f / 255.0f);
    const bool rightTriggerDown = rightTrigger > (128.0f / 255.0f);
    out.leftDoorToggle = leftTriggerDown && !previousLeftTrigger;
    out.rightDoorToggle = rightTriggerDown && !previousRightTrigger;
    out.leftDoorAxis = leftTrigger;
    out.rightDoorAxis = rightTrigger;
    previousLeftTrigger = leftTriggerDown;
    previousRightTrigger = rightTriggerDown;

    const bool a = (state.buttons & CONTROLLER_BUTTON_A) != 0;
    const bool b = (state.buttons & CONTROLLER_BUTTON_B) != 0;
    const bool start = (state.buttons & CONTROLLER_BUTTON_START) != 0;
    out.aHeld = a;
    out.cameraToggle = a && (previousButtons & CONTROLLER_BUTTON_A) == 0;
    out.back = b && (previousButtons & CONTROLLER_BUTTON_B) == 0;
    out.bHeld = b;
    out.pause = start && (previousButtons & CONTROLLER_BUTTON_START) == 0;

    const unsigned int dpadButtons[] = {
        CONTROLLER_BUTTON_DPAD_UP, CONTROLLER_BUTTON_DPAD_DOWN,
        CONTROLLER_BUTTON_DPAD_LEFT, CONTROLLER_BUTTON_DPAD_RIGHT
    };
    out.cameraUp = (state.buttons & dpadButtons[0]) &&
        !(previousButtons & dpadButtons[0]);
    out.cameraDown = (state.buttons & dpadButtons[1]) &&
        !(previousButtons & dpadButtons[1]);
    out.cameraLeft = (state.buttons & dpadButtons[2]) &&
        !(previousButtons & dpadButtons[2]);
    out.cameraRight = (state.buttons & dpadButtons[3]) &&
        !(previousButtons & dpadButtons[3]);

    out.yToggle = (state.buttons & CONTROLLER_BUTTON_Y) &&
        !(previousButtons & CONTROLLER_BUTTON_Y);
    out.xHeld = (state.buttons & CONTROLLER_BUTTON_X) != 0;
    out.guidePressed = (state.buttons & CONTROLLER_BUTTON_GUIDE) &&
        !(previousButtons & CONTROLLER_BUTTON_GUIDE);
    const bool bothSticks =
        (state.buttons & CONTROLLER_BUTTON_LEFT_STICK) &&
        (state.buttons & CONTROLLER_BUTTON_RIGHT_STICK);
    const bool wasBothSticks =
        (previousButtons & CONTROLLER_BUTTON_LEFT_STICK) &&
        (previousButtons & CONTROLLER_BUTTON_RIGHT_STICK);
    out.tunerToggle = bothSticks && !wasBothSticks;

    previousButtons = state.buttons;
}

#if defined(FNAF_MACOS)

static SDL_Gamepad* s_gamepad = 0;
static SDL_JoystickID s_gamepadId = -1;

static bool KeyDown(const bool* keys, SDL_Scancode key)
{
    return keys[key];
}

static float AxisFromSDL(Sint16 value)
{
    if (value < 0) return (float)value / 32768.0f;
    return (float)value / 32767.0f;
}

static void SetKeyboardAxis(const bool* keys, SDL_Scancode negative,
                            SDL_Scancode positive, float& axis)
{
    if (KeyDown(keys, negative)) axis = -1.0f;
    else if (KeyDown(keys, positive)) axis = 1.0f;
}

static void AddKeyboardButton(const bool* keys, SDL_Scancode key,
                              unsigned int button, unsigned int& buttons)
{
    if (KeyDown(keys, key)) buttons |= button;
}

static SDL_Gamepad* FindConnectedGamepad(SDL_JoystickID* ids, int count)
{
    bool cachedGamepadConnected = false;
    for (int i = 0; i < count; ++i) {
        if (s_gamepad && s_gamepadId == ids[i]) cachedGamepadConnected = true;
    }

    if (s_gamepad && !cachedGamepadConnected) {
        SDL_CloseGamepad(s_gamepad);
        s_gamepad = 0;
        s_gamepadId = -1;
    }
    if (!s_gamepad && count > 0) {
        s_gamepad = SDL_OpenGamepad(ids[0]);
        if (s_gamepad) s_gamepadId = ids[0];
    }
    return s_gamepad;
}

void UpdateInput(GameInput& out)
{
    SDL_PumpEvents();
    int keyCount = 0;
    const bool* keys = SDL_GetKeyboardState(&keyCount);
    if (!keys || keyCount <= SDL_SCANCODE_RCTRL) {
        ControllerSnapshot disconnected;
        UpdateInputFromSnapshot(out, disconnected);
        return;
    }

    ControllerSnapshot state;
    state.connected = true;

    int gamepadCount = 0;
    SDL_JoystickID* gamepadIds = SDL_GetGamepads(&gamepadCount);
    SDL_Gamepad* gamepad = FindConnectedGamepad(gamepadIds, gamepadCount);
    if (gamepad) {
        state.leftX = AxisFromSDL(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX));
        state.leftY = -AxisFromSDL(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY));
        state.rightX = AxisFromSDL(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX));
        state.rightY = -AxisFromSDL(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY));
        Sint16 leftTrigger = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
        Sint16 rightTrigger = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
        if (leftTrigger > 0) state.leftTrigger = (float)leftTrigger / 32767.0f;
        if (rightTrigger > 0) state.rightTrigger = (float)rightTrigger / 32767.0f;

        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_SOUTH))
            state.buttons |= CONTROLLER_BUTTON_A;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST))
            state.buttons |= CONTROLLER_BUTTON_B;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST))
            state.buttons |= CONTROLLER_BUTTON_X;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_NORTH))
            state.buttons |= CONTROLLER_BUTTON_Y;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_START))
            state.buttons |= CONTROLLER_BUTTON_START;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP))
            state.buttons |= CONTROLLER_BUTTON_DPAD_UP;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN))
            state.buttons |= CONTROLLER_BUTTON_DPAD_DOWN;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT))
            state.buttons |= CONTROLLER_BUTTON_DPAD_LEFT;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT))
            state.buttons |= CONTROLLER_BUTTON_DPAD_RIGHT;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))
            state.buttons |= CONTROLLER_BUTTON_LEFT_SHOULDER;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER))
            state.buttons |= CONTROLLER_BUTTON_RIGHT_SHOULDER;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_STICK))
            state.buttons |= CONTROLLER_BUTTON_LEFT_STICK;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_STICK))
            state.buttons |= CONTROLLER_BUTTON_RIGHT_STICK;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_GUIDE))
            state.buttons |= CONTROLLER_BUTTON_GUIDE;
    }
    SDL_free(gamepadIds);

    SetKeyboardAxis(keys, SDL_SCANCODE_A, SDL_SCANCODE_D, state.leftX);
    SetKeyboardAxis(keys, SDL_SCANCODE_S, SDL_SCANCODE_W, state.leftY);
    SetKeyboardAxis(keys, SDL_SCANCODE_J, SDL_SCANCODE_L, state.rightX);
    SetKeyboardAxis(keys, SDL_SCANCODE_K, SDL_SCANCODE_I, state.rightY);
    if (KeyDown(keys, SDL_SCANCODE_LEFT)) state.buttons |= CONTROLLER_BUTTON_DPAD_LEFT;
    if (KeyDown(keys, SDL_SCANCODE_RIGHT)) state.buttons |= CONTROLLER_BUTTON_DPAD_RIGHT;
    if (KeyDown(keys, SDL_SCANCODE_UP)) state.buttons |= CONTROLLER_BUTTON_DPAD_UP;
    if (KeyDown(keys, SDL_SCANCODE_DOWN)) state.buttons |= CONTROLLER_BUTTON_DPAD_DOWN;
    AddKeyboardButton(keys, SDL_SCANCODE_SPACE, CONTROLLER_BUTTON_A, state.buttons);
    AddKeyboardButton(keys, SDL_SCANCODE_BACKSPACE, CONTROLLER_BUTTON_B, state.buttons);
    AddKeyboardButton(keys, SDL_SCANCODE_F, CONTROLLER_BUTTON_X, state.buttons);
    AddKeyboardButton(keys, SDL_SCANCODE_R, CONTROLLER_BUTTON_Y, state.buttons);
    AddKeyboardButton(keys, SDL_SCANCODE_RETURN, CONTROLLER_BUTTON_START, state.buttons);
    AddKeyboardButton(keys, SDL_SCANCODE_Q, CONTROLLER_BUTTON_LEFT_SHOULDER, state.buttons);
    AddKeyboardButton(keys, SDL_SCANCODE_E, CONTROLLER_BUTTON_RIGHT_SHOULDER, state.buttons);
    AddKeyboardButton(keys, SDL_SCANCODE_LCTRL, CONTROLLER_BUTTON_LEFT_STICK, state.buttons);
    AddKeyboardButton(keys, SDL_SCANCODE_RCTRL, CONTROLLER_BUTTON_RIGHT_STICK, state.buttons);
    if (KeyDown(keys, SDL_SCANCODE_1)) state.leftTrigger = 1.0f;
    if (KeyDown(keys, SDL_SCANCODE_2)) state.rightTrigger = 1.0f;

    UpdateInputFromSnapshot(out, state);
}

void ShutdownInput()
{
    if (s_gamepad) {
        SDL_CloseGamepad(s_gamepad);
        s_gamepad = 0;
        s_gamepadId = -1;
    }
}

#else

void UpdateInput(GameInput& out)
{
    XINPUT_STATE xinput;
    ZeroMemory(&xinput, sizeof(xinput));
    ControllerSnapshot state;
    if (XInputGetState(0, &xinput) == ERROR_SUCCESS) {
        state.connected = true;
        state.leftX = (float)xinput.Gamepad.sThumbLX / 32767.0f;
        state.leftY = (float)xinput.Gamepad.sThumbLY / 32767.0f;
        state.rightX = (float)xinput.Gamepad.sThumbRX / 32767.0f;
        state.rightY = (float)xinput.Gamepad.sThumbRY / 32767.0f;
        state.leftTrigger = (float)xinput.Gamepad.bLeftTrigger / 255.0f;
        state.rightTrigger = (float)xinput.Gamepad.bRightTrigger / 255.0f;

        const WORD buttons = xinput.Gamepad.wButtons;
        if (buttons & XINPUT_GAMEPAD_A) state.buttons |= CONTROLLER_BUTTON_A;
        if (buttons & XINPUT_GAMEPAD_B) state.buttons |= CONTROLLER_BUTTON_B;
        if (buttons & XINPUT_GAMEPAD_X) state.buttons |= CONTROLLER_BUTTON_X;
        if (buttons & XINPUT_GAMEPAD_Y) state.buttons |= CONTROLLER_BUTTON_Y;
        if (buttons & XINPUT_GAMEPAD_START) state.buttons |= CONTROLLER_BUTTON_START;
        if (buttons & XINPUT_GAMEPAD_DPAD_UP) state.buttons |= CONTROLLER_BUTTON_DPAD_UP;
        if (buttons & XINPUT_GAMEPAD_DPAD_DOWN) state.buttons |= CONTROLLER_BUTTON_DPAD_DOWN;
        if (buttons & XINPUT_GAMEPAD_DPAD_LEFT) state.buttons |= CONTROLLER_BUTTON_DPAD_LEFT;
        if (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) state.buttons |= CONTROLLER_BUTTON_DPAD_RIGHT;
        if (buttons & XINPUT_GAMEPAD_LEFT_SHOULDER)
            state.buttons |= CONTROLLER_BUTTON_LEFT_SHOULDER;
        if (buttons & XINPUT_GAMEPAD_RIGHT_SHOULDER)
            state.buttons |= CONTROLLER_BUTTON_RIGHT_SHOULDER;
        if (buttons & XINPUT_GAMEPAD_LEFT_THUMB)
            state.buttons |= CONTROLLER_BUTTON_LEFT_STICK;
        if (buttons & XINPUT_GAMEPAD_RIGHT_THUMB)
            state.buttons |= CONTROLLER_BUTTON_RIGHT_STICK;
        if (buttons & XINPUT_GAMEPAD_BIGBUTTON)
            state.buttons |= CONTROLLER_BUTTON_GUIDE;
    }
    UpdateInputFromSnapshot(out, state);
}

void ShutdownInput()
{
}

#endif

MenuInput PollMenuInputFromGameInput(const GameInput& gi)
{
    MenuInput m;
    if (gi.cameraUp || gi.lookDir < -0.5f) m.up = true;
    if (gi.cameraDown || gi.lookDir > 0.5f) m.down = true;
    if (gi.cameraLeft) m.left = true;
    if (gi.cameraRight) m.right = true;
    if (gi.cameraToggle) m.confirm = true;
    if (gi.back) m.back = true;
    if (gi.pause) m.confirm = true;
    return m;
}

} // namespace fnaf
