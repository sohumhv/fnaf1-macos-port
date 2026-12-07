/**
 * AppModules.h: v2.28/2.29 — the game modules on the AppModule contract.
 *
 *   FNaF1Module — FNAF 1. Stage 1: the game still runs directly from
 *     main.cpp (its state machine, Game/GameRender, sounds and save are
 *     all live there); this module records the contract and migrates
 *     piece by piece (docs/ARCHITECTURE.md, "Migration").
 *   FNaF2Module / FNaF3Module / FNaF4Module / SLModule — each game has
 *     its OWN adapter header + source now (v2.167): FNaF2Module.h,
 *     FNaF3Module.h, FNaF4Module.h, SLModule.h.
 *   FNaFWorldModule / FuryRageModule / FIS2Module — already their own.
 *
 * Activation: AppRegistry (src/AppRegistry.cpp). FNAF1 has priority;
 * a boot selector comes later (ARCHITECTURE.md, stage 5).
 */

#ifndef FNAF_APP_MODULES_H
#define FNAF_APP_MODULES_H

#include "AppModule.h"
#include "FNaF2Module.h"        // v2.167: the per-game adapters
#include "FNaF3Module.h"
#include "FNaF4Module.h"
#include "SLModule.h"
#include "FNaFWorldModule.h"   // v2.90: FNAF World (own pak/game/render)
#include "FuryRageModule.h"     // v2.108: Fury's Rage (own pak/game/render)
#include "FIS2Module.h"         // v2.108: Freddy in Space 2 (own pak/game/render)

namespace fnaf {

// ------------------------------------------------------------
//  FNAF 1 (active)
// ------------------------------------------------------------
class FNaF1Module : public AppModule {
public:
    FNaF1Module();

    virtual const char* Name()   const { return "FNAF1"; }
    virtual const char* Title() const { return "FIVE NIGHTS AT FREDDY'S"; }
    // v2.134: the parts are the game's own: the night flow, the custom
    // night (frame 12), the saves and the official achievements - all in.
    virtual Readiness GetReadiness() const {
        Readiness r = { 10, 10, 0 };
        return r;
    }
    virtual const char* PakName() const { return "fnaf1.pak"; }

    virtual bool Load(AppServices& services);
    virtual void Unload();
    virtual void Tick(f32 dt);
    virtual void Render();
    virtual bool WantsExit() const { return m_wantsExit; }

    // Stage-2 migration hooks (main.cpp will start routing through these;
    // kept out of the AppModule interface on purpose — per-game extras):
    void RequestExit();                    // replaces the raw exit(0) calls

private:
    AppServices m_services;
    bool        m_wantsExit;
};

} // namespace fnaf

#endif // FNAF_APP_MODULES_H
