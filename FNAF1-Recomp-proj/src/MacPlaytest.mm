#import <AppKit/AppKit.h>
#import <SDL3/SDL.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "MacPlaytest.h"
#include "MacMetalContext.h"
#include "Game.h"
#include "InputSystem.h"

extern "C" void* objc_autoreleasePoolPush(void);
extern "C" void objc_autoreleasePoolPop(void*);

void MacFramePool()
{
    static void* pool = 0;
    if (pool) objc_autoreleasePoolPop(pool);
    pool = objc_autoreleasePoolPush();
}

void MacPaceFrame()
{
    const Uint64 frameNs = SDL_NS_PER_SECOND / 60;
    static Uint64 deadline = 0;
    const Uint64 now = SDL_GetTicksNS();
    // Run late frames back to back, but give up on a gap over 1/4 s (a dialog,
    // a suspended process): the game must not fast-forward through it.
    if (!deadline || now > deadline + SDL_NS_PER_SECOND / 4) deadline = now;
    deadline += frameNs;
    if (deadline > now) SDL_DelayPrecise(deadline - now);
}

void MacPreventAppNap()
{
    static id<NSObject> activity = nil;
    if (activity) return;
    activity = [[NSProcessInfo processInfo]
        beginActivityWithOptions:NSActivityUserInitiatedAllowingIdleSystemSleep |
                                 NSActivityLatencyCritical
                          reason:@"real-time game clock"];
}

// ------------------------------------------------------------------ playtest

