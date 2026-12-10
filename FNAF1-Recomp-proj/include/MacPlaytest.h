/*
 * MacPlaytest.h: macOS frame pacing and the opt-in unattended playtest.
 * Everything except pacing / pool / App Nap is off unless FNAF_PLAYTEST=1.
 */
#ifndef FNAF_MAC_PLAYTEST_H
#define FNAF_MAC_PLAYTEST_H

#include "Types.h"

namespace fnaf {
class Game;
struct GameInput;
}

// Called once per loop iteration: drains the previous iteration's autorelease
// pool (nothing else does in a plain C++ main loop).
void MacFramePool();
// Sleeps until the next 1/60 s boundary: one loop iteration is one logic tick.
void MacPaceFrame();
// Keeps App Nap from slowing the clock while the window is in the background.
void MacPreventAppNap();

void MacPlaytestInit(unsigned int audioDevice);
bool MacPlaytestActive();
bool MacPlaytestFlag(const char* name);          // env var is "1"
const char* MacPlaytestString(const char* name); // env var or NULL
bool MacPlaytestCustomLevels(fnaf::i32 levels[4]);
// Replaces the real input with the scripted one.
void MacPlaytestInput(fnaf::GameInput& input, fnaf::GameState state,
                      const fnaf::Game& game, const fnaf::i32* custLevels,
                      fnaf::i32 custSel);
// 1.0 for the first FNAF_TIMESCALE_AFTER seconds of a night, then FNAF_TIMESCALE.
float MacPlaytestTimescale(const fnaf::Game& game);
// Logs state / hour changes and asks for frame captures.  Returns false when
// the scripted run is over.
bool MacPlaytestObserve(fnaf::GameState state, const fnaf::Game& game);

#endif
