/**
 * FNaF3Module.h: v2.167 — the FNaF3 AppModule wrapper.
 *
 * Moved out of include/AppModules.h so every game's adapter lives with
 * its own game (the FNaFWorld / FuryRage / FIS2 modules already did).
 */

#ifndef FNAF_FNAF3_MODULE_H
#define FNAF_FNAF3_MODULE_H

#include "AppModule.h"
#include "FNaF3Game.h"
#include "FNaF3Render.h"

namespace fnaf {

// ------------------------------------------------------------
//  FNAF 3 (v2.61 — the night loop lives in FNaF3Game; the module
//  translates the pad, owns the screen ambience and forwards draw)
// ------------------------------------------------------------
class FNaF3Module : public AppModule {
public:
    FNaF3Module() : m_wantsExit(false), m_time(0.0f),
                    m_prevAudioScreen(-2), m_prevX(false) {}

    virtual const char* Name()   const { return "FNAF3"; }
    virtual const char* Title() const { return "FIVE NIGHTS AT FREDDY'S 3"; }
    // v2.134: everything is in except the labeled deviations - the
    // pixel-perfect backdrop collision became the rect kit and the
    // arcade minigame picks are approximations.
    virtual Readiness GetReadiness() const {
        Readiness r = { 9, 10, "rect kit + arcade picks" };
        return r;
    }
    virtual const char* PakName() const { return "fnaf3.pak"; }

    virtual bool Load(AppServices& services);
    virtual void Unload() {}
    virtual void Tick(f32 dt);
    virtual void Render();
    virtual bool WantsExit() const { return m_wantsExit; }
    // v2.92: same math as FNAF2 — the pak grew to 222.6 MB (FNaF3's own
    // 8-bit sounds expanded at pack time) and eager would sit at ~409 MB
    // of the pool with the 186 MB of D3D textures. It fit before at 404;
    // streaming removes the risk entirely at no functional cost.
    virtual bool PrefersStreaming() const { return true; }

private:
    AppServices m_services;
    bool        m_wantsExit;
    f32         m_time;            // anim clock (static bursts)
    int         m_prevAudioScreen; // ambience switching (-2 = none yet)
    bool        m_prevX;           // X button edge (lure / seal)
    FNaF3Game   m_game;
    FNaF3Render m_render;
};

} // namespace fnaf

#endif // FNAF_FNAF3_MODULE_H