namespace {

bool g_active = false;
Uint64 g_start = 0;
float g_peak = 0.0f;
double g_squares = 0.0;
unsigned long long g_samples = 0, g_clipped = 0;
SDL_Mutex* g_audioLock = 0;

double Seconds() { return (double)(SDL_GetTicksNS() - g_start) / 1e9; }

// Measures what actually reaches the output device.
void SDLCALL Postmix(void*, const SDL_AudioSpec*, float* buffer, int bytes)
{
    const int count = bytes / (int)sizeof(float);
    SDL_LockMutex(g_audioLock);
    for (int i = 0; i < count; ++i) {
        const float v = std::fabs(buffer[i]);
        if (v > g_peak) g_peak = v;
        if (v > 1.0f) ++g_clipped;
        g_squares += (double)v * v;
    }
    g_samples += (unsigned long long)count;
    SDL_UnlockMutex(g_audioLock);
}

const char* StateName(fnaf::GameState state)
{
    switch (state) {
        case fnaf::GAME_STATE_MENU: return "MENU";
        case fnaf::GAME_STATE_DISCLAIMER: return "DISCLAIMER";
        case fnaf::GAME_STATE_INTRO_AD: return "NEWSPAPER";
        case fnaf::GAME_STATE_NIGHT_START: return "NIGHT_CARD";
        case fnaf::GAME_STATE_PLAYING: return "PLAYING";
        case fnaf::GAME_STATE_POWER_OUT: return "POWER_OUT";
        case fnaf::GAME_STATE_JUMPSCARE: return "JUMPSCARE";
        case fnaf::GAME_STATE_NIGHT_COMPLETE: return "SIX_AM";
        case fnaf::GAME_STATE_GAME_OVER: return "GAME_OVER";
        case fnaf::GAME_STATE_CUSTOMIZE: return "CUSTOMIZE";
        default: return "OTHER";
    }
}

void Capture(const char* tag)
{
    const char* dir = std::getenv("FNAF_FRAMES");
    if (!dir) return;
    static int number = 0;
    char path[1024];
    std::snprintf(path, sizeof(path), "%s/%04d_%s.png", dir, number++, tag);
    MacMetalRequestCapture(path);
}

// FNAF_KEYTEST=1: send real Cocoa key events through the app's own event
// queue and log what the game's input layer makes of each one. Nothing is
// passed on to the game.
bool g_keyTestDone = false;

struct TestKey { const char* name; unsigned short code; unsigned long flag; };

const TestKey kKeys[] = {
    {"A", 0, 0}, {"D", 2, 0}, {"W", 13, 0}, {"S", 1, 0}, {"J", 38, 0},
    {"L", 37, 0}, {"I", 34, 0}, {"K", 40, 0}, {"Left", 123, 0},
    {"Right", 124, 0}, {"Up", 126, 0}, {"Down", 125, 0}, {"Space", 49, 0},
    {"Backspace", 51, 0}, {"F", 3, 0}, {"R", 15, 0}, {"Return", 36, 0},
    {"Q", 12, 0}, {"E", 14, 0}, {"1", 18, 0}, {"2", 19, 0},
    {"LeftCtrl", 59, NSEventModifierFlagControl | 0x1},
    {"RightCtrl", 62, NSEventModifierFlagControl | 0x2000},
    {"Escape", 53, 0},
};

void PostKey(const TestKey& key, bool down)
{
    NSWindow* window = [[NSApp windows] firstObject];
    NSEventType type = key.flag ? NSEventTypeFlagsChanged
                                : (down ? NSEventTypeKeyDown : NSEventTypeKeyUp);
    NSString* chars = @"";
    NSEvent* event = [NSEvent keyEventWithType:type
                                      location:NSZeroPoint
                                 modifierFlags:(down ? key.flag : 0)
                                     timestamp:[[NSProcessInfo processInfo] systemUptime]
                                  windowNumber:[window windowNumber]
                                       context:nil
                                    characters:chars
                   charactersIgnoringModifiers:chars
                                     isARepeat:NO
                                       keyCode:key.code];
    [NSApp postEvent:event atStart:NO];
}

void Note(char* seen, size_t size, bool on, const char* what)
{
    if (on && !std::strstr(seen, what))
        std::strncat(seen, what, size - std::strlen(seen) - 1);
}

void RunKeyTest(const fnaf::GameInput& in, int frame)
{
    const int count = (int)(sizeof(kKeys) / sizeof(kKeys[0]));
    const int step = 16, first = 60;
    if (frame < first - step) return;
    const int index = (frame - first + step) / step - 1;
    const int phase = (frame - first + step) % step;
    if (frame < first) return;
    if (index >= count) { g_keyTestDone = true; return; }
    static char seen[256];
    // Key events only reach a focused window. The test never takes focus
    // itself: click the game window, or lines read "window not focused".
    if (phase == 0) seen[0] = 0;
    if (phase == 4) PostKey(kKeys[index], true);
    Note(seen, sizeof(seen), in.lookDir < -0.5f, " lookLeft");   Note(seen, sizeof(seen), in.lookDir > 0.5f, " lookRight");
    Note(seen, sizeof(seen), in.lookDirY < -0.5f, " lookDown");  Note(seen, sizeof(seen), in.lookDirY > 0.5f, " lookUp");
    Note(seen, sizeof(seen), in.aimX < -0.5f, " aimLeft");       Note(seen, sizeof(seen), in.aimX > 0.5f, " aimRight");
    Note(seen, sizeof(seen), in.aimY < -0.5f, " aimDown");       Note(seen, sizeof(seen), in.aimY > 0.5f, " aimUp");
    Note(seen, sizeof(seen), in.cameraUp, " camUp");             Note(seen, sizeof(seen), in.cameraDown, " camDown");
    Note(seen, sizeof(seen), in.cameraLeft, " camLeft");         Note(seen, sizeof(seen), in.cameraRight, " camRight");
    Note(seen, sizeof(seen), in.cameraToggle, " monitor/confirm"); Note(seen, sizeof(seen), in.back, " back");
    Note(seen, sizeof(seen), in.pause, " start");                Note(seen, sizeof(seen), in.xHeld, " X");
    Note(seen, sizeof(seen), in.yToggle, " Y");
    Note(seen, sizeof(seen), in.leftLightToggle, " leftLight");  Note(seen, sizeof(seen), in.rightLightToggle, " rightLight");
    Note(seen, sizeof(seen), in.leftDoorToggle, " leftDoor");    Note(seen, sizeof(seen), in.rightDoorToggle, " rightDoor");
    Note(seen, sizeof(seen), in.tunerToggle, " tuner");
    if (phase == 9) PostKey(kKeys[index], false);
    if (phase == step - 1)
        std::printf("[pt] key %-10s ->%s%s\n", kKeys[index].name,
                    seen[0] ? seen : " nothing",
                    [NSApp isActive] ? "" : " (window not focused)");
}

} // namespace

