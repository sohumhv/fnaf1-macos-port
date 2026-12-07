/**
 * SLModule.h: v2.167 — the SL AppModule wrapper.
 *
 * Moved out of include/AppModules.h so every game's adapter lives with
 * its own game (the FNaFWorld / FuryRage / FIS2 modules already did).
 */

#ifndef FNAF_SL_MODULE_H
#define FNAF_SL_MODULE_H

#include "AppModule.h"
#include "SLGame.h"       // v2.65: Sister Location wave 1
#include "SLRender.h"

namespace fnaf {

// ------------------------------------------------------------
//  Sister Location (v2.65: wave 1 live) — boots through the
//  streaming pak loader (its pak is ~1.5 GB).
// ------------------------------------------------------------
// SLGame.h/SLGame.cpp + SLRender.h/SLRender.cpp are NEW FILES:
// add them to the .vcxproj by hand (the project file is user-managed).
class SLModule : public AppModule {
public:
    SLModule() : m_wantsExit(false), m_time(0.0f), m_prevAudioScreen(-2),
                 m_prevScreen(-2), m_prevX(false), m_xHoldT(0.0f) {}

    virtual const char* Name()   const { return "SL"; }
    virtual const char* Title() const { return "SISTER LOCATION"; }
    // v2.134: the flow and the finale are in; the keypad code, the 8-bit
    // Baby platformer, the Baby's Room task and the custom-office art
    // are still open.
    virtual Readiness GetReadiness() const {
        Readiness r = { 9, 10, "keypad, 8-bit, Baby task" };
        return r;
    }
    virtual const char* PakName() const { return "sisterlocation.pak"; }

    virtual bool Load(AppServices& services);
    virtual void Unload() {}
    virtual void Tick(f32 dt);
    virtual void Render();
    virtual bool WantsExit() const { return m_wantsExit; }
    // 1.5 GB pak — streaming is the only option for SL (stage 9).
    virtual bool PrefersStreaming() const { return true; }

private:
    AppServices m_services;
    bool        m_wantsExit;
    SLGame      m_game;
    SLRender    m_render;
    f32         m_time;
    int         m_prevAudioScreen;
    int         m_prevScreen;
    bool        m_prevX;
    f32         m_xHoldT;      // the title X-hold wipe (Warning Delete beat)
};

} // namespace fnaf

#endif // FNAF_SL_MODULE_H
