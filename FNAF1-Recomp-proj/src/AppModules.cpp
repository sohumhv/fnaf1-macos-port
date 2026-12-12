/**
 * AppModules.cpp: v2.28 — the FNAF1 stage-1 adapter.
 *
 * v2.167: the per-game module wrappers moved into their own files
 * (src/FNaF2Module.cpp, src/FNaF3Module.cpp, src/FNaF4Module.cpp,
 * src/SLModule.cpp) — the same shape FIS2Module / FNaFWorldModule /
 * FuryRageModule already have — so this file no longer carries every
 * game's code.  The declarations live next to them, in
 * include/FNaF2Module.h ... include/SLModule.h.
 *
 * See include/AppModules.h and docs/ARCHITECTURE.md.
 */

#include "AppModules.h"
#include "AudioSystem.h"    // Play/Stop for the module ambience
#include "Achievements.h"   // v2.62: the FNAF2 add-on id writes
#include "TextRenderer.h"   // stub screens call DrawText (full type needed)
#include "PakLoader.h"      // FindTexture for the module's own draws
#include "SpriteBatch.h"
#include "InputSystem.h"    // GameInput snapshot (office pan / screen switch)
#include "PlatformCompat.h"      // Snprintf — XDK CRT predates C99 snprintf
#include <cstdio>

namespace fnaf {

// ============================================================
//  FNaF1Module — stage 1 adapter.
//  The game itself still lives in main.cpp (state machine,
//  Game/GameRender, audio callbacks, XContent save). This module
//  exists so the core can address "the game" through the contract;
//  stage 2+ moves main.cpp's per-state dispatch behind Tick/Render
//  piece by piece without changing behavior (ARCHITECTURE.md).
// ============================================================

FNaF1Module::FNaF1Module() : m_wantsExit(false) {}

bool FNaF1Module::Load(AppServices& services) {
    // Record the services; the actual fnaf1.pak load stays in main.cpp
    // until stage 2 (it is interleaved with the boot error UI today).
    m_services = services;
    m_wantsExit = false;
    return true;
}

void FNaF1Module::Unload() {
    // Nothing yet — main.cpp owns every asset at stage 1.
}

void FNaF1Module::Tick(f32 /*dt*/) {
    // Stage 1: main.cpp ticks the game directly. Nothing to do here.
}

void FNaF1Module::Render() {
    // Stage 1: main.cpp renders the game directly. Nothing to do here.
}

void FNaF1Module::RequestExit() {
    // Golden-Freddy-style force close will call this instead of exit(0)
    // so the core can shut D3D/XAudio down cleanly (stage 2).
    m_wantsExit = true;
}

} // namespace fnaf
