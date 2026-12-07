/**
 * FNaF2Module.h: v2.167 — the FNaF2 AppModule wrapper.
 *
 * Moved out of include/AppModules.h so every game's adapter lives with
 * its own game (the FNaFWorld / FuryRage / FIS2 modules already did).
 */

#ifndef FNAF_FNAF2_MODULE_H
#define FNAF_FNAF2_MODULE_H

#include "AppModule.h"
#include "FNaF2Game.h"
#include "FNaF2Render.h"

namespace fnaf {

// ------------------------------------------------------------
//  FNAF 2 (placeholder — v2.30 renders its TITLE screen from the
//  dump; everything below the title is still stubbed).
//  Dump: build/Dumps/Five Nights at Freddys 2, frame 1 "title"
//  1024x768. Coordinates map to the 720p screen as a pillarbox:
//  scale 0.9375, centered (160 px bars).
// ------------------------------------------------------------
class FNaF2Module : public AppModule {
public:
    FNaF2Module() : m_wantsExit(false), m_time(0.0f), m_xHoldT(0.0f),
                    m_prevLB(false), m_prevRB(false) {}

    virtual const char* Name()   const { return "FNAF2"; }
    virtual const char* Title() const { return "FIVE NIGHTS AT FREDDY'S 2"; }
    // v2.143: the flow, the endings, the 8-bit chain, the cam-glitch wave
    // (the Puppet flash) and the exact kill windows are in. The dump has
    // NO office sprite for Mangle (Active 20 is cam-only per group 372),
    // so the old "office crawl stub" was a non-item. Still open: the
    // add-on achievements' one-time .xlast job and the You Tried
    // save-seeded tracker (the registry's open items).
    virtual Readiness GetReadiness() const {
        Readiness r = { 9, 10, "add-on .xlast + You Tried seed" };
        return r;
    }
    virtual const char* PakName() const { return "fnaf2.pak"; }

    virtual bool Load(AppServices& services);
    virtual void Unload() {}
    virtual void Tick(f32 dt);
    virtual void Render();
    virtual bool WantsExit() const { return m_wantsExit; }
    // v2.92: the pak grew past the eager ceiling. 804 DXT textures (208 MB
    // of D3D) plus a 245.8 MB resident pak blob = ~454 MB of the 512 MB UMA
    // pool — the old 241.8 MB pak fit, the v2 pak (the 8-bit sounds were
    // expanded to 16-bit at pack time) tipped it over and FNAF2 died with
    // std::bad_alloc at module load on the console. Streaming drops the
    // resident blob: only the tables stay resident (~38 KB), blobs are read
    // on first FindTexture/FindSound — the same pattern FNAF4/SL already run.
    virtual bool PrefersStreaming() const { return true; }

private:
    AppServices m_services;
    bool        m_wantsExit;
    f32         m_time;        // seconds since activation (drives static/glitch)
    f32         m_lastSwitchT; // camera-switch blip timer (monitor static)
    int         m_prevAudioScreen; // v2.32: ambience switching (-1 none)
    i32         m_sceneValue;  // v2.59: dump "Active 16" scene value (0 = keep)
    i32         m_lastSceneValue;
    f32         m_xHoldT;      // v2.62: the title X-hold save wipe
    bool        m_prevLB;      // v2.62: LB edge for the customize mode cycle
    bool        m_prevRB;
    FNaF2Game   m_game;        // v2.31: the dump-mirrored game state
    FNaF2Render m_render;      // v2.31: the per-game renderer (no GameRender)
};

} // namespace fnaf

#endif // FNAF_FNAF2_MODULE_H