void MacPlaytestInit(unsigned int audioDevice)
{
    g_active = MacPlaytestFlag("FNAF_PLAYTEST");
    if (!g_active) return;
    std::setvbuf(stdout, NULL, _IOLBF, 0);
    g_start = SDL_GetTicksNS();
    g_audioLock = SDL_CreateMutex();
    if (!audioDevice ||
        !SDL_SetAudioPostmixCallback((SDL_AudioDeviceID)audioDevice, Postmix, 0))
        std::printf("[pt] audio meter unavailable: %s\n", SDL_GetError());
    std::printf("[pt] playtest on, audio driver %s\n",
                SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "none");
}

bool MacPlaytestActive() { return g_active; }

bool MacPlaytestFlag(const char* name)
{
    const char* v = std::getenv(name);
    return v && std::strcmp(v, "1") == 0;
}

const char* MacPlaytestString(const char* name) { return std::getenv(name); }

bool MacPlaytestCustomLevels(fnaf::i32 levels[4])
{
    const char* v = std::getenv("FNAF_CUSTOM");
    int f, b, c, x;
    if (!g_active || !v || std::sscanf(v, "%d,%d,%d,%d", &f, &b, &c, &x) != 4)
        return false;
    levels[0] = f; levels[1] = b; levels[2] = c; levels[3] = x;
    return true;
}

// FNAF_MOUSE="STATE:frame:move|click|shot:x:y;..." posts mouse events (x/y in
// 1280x720) at that frame of that state.
static void RunMouseScript(const char* state, int frame)
{
    const char* script = std::getenv("FNAF_MOUSE");
    while (script && *script) {
        char name[32], action[8];
        int at = 0, x = 0, y = 0;
        if (std::sscanf(script, "%31[^:]:%d:%7[^:]:%d:%d", name, &at, action, &x, &y) != 5)
            break;
        if (at == frame && !std::strcmp(name, state)) {
            int count = 0, w = 1280, h = 720;
            SDL_Window** windows = SDL_GetWindows(&count);
            if (windows && count) SDL_GetWindowSize(windows[0], &w, &h);
            SDL_free(windows);
            SDL_Event event;
            SDL_zero(event);
            if (!std::strcmp(action, "move")) {
                event.type = SDL_EVENT_MOUSE_MOTION;
                event.motion.x = x * w / 1280.0f;
                event.motion.y = y * h / 720.0f;
                SDL_PushEvent(&event);
            } else if (!std::strcmp(action, "click")) {
                event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
                event.button.button = SDL_BUTTON_LEFT;
                event.button.down = true;
                event.button.x = x * w / 1280.0f;
                event.button.y = y * h / 720.0f;
                SDL_PushEvent(&event);
            } else {
                Capture(name);
            }
            std::printf("[pt] mouse %s %d %d in %s frame %d\n", action, x, y, state, frame);
        }
        script = std::strchr(script, ';');
        if (script) ++script;
    }
}

