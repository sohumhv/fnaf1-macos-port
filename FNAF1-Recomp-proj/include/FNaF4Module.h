/**
 * FNaF4Module.h: v2.167 — the FNaF4 AppModule wrapper.
 *
 * Moved out of include/AppModules.h so every game's adapter lives with
 * its own game (the FNaFWorld / FuryRage / FIS2 modules already did).
 */

#ifndef FNAF_FNAF4_MODULE_H
#define FNAF_FNAF4_MODULE_H

#include "AppModule.h"
#include "FNaF4Game.h"
#include "FNaF4Render.h"

namespace fnaf {

// ------------------------------------------------------------
//  FNAF 4 (v2.61 — the bedroom night loop lives in FNaF4Game).
//  Pad map (NO cursor): D-pad walks (left door / center / closet /
//  right door; up = to bed, down/B = out); A (hold) = flashlight
//  peek; X (hold) = shut the door; listening = stand at a door
//  holding nothing. The 373 MB pak streams (PrefersStreaming).
// ------------------------------------------------------------
class FNaF4Module : public AppModule {
public:
    FNaF4Module() : m_wantsExit(false), m_time(0.0f), m_pan(138.0f),
                    m_prevAudioScreen(-2) {}

    virtual const char* Name()   const { return "FNAF4"; }
    virtual const char* Title() const { return "FIVE NIGHTS AT FREDDY'S 4"; }
    // v2.134: the flow, the extras and the house cutscenes are in; the
    // dialogue letters did not survive the dump (the talk box renders
    // without text) and the cutscene scripts are a timed walk.
    virtual Readiness GetReadiness() const {
        Readiness r = { 9, 10, "no talk-box text" };
        return r;
    }
    virtual const char* PakName() const { return "fnaf4.pak"; }

    virtual bool Load(AppServices& services);
    virtual void Unload() {}
    virtual void Tick(f32 dt);
    virtual void Render();
    virtual bool WantsExit() const { return m_wantsExit; }
    // 373 MB pak + 1281 eager textures = over the 512 MB UMA pool (real-HW
    // console crash) — the streaming loader is mandatory for FNAF4.
    virtual bool PrefersStreaming() const { return true; }

private:
    AppServices m_services;
    bool        m_wantsExit;
    f32         m_time;            // anim clock
    f32         m_pan;             // bedroom pan 0..276 (1300-wide world)
    int         m_prevAudioScreen; // ambience switching (-2 = none yet)
    FNaF4Game   m_game;
    FNaF4Render m_render;
};

} // namespace fnaf

#endif // FNAF_FNAF4_MODULE_H
