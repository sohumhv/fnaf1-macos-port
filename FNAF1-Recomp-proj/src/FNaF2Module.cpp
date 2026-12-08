/**
 * FNaF2Module.cpp: v2.167 — the FNaF2 AppModule wrapper.
 *
 * Moved out of src/AppModules.cpp so every game's adapter lives with its
 * own game (the FNaFWorld / FuryRage / FIS2 modules already did).
 */

#include "AudioSystem.h"    // Play/Stop for the module ambience
#include "Achievements.h"   // v2.62: the FNAF2 add-on id writes
#include "TextRenderer.h"   // the stub screens call DrawText
#include "PakLoader.h"      // FindTexture for the module's own draws
#include "SpriteBatch.h"
#include "InputSystem.h"    // the pad snapshot (office pan / screen switch)
#include "XdkCompat.h"      // Snprintf — the XDK CRT predates C99 snprintf
#include <cstdio>
#include "FNaF2Module.h"

namespace fnaf {

// ============================================================
//  FNaF2Module — v2.31: game state lives in FNaF2Game, ALL drawing
//  lives in FNaF2Render (see include/FNaF2Render.h). The module only
//  translates the pad, ticks the game and forwards to the renderer.
// ============================================================

// v2.59: audio trampolines for FNaF2Game's hooks (dump channels 1..31 map
// onto the AudioSystem's generic 0..31 mixer; volumes are Clickteam 0..100).
static AudioSystem* s_fn2Audio = 0;
static PakLoader*   s_fn2Pak   = 0;
static void FNaF2SfxPlay(const char* name, bool loop, i32 channel, i32 volume) {
    if (!s_fn2Audio || !s_fn2Pak || !name) return;
    s_fn2Audio->SetChannelVolume(channel, CFVolumeToDb(volume));
    s_fn2Audio->PlayOnChannel(s_fn2Pak, name, loop, channel);
}
static void FNaF2SfxStop(const char* name) {
    if (s_fn2Audio && name) s_fn2Audio->Stop(name);
}
static void FNaF2ChVol(i32 channel, i32 volume) {
    if (s_fn2Audio) s_fn2Audio->SetChannelVolume(channel, CFVolumeToDb(volume));
}
// v2.62: the add-on achievement trampoline (the core's Achievements owner)
static Achievements* s_fn2Ach = 0;
static void FNaF2AchUnlock(i32 slot) {
    if (s_fn2Ach) s_fn2Ach->UnlockFnaf2(slot);
}

bool FNaF2Module::Load(AppServices& services) {
    m_services = services;
    m_wantsExit = false;
    m_time = 0.0f;
    m_lastSwitchT = -1.0f;
    m_prevAudioScreen = -1;
    m_render.Init(services.pak, services.batch, services.text);
    m_sceneValue = 0;
    m_lastSceneValue = 0;
    m_xHoldT = 0.0f;
    m_prevRB = false;
    // v2.62: the game speaks in dump channels through these hooks; the module
    // owns the AudioSystem wiring (PlayOnChannel + CFVolume dB conversion).
    s_fn2Audio = services.audio;
    s_fn2Pak   = services.pak;
    s_fn2Ach   = services.ach;
    m_game.audio.play           = FNaF2SfxPlay;
    m_game.audio.stop           = FNaF2SfxStop;
    m_game.audio.channelVolume  = FNaF2ChVol;
    m_game.audio.unlockAch      = FNaF2AchUnlock;
    m_game.ResetToTitle();
    // v2.62: load the dump's own save ("freddy2") into the session
    // v2.74: the apply runs even WITHOUT a save — the date-based "term"
    // flag must be written into the INI on the very first launch too.
    // v2.76: the dump's boot routing is "cine == 0 -> the DREAM intro
    // (frame 13), else the title". In the ORIGINAL the INI is only written
    // AFTER that intro (the "it's me" screen, frame 14, stores cine = 1),
    // so a save that EXISTS means the intro was already seen and the boot
    // goes to the menu. A save with cine == 0 can only come from a build
    // that had no "it's me" screen at all (the port before v2.74) — treating
    // it as "intro seen" restores the original's observable behaviour and
    // stops the 33 s input-less intro from repeating on every launch.
    Progress::PrimeStorage();
    // v2.80: pull the pre-v2.80 file out of the legacy container first (the
    // per-module container may not exist yet on an old install)
    Progress::MigrateLegacySave("freddy2");
    Progress::GameProgressF2 p2;
    const bool hadSave = Progress::LoadF2(p2);
    if (!hadSave) {
        Progress::FreshF2(p2);            // a fresh install: the intro
                                           // (v2.163: the desk is dressed)
    } else if (p2.cine < 1) {
        p2.cine = 1;                      // an existing save: the menu
    }
    m_game.ApplyProgressF2(p2);
    return true;
}

void FNaF2Module::Tick(f32 dt) {
    m_time += dt;

    // ---- translate the pad into the game's inputs ----
    FNaF2Inputs in;
    in.aPressed     = m_services.input ? m_services.input->cameraToggle : false;
    in.bPressed     = m_services.input ? m_services.input->back         : false;
    // v2.169: the dump's third on-screen button — the "drop button"
    // (objInfo 108, g477/g478) — drops the monitor or the mask.  The dump
    // clicks it with the mouse; the port has no cursor, so the B button
    // takes its place (B is unused in the office).
    in.dropPressed  = m_services.input ? m_services.input->back         : false;
    in.upPressed    = m_services.input ? m_services.input->cameraUp     : false;
    in.downPressed  = m_services.input ? m_services.input->cameraDown   : false;
    in.leftPressed  = m_services.input ? m_services.input->cameraLeft   : false;
    in.rightPressed = m_services.input ? m_services.input->cameraRight  : false;
    in.lightHeld    = m_services.input ? m_services.input->leftShoulderHeld : false; // LB = hold flashlight
    // v2.59: RB = mask, X = music-box wind (cam 11), LT/RT = vent lights
    in.maskHeld        = m_services.input ? m_services.input->rightShoulderHeld : false;
    in.windHeld        = m_services.input ? m_services.input->xHeld : false;
    in.ventLightLHeld  = m_services.input ? (m_services.input->leftDoorAxis  > 0.5f) : false;
    in.ventLightRHeld  = m_services.input ? (m_services.input->rightDoorAxis > 0.5f) : false;
    in.lookDir      = m_services.input ? m_services.input->lookDir      : 0.0f;
    // v2.62: the minigames' held directions (D-pad OR the left stick) and the
    // customize mode-cycle edges
    if (m_services.input) {
        in.mgUp    = m_services.input->cameraUp    || m_services.input->lookDirY >  0.5f;
        in.mgDown  = m_services.input->cameraDown  || m_services.input->lookDirY < -0.5f;
        in.mgLeft  = m_services.input->cameraLeft  || m_services.input->lookDir   < -0.5f;
        in.mgRight = m_services.input->cameraRight || m_services.input->lookDir   >  0.5f;
        const bool rb = m_services.input->rightShoulderHeld;
        in.rbPressed = rb && !m_prevRB;
        m_prevRB = rb;
        const bool lb = m_services.input->leftShoulderHeld;
        in.lbPressed = lb && !m_prevLB;
        m_prevLB = lb;
        in.lookDirY = m_services.input->lookDirY;
    }

    // v2.62: the title X-hold wipes the freddy2 save (the dump's hold-delete)
    if (m_game.GetScreen() == FNaF2Game::SCR_TITLE && m_services.input &&
        m_services.input->xHeld) {
        m_xHoldT += dt;
        if (m_xHoldT >= 5.0f) {
            m_xHoldT = 0.0f;
            Progress::WipeF2();
            Progress::GameProgressF2 p2;
            Progress::ResetF2(p2);
            m_game.ApplyProgressF2(p2);
            printf("FNAF2 SAVE WIPED (X hold)\n");
        }
    } else {
        m_xHoldT = 0.0f;
    }

    const i32 viewingBefore = m_game.GetViewing();
    m_game.Tick(dt, in);
    if (m_game.GetViewing() != viewingBefore)
        m_lastSwitchT = m_time;          // camera-switch interference burst

    // v2.62: the save bridge — the game flips the dirty bit on the dump's
    // write beats (6 AM, endings, errors, the minigame rotation)
    if (m_game.ConsumeSaveDirty()) {
        Progress::GameProgressF2 p2;
        m_game.FillProgressF2(p2);
        if (Progress::SaveF2(p2))
            printf("FNAF2 SAVE: level=%d beatgame=%d beat6=%d\n",
                   p2.level, p2.beatgame ? 1 : 0, p2.beat6 ? 1 : 0);
    }
    // the dump's End application (the rare post-night loader) -> the boot
    if (m_game.ExitRequested()) m_wantsExit = true;

    // v2.59: the dump scene selector runs once per tick; a 0 = "no matching
    // view" keeps the previous image (the dump's own stick-behavior)
    m_lastSceneValue = m_sceneValue;
    m_sceneValue = m_game.ComputeSceneValue();

    // v2.167: the office pan and the night phone call moved into
    // FNaF2Game (they are the game's own state, not the adapter's).

    // v2.32: screen ambience — the title plays static2 + "In The Depths"
    // (the FNAF2 menu song); other screens are silent for now (the office
    // fan/room loops come with the office-audio stage).
    const int scr = (int)m_game.GetScreen();
    if (scr != m_prevAudioScreen && m_services.audio && m_services.pak) {
        if (scr == (int)FNaF2Game::SCR_TITLE) {
            // dump group 3: static2 (ch1 vol 50) + The_Sand_Temple_Loop_G
            // (ch2 vol 100) — the title drone (NOT "In The Depths")
            m_services.audio->Play(m_services.pak, "snd_static2", true, 0.5f);
            m_services.audio->Play(m_services.pak, "snd_The_Sand_Temple_Loop_G", true, 1.0f);
        } else {
            m_services.audio->Stop("snd_static2");
            m_services.audio->Stop("snd_The_Sand_Temple_Loop_G");
        }
        // v2.59: the office loop set — dump channels with their entry volumes
        // (g31 + g52-55 etc.): In_The_Depths 50, fansound 40, buzzlight/CMPTR/
        // deepbreaths/stare/melody/garble/jackinthebox/popstatic/With_S2 live
        // at 0 until the game's volume hooks move them.
        if (scr == (int)FNaF2Game::SCR_OFFICE) {
            s_fn2Audio->PlayOnChannel(m_services.pak, "snd_In_The_Depths_C",   true, 1);  s_fn2Audio->SetChannelVolume(1,  CFVolumeToDb(50));
            s_fn2Audio->PlayOnChannel(m_services.pak, "snd_buzzlight",         true, 2);  s_fn2Audio->SetChannelVolume(2,  CFVolumeToDb(0));
            s_fn2Audio->PlayOnChannel(m_services.pak, "snd_CMPTR_Low_Tech_Stat", true, 3); s_fn2Audio->SetChannelVolume(3,  CFVolumeToDb(0));
            s_fn2Audio->PlayOnChannel(m_services.pak, "snd_fansound",          true, 6);  s_fn2Audio->SetChannelVolume(6,  CFVolumeToDb(40));
            s_fn2Audio->PlayOnChannel(m_services.pak, "snd_deepbreaths",       true, 8);  s_fn2Audio->SetChannelVolume(8,  CFVolumeToDb(0));
            s_fn2Audio->PlayOnChannel(m_services.pak, "snd_stare",             true, 9);  s_fn2Audio->SetChannelVolume(9,  CFVolumeToDb(0));
            s_fn2Audio->PlayOnChannel(m_services.pak, "snd_Music_Box_Melody_Playful", true, 13); s_fn2Audio->SetChannelVolume(13, CFVolumeToDb(0));
            s_fn2Audio->PlayOnChannel(m_services.pak, "snd_elec garble",       true, 16); s_fn2Audio->SetChannelVolume(16, CFVolumeToDb(0));
            s_fn2Audio->PlayOnChannel(m_services.pak, "snd_jackinthebox",      true, 18); s_fn2Audio->SetChannelVolume(18, CFVolumeToDb(75));
            s_fn2Audio->PlayOnChannel(m_services.pak, "snd_popstatic",         true, 30); s_fn2Audio->SetChannelVolume(30, CFVolumeToDb(0));
            s_fn2Audio->PlayOnChannel(m_services.pak, "snd_With_S2",           true, 31); s_fn2Audio->SetChannelVolume(31, CFVolumeToDb(0));
        } else if (m_prevAudioScreen == (int)FNaF2Game::SCR_OFFICE) {
            s_fn2Audio->Stop("snd_In_The_Depths_C");   s_fn2Audio->Stop("snd_buzzlight");
            s_fn2Audio->Stop("snd_CMPTR_Low_Tech_Stat"); s_fn2Audio->Stop("snd_fansound");
            s_fn2Audio->Stop("snd_deepbreaths");       s_fn2Audio->Stop("snd_stare");
            s_fn2Audio->Stop("snd_Music_Box_Melody_Playful"); s_fn2Audio->Stop("snd_elec garble");
            s_fn2Audio->Stop("snd_jackinthebox");      s_fn2Audio->Stop("snd_popstatic");
            s_fn2Audio->Stop("snd_With_S2");
        }
        m_prevAudioScreen = scr;
    }
}

void FNaF2Module::Render() {
    switch (m_game.GetScreen()) {
        case FNaF2Game::SCR_WAIT:      m_render.RenderWait(); break;
        case FNaF2Game::SCR_DISCLAIMER: m_render.RenderDisclaimer(m_game); break;
        case FNaF2Game::SCR_TITLE:      m_render.RenderTitle(m_game, m_time); break;
        case FNaF2Game::SCR_AD:         m_render.RenderAd(); break;
        case FNaF2Game::SCR_NIGHTSTART: m_render.RenderCard(m_game); break;
        case FNaF2Game::SCR_OFFICE:
            if (m_game.GetViewing() != 0) m_render.RenderMonitor(m_game, m_time, m_time - m_lastSwitchT, m_game.GetPan(), m_sceneValue, m_lastSceneValue);
            else                          m_render.RenderOffice(m_game, m_time, m_game.GetPan(), m_sceneValue);
            // v2.59: the jumpscare overlays everything
            if (m_game.GetScareTimer() >= 0.0f) m_render.DrawAttack(m_game);
            break;
        case FNaF2Game::SCR_STATIC:     m_render.RenderStatic(); break;
        case FNaF2Game::SCR_NEXTDAY:    m_render.RenderNextDay(m_game); break;
        case FNaF2Game::SCR_DREAM:      m_render.RenderDream(m_game, m_time); break;
        case FNaF2Game::SCR_ERROR:      m_render.RenderError(false); break;
        case FNaF2Game::SCR_ERROR2:     m_render.RenderError(true); break;
        case FNaF2Game::SCR_END5:       m_render.RenderEnd(5); break;
        case FNaF2Game::SCR_END6:       m_render.RenderEnd(6); break;
        case FNaF2Game::SCR_END7:       m_render.RenderEnd(7); break;
        case FNaF2Game::SCR_CUSTOMIZE:  m_render.RenderCustomize(m_game); break;
        case FNaF2Game::SCR_RARE1:      m_render.RenderRare(1); break;
        case FNaF2Game::SCR_RARE2:      m_render.RenderRare(2); break;
        case FNaF2Game::SCR_RARE3:      m_render.RenderRare(3); break;
        case FNaF2Game::SCR_GAMEOVER:   m_render.RenderGameOver(); break;
        case FNaF2Game::SCR_EIGHTBIT:   m_render.RenderEightBit(m_game); break;
        case FNaF2Game::SCR_MGLOAD:     m_render.RenderMgLoad(); break;
        case FNaF2Game::SCR_MG1:
        case FNaF2Game::SCR_MG2:
        case FNaF2Game::SCR_MG3:        m_render.RenderMinigame(m_game); break;
        case FNaF2Game::SCR_ENDBARS:    m_render.RenderEndBars(); break;
        case FNaF2Game::SCR_RAREEXIT:   m_render.RenderRareExitBars(); break;
    }
    // v2.104: the 4:3 pillarbox bars (the original window is 1024x768) —
    // painted over everything the screen drew outside the content area.
    m_render.DrawBars();
    // v2.76: the frame transition (the dump's black STDT/FADE) — LAST, so
    // it covers the whole frame (and outside the perspective capture).
    m_render.DrawFade(m_game.GetFadeAlpha());
}

} // namespace fnaf