// FNAF_CAMTOUR=1: raise the monitor, then click each camera on the map in turn
// and capture its feed, round after round.
static void RunCameraTour(const fnaf::Game& game, int frame)
{
    static const int kMapX[11] = { 983, 963, 931, 983, 983, 899, 1089, 1089, 857, 1186, 1195 };
    static const int kMapY[11] = { 353, 409, 487, 603, 643, 585, 604, 644, 436, 568, 437 };
    if (frame < 120) return;
    if (frame == 120 && !game.GetCameras().IsMonitorUp()) {
        SDL_Event e;
        SDL_zero(e);
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.x = 500; e.motion.y = 400;
        SDL_PushEvent(&e);
    }
    if (frame == 125 && !game.GetCameras().IsMonitorUp()) {
        SDL_Event e;
        SDL_zero(e);
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.x = 500; e.motion.y = 700;
        SDL_PushEvent(&e);
    }
    const int step = (frame - 180) / 70, at = (frame - 180) % 70;
    if (frame < 180) return;
    const int cam = step % 11;
    int w = 1280, h = 720, count = 0;
    SDL_Window** windows = SDL_GetWindows(&count);
    if (windows && count) SDL_GetWindowSize(windows[0], &w, &h);
    SDL_free(windows);
    if (at == 0) {
        SDL_Event e;
        SDL_zero(e);
        e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.down = true;
        e.button.x = kMapX[cam] * w / 1280.0f;
        e.button.y = kMapY[cam] * h / 720.0f;
        SDL_PushEvent(&e);
    } else if (at == 40) {
        char tag[32];
        std::snprintf(tag, sizeof(tag), "cam%02d_r%d_%s", cam, step / 11,
                      (int)game.GetCameras().GetCurrentCamera() == cam ? "ok" : "WRONG");
        Capture(tag);
    }
}

void MacPlaytestInput(fnaf::GameInput& input, fnaf::GameState state,
                      const fnaf::Game& game, const fnaf::i32* custLevels,
                      fnaf::i32 custSel)
{
    if (!g_active) return;
    const fnaf::GameInput real = input;
    input = fnaf::GameInput();
    static fnaf::GameState last = fnaf::GAME_STATE_DISCLAIMER;
    static int frame = 0;
    if (state != last) { frame = 0; last = state; }
    ++frame;
    if (MacPlaytestFlag("FNAF_KEYTEST")) { RunKeyTest(real, frame); return; }
    RunMouseScript(StateName(state), frame);
    // FNAF_PAUSE=<frame>: press P at that frame of PLAYING, again 300 frames later
    if (state == fnaf::GAME_STATE_PLAYING && std::getenv("FNAF_PAUSE")) {
        const int at = std::atoi(std::getenv("FNAF_PAUSE"));
        if (frame == at || frame == at + 300) {
            SDL_Event event;
            SDL_zero(event);
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.scancode = SDL_SCANCODE_P;
            event.key.down = true;
            SDL_PushEvent(&event);
        }
        if (frame == at + 150) Capture("paused");
    }
    // FNAF_ESC=<state name>: press Escape 2.5 s into that state
    const char* esc = std::getenv("FNAF_ESC");
    if (esc && frame == 150 && !std::strcmp(esc, StateName(state))) {
        SDL_Event event;
        SDL_zero(event);
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.scancode = SDL_SCANCODE_ESCAPE;
        event.key.down = true;
        SDL_PushEvent(&event);
        std::printf("[pt] escape sent in %s\n", esc);
    }

    if (state == fnaf::GAME_STATE_DISCLAIMER) {
        input.cameraToggle = frame == 90;
    } else if (state == fnaf::GAME_STATE_MENU) {
        // FNAF_MENU = continue | sixth | custom (default: New Game).
        // FNAF_MENU_RETURN=1 confirms with Return instead of Space.
        const char* want = std::getenv("FNAF_MENU");
        int downs = 0;
        if (want && !std::strcmp(want, "continue")) downs = 1;
        if (want && !std::strcmp(want, "sixth")) downs = 2;
        if (want && !std::strcmp(want, "custom")) downs = 3;
        input.cameraDown = frame >= 120 && frame % 10 == 0 &&
                           (frame - 120) / 10 < downs;
        if (frame == 175) Capture("title");
        if (frame == 590) Capture("title_late");
        if (MacPlaytestFlag("FNAF_MENU_RETURN")) input.pause = frame == 180;
        else input.cameraToggle = frame == 180;
    } else if (state == fnaf::GAME_STATE_CUSTOMIZE) {
        fnaf::i32 want[4];
        if (frame < 90 || frame % 4 || !MacPlaytestCustomLevels(want)) return;
        if (custLevels[custSel] < want[custSel]) input.cameraRight = true;
        else if (custLevels[custSel] > want[custSel]) input.cameraLeft = true;
        else if (std::memcmp(want, custLevels, sizeof(want))) input.cameraDown = true;
        else input.cameraToggle = true;
    } else if (state == fnaf::GAME_STATE_PLAYING &&
               MacPlaytestFlag("FNAF_CAMTOUR")) {
        RunCameraTour(game, frame);
    } else if (state == fnaf::GAME_STATE_PLAYING &&
               MacPlaytestFlag("FNAF_HOLD_CAM")) {
        // raise the monitor and stay on Pirate Cove
        input.cameraToggle = frame == 60 || frame == 180;
        input.cameraDown = frame == 120 || frame == 140;
    } else if (state == fnaf::GAME_STATE_PLAYING &&
               !MacPlaytestFlag("FNAF_IDLE")) {
        // A 12 s tour of every control.
        const int t = frame % 720;
        const bool up = game.GetCameras().IsMonitorUp();
        if (t == 60 || t == 90)   input.leftLightToggle = true;
        if (t == 120 || t == 150) input.rightLightToggle = true;
        if (t == 180 || t == 240) input.leftDoorToggle = true;
        if (t == 270 || t == 330) input.rightDoorToggle = true;
        if (t == 390 && !up) input.cameraToggle = true;
        if (t > 420 && t < 660 && up) {
            if (t % 20 == 0) input.cameraDown = true;
            if (t % 20 == 10) input.cameraToggle = true;
        }
        if (t == 690 && up) input.back = true;
    }
}

float MacPlaytestTimescale(const fnaf::Game& game)
{
    if (!g_active) return 1.0f;
    const char* scale = std::getenv("FNAF_TIMESCALE");
    if (!scale) return 1.0f;
    const char* after = std::getenv("FNAF_TIMESCALE_AFTER");
    const long long ticks = (long long)game.GetTimer().GetTickCounter();
    if (ticks < (long long)((after ? std::atof(after) : 60.0) * 60.0)) return 1.0f;
    return (float)std::atof(scale);
}

bool MacPlaytestObserve(fnaf::GameState state, const fnaf::Game& game)
{
    if (!g_active) return true;
    if (g_keyTestDone) return false;
    // FNAF_MINIMIZE=1: minimize the window as the night starts.
    static int playingFrames = 0;
    if (state == fnaf::GAME_STATE_PLAYING && ++playingFrames == 60 &&
        MacPlaytestFlag("FNAF_MINIMIZE") && MacPlaytestFlag("FNAF_VISIBLE")) {
        int count = 0;
        SDL_Window** windows = SDL_GetWindows(&count);
        if (windows && count) SDL_MinimizeWindow(windows[0]);
        SDL_free(windows);
        std::printf("[pt] window minimized\n");
    }
    static fnaf::GameState last = fnaf::GAME_STATE_DISCLAIMER;
    static int hour = 0, stateFrames = 0, frames = 0;
    static bool played = false, fast = false;
    static double meterAt = 0.0;

    const long long ticks = (long long)game.GetTimer().GetTickCounter();
    if (std::getenv("FNAF_MOUSE") && state == fnaf::GAME_STATE_PLAYING) {
        static int shown = -1;
        const int now = (game.GetCameras().IsMonitorUp() ? 1 : 0) |
            (game.GetDoors().IsDoorClosed(fnaf::DOOR_LEFT) ? 2 : 0) |
            (game.GetDoors().IsDoorClosed(fnaf::DOOR_RIGHT) ? 4 : 0) |
            (game.GetDoors().IsLightOn(fnaf::DOOR_LEFT) ? 8 : 0) |
            (game.GetDoors().IsLightOn(fnaf::DOOR_RIGHT) ? 16 : 0) |
            ((int)game.GetCameras().GetCurrentCamera() << 5);
        if (now != shown) {
            shown = now;
            std::printf("[pt] t=%lld monitor=%d cam=%d doorL=%d doorR=%d lightL=%d lightR=%d\n",
                        ticks, now & 1, now >> 5, (now >> 1) & 1, (now >> 2) & 1,
                        (now >> 3) & 1, (now >> 4) & 1);
        }
    }
    if (state != last) {
        std::printf("[pt] %8.2f state %s -> %s night=%d ticks=%lld\n", Seconds(),
                    StateName(last), StateName(state), (int)game.GetCurrentNight(), ticks);
        last = state;
        stateFrames = 0;
        if (state == fnaf::GAME_STATE_PLAYING) { played = true; hour = 0; fast = false; }
    }
    ++stateFrames;
    ++frames;

    if (state == fnaf::GAME_STATE_PLAYING || state == fnaf::GAME_STATE_POWER_OUT) {
        const int h = (int)game.GetTimer().GetHour();
        if (h != hour) {
            hour = h;
            std::printf("[pt] %8.2f hour %d night=%d ticks=%lld AI f=%d b=%d c=%d x=%d\n",
                        Seconds(), h, (int)game.GetCurrentNight(), ticks,
                        (int)game.GetAI().GetAILevel(fnaf::ANIM_FREDDY),
                        (int)game.GetAI().GetAILevel(fnaf::ANIM_BONNIE),
                        (int)game.GetAI().GetAILevel(fnaf::ANIM_CHICA),
                        (int)game.GetAI().GetAILevel(fnaf::ANIM_FOXY));
        }
        if (!fast && MacPlaytestTimescale(game) != 1.0f) {
            fast = true;
            std::printf("[pt] %8.2f timescale %.1fx from ticks=%lld\n", Seconds(),
                        MacPlaytestTimescale(game), ticks);
        }
    }

    // FNAF_LOG_MOVES=1: every room change, to compare random sequences
    if (state == fnaf::GAME_STATE_PLAYING && MacPlaytestFlag("FNAF_LOG_MOVES")) {
        static int room[fnaf::ANIM_COUNT] = { -1, -1, -1, -1 };
        for (int i = 0; i < fnaf::ANIM_COUNT; ++i) {
            const int now = (int)game.GetAI().GetAnimatronic((fnaf::AnimatronicId)i).currentRoom;
            if (now != room[i]) {
                std::printf("[pt] move a=%d room=%d ticks=%lld\n", i, now, ticks);
                room[i] = now;
            }
        }
    }

    if (Seconds() - meterAt >= 5.0) {
        const double span = Seconds() - meterAt;
        meterAt = Seconds();
        SDL_LockMutex(g_audioLock);
        const double rms = g_samples ? std::sqrt(g_squares / (double)g_samples) : 0.0;
        std::printf("[pt] %8.2f meter fps=%.1f state=%s ticks=%lld audio peak=%.3f rms=%.4f samples=%llu clipped=%llu\n",
                    Seconds(), frames / span, StateName(state), ticks,
                    g_peak, rms, g_samples, g_clipped);
        g_peak = 0.0f; g_squares = 0.0; g_samples = 0; g_clipped = 0;
        SDL_UnlockMutex(g_audioLock);
        frames = 0;
    }

    const bool scare = state == fnaf::GAME_STATE_JUMPSCARE;
    if ((scare && stateFrames % 4 == 1) || stateFrames == 100 ||
        stateFrames % 1800 == 900)
        Capture(StateName(state));
    else if (std::getenv("FNAF_FRAMES_EVERY") &&
             stateFrames % std::atoi(std::getenv("FNAF_FRAMES_EVERY")) == 0)
        Capture(StateName(state));

    // Back on the title after a night: the run is over.
    if (played && state == fnaf::GAME_STATE_MENU && stateFrames > 120) {
        std::printf("[pt] %8.2f run complete\n", Seconds());
        return false;
    }
    return true;
}
