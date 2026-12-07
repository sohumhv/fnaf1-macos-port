/**
 * SLModule.cpp: v2.167 — the SL AppModule wrapper.
 *
 * Moved out of src/AppModules.cpp so every game's adapter lives with its
 * own game (the FNaFWorld / FuryRage / FIS2 modules already did).
 */

#include "AudioSystem.h"
#include "PakLoader.h"
#include "SpriteBatch.h"
#include "InputSystem.h"
#include "XdkCompat.h"
#include "assets/asset_mapping_sisterlocation.hpp"  // v2.78: the room-sorted
                               // pak's per-frame preload table (SL only)
#include <cstdio>
#include "SLModule.h"

namespace fnaf {

// ============================================================
//  SLModule — v2.65: Sister Location wave 1 live (SLGame + SLRender).
//  The 1.5 GB pak boots through LoadStreaming; PreloadAsync rides the
//  room-to-room transitions (the go-to router arms a room; its textures
//  stream in on first use). Pad map (NO cursor): LS/W = walk hold (the
//  "crawl" model), RT = quick/loud walk, A = confirm/shock, X = the flash,
//  B = back, D-pad = menus. Sounds run through the shared channels.
// ============================================================

static AudioSystem* s_slAudio = 0;
static PakLoader*   s_slPak   = 0;
static void SLSfxPlay(const char* name, bool loop, i32 channel, i32 volume) {
    if (!s_slAudio || !s_slPak || !name) return;
    s_slAudio->SetChannelVolume(channel, CFVolumeToDb(volume));
    s_slAudio->PlayOnChannel(s_slPak, name, loop, channel);
}
static void SLSfxStop(const char* name) {
    if (s_slAudio && name) s_slAudio->Stop(name);
}
// v2.158: "is the voice still playing?" (the dump's System -6 condition:
// the stage advances when the sound finished)
static bool SLSfxPlaying(const char* name) {
    return s_slAudio && name ? s_slAudio->IsPlaying(name) : false;
}
static void SLSfxPan(i32 channel, i32 pan) {
    // v2.91: the Ballora side cue through the real per-channel pan
    // (Clickteam -100..100 -> AudioSystem -1..1 output matrix).
    if (s_slAudio) s_slAudio->SetChannelPan(channel, (f32)pan * 0.01f);
}

// v2.78: the room-sorted SL pak ships per-frame pak-index lists in its asset
// mapping — the game's preload hook feeds one whole room to the streaming
// worker in one call (the dump's elevator ride / load trip covers the read).
// v2.81: the frame's SOUNDS ride the same async lane (frameSounds) — the
// first Play of a room finds the blob resident instead of reading it
// mid-frame; and the ensure bodies are serialized so the render thread and
// the worker never load the same blob twice.
static void SLPreloadFrame(i32 frame) {
    if (!s_slPak || frame < 0) return;
    for (int i = 0; i < sisterlocation::FRAME_COUNT; ++i) {
        if (sisterlocation::frameImages[i].frame == frame) {
            s_slPak->PreloadIndices(sisterlocation::frameImages[i].images,
                                    sisterlocation::frameImages[i].count);
            break;
        }
    }
    for (int i = 0; i < sisterlocation::FRAME_SOUND_COUNT; ++i) {
        if (sisterlocation::frameSounds[i].frame == frame) {
            s_slPak->PreloadSoundIndices(sisterlocation::frameSounds[i].sounds,
                                         sisterlocation::frameSounds[i].count);
            return;
        }
    }
}

bool SLModule::Load(AppServices& services) {
    m_services = services;
    m_wantsExit = false;
    m_time = 0.0f;
    m_prevAudioScreen = -2;
    m_prevScreen = -2;
    m_prevX = false;
    m_render.Init(services.pak, services.batch, services.text);
    s_slAudio = services.audio;
    s_slPak   = services.pak;
    m_game.audio.play           = SLSfxPlay;
    m_game.audio.stop           = SLSfxStop;
    m_game.audio.channelVolume  = 0;
    m_game.audio.pan            = SLSfxPan;
    // v2.158: the prologue's stage machine waits for the voice to end
    // (the dump's System -6 condition)
    m_game.audio.playing        = SLSfxPlaying;
    m_game.preloadFrame         = &SLPreloadFrame;   // v2.78: streaming rooms
    // v2.65: the fnaf_sl save ("sl") through the universal backend
    // v2.80: the legacy-container migration first (per-module containers)
    // v2.91 ORDER FIX (same class of bug as the v2.90 module-input fix):
    // ResetToTitle() clobbers current/beat1/beat3/keycard — the save MUST
    // be applied AFTER it, or Continue always started night 1 and every
    // beat flag came back false (FNaF2/3/4 already use this order).
    Progress::MigrateLegacySave("sl");
    m_game.ResetToTitle();
    {
        Progress::GameProgressSL psl;
        if (Progress::LoadSL(psl)) m_game.ApplyProgressSL(psl);
    }
    return true;
}

void SLModule::Tick(f32 dt) {
    m_time += dt;

    // ---- translate the pad ----
    // v2.157: the official console scheme (docs/SL_MECHANICS.md §8):
    //   LEFT stick  = walk (up = forward, down = back, left/right = sway)
    //   LB + stick up = the scurry (the dump's Shift), LB/RB = the sway
    //   RIGHT stick = the virtual cursor (the dump's mouse proxy)
    //   A = the single "interact" button (the dump's Player control 16 +
    //        the cursor over the target) and the Flash Beacon
    //   B = back, the D-pad = the menus
    // Before v2.157 the A button meant three different things at once (the
    // menu confirm, the walk hold and the task fill) and the pan rode the
    // left stick while the walk used the D-pad's edges - neither matches
    // the retail build.
    SLInputs in;
    const bool xNow = m_services.input ? m_services.input->xHeld : false;
    in.aPressed   = m_services.input ? m_services.input->cameraToggle : false;
    in.bPressed   = m_services.input ? m_services.input->back         : false;
    in.xPressed   = xNow && !m_prevX;
    in.yPressed   = m_services.input ? m_services.input->yToggle      : false;
    in.lbPressed  = m_services.input ? m_services.input->leftLightToggle  : false;
    in.rbPressed  = m_services.input ? m_services.input->rightLightToggle : false;
    in.upPressed    = m_services.input ? m_services.input->cameraUp     : false;
    in.downPressed  = m_services.input ? m_services.input->cameraDown   : false;
    in.leftPressed  = m_services.input ? m_services.input->cameraLeft   : false;
    in.rightPressed = m_services.input ? m_services.input->cameraRight  : false;
    if (m_services.input) {
        in.moveX   = m_services.input->lookDir;      // the left stick
        in.moveY   = m_services.input->lookDirY;
        in.aimX    = m_services.input->aimX;         // the right stick (the cursor)
        in.aimY    = m_services.input->aimY;
        in.aHeld   = m_services.input->aHeld;
        in.bHeld   = m_services.input->bHeld;
        in.lbHeld  = m_services.input->leftShoulderHeld;
        in.rbHeld  = m_services.input->rightShoulderHeld;
        // the walk: the left stick up (the dump's W), the scurry: LB + up
        // (the dump's Shift), the back: the left stick down (the dump's S)
        in.wHeld     = (in.moveY >  0.5f);
        in.backHeld  = (in.moveY < -0.5f);
        in.shiftHeld = in.wHeld && in.lbHeld;
        in.flasherPressed = in.aPressed;             // A = the Flash Beacon
    }
    m_prevX = xNow;

    // v2.65: the title X-hold wipes the fnaf_sl save (the Warning frame's
    // Delete beat per the dump)
    if (m_game.GetScreen() == SLGame::SCR_TITLE && m_services.input &&
        m_services.input->xHeld) {
        m_xHoldT += dt;
        if (m_xHoldT >= 5.0f) {
            m_xHoldT = 0.0f;
            Progress::WipeSL();
            Progress::GameProgressSL pspec;
            Progress::ResetSL(pspec);
            m_game.ApplyProgressSL(pspec);
            printf("SL SAVE WIPED (X hold)\n");
        }
    } else {
        m_xHoldT = 0.0f;
    }

    m_game.Tick(dt, in);

    // the fnaf_sl save bridge
    if (m_game.ConsumeSaveDirty()) {
        Progress::GameProgressSL psl;
        m_game.FillProgressSL(psl);
        if (Progress::SaveSL(psl))
            printf("SL SAVE: night=%d\n", psl.current);
    }

    // ---- screen-to-screen ambience ----
    const int scr = (int)m_game.GetScreen();
    if (scr != m_prevAudioScreen && m_services.audio && m_services.pak) {
        if (scr == (int)SLGame::SCR_TITLE) {
            m_services.audio->Play(m_services.pak, "snd_Gradual Liquidation", true, 0.3f);
        }
        m_prevAudioScreen = scr;
    }
}

void SLModule::Render() {
    switch (m_game.GetScreen()) {
        case SLGame::SCR_WARNING:   m_render.RenderWarning(m_game); break;
        case SLGame::SCR_TITLE:     m_render.RenderTitle(m_game, m_time); break;
        case SLGame::SCR_ELEVATOR:  m_render.RenderElevator(m_game, m_time); break;
        case SLGame::SCR_VENT:      m_render.RenderVent(m_game); break;
        case SLGame::SCR_HUB:       m_render.RenderHub(m_game); break;
        case SLGame::SCR_BABY:      m_render.RenderBaby(m_game); break;
        case SLGame::SCR_BALLORA:   m_render.RenderBallora(m_game, m_time); break;
        case SLGame::SCR_BREAKER:   m_render.RenderBreaker(m_game); break;
        case SLGame::SCR_PS:
        case SLGame::SCR_PS2:       m_render.RenderPS(m_game); break;
        case SLGame::SCR_UNDERDESK: m_render.RenderDesk(m_game); break;
        case SLGame::SCR_FUNTIME:   m_render.RenderFuntime(m_game, m_time); break;
        case SLGame::SCR_SCOOPING:
        case SLGame::SCR_REDFADE:
        case SLGame::SCR_BATHROOM:
        case SLGame::SCR_CREDITS:   m_render.RenderChain(m_game); break;
        case SLGame::SCR_EXTRAS:    m_render.RenderExtrasMenu(m_game); break;
        case SLGame::SCR_WINNIGHT:  m_render.RenderWinNight(m_game); break;
        case SLGame::SCR_TVSHOW:    m_render.RenderTvShow(m_game); break;
        case SLGame::SCR_GIRLVOICE: m_render.RenderGirlVoice(); break;
        case SLGame::SCR_DEATH:     m_render.RenderDeath(m_game, m_time); break;
        case SLGame::SCR_GAMEOVER:  m_render.RenderGameOver(); break;
        // v2.91: the interactive finale screens draw the Wave2 art plus
        // their live-state overlays
        case SLGame::SCR_CUSTMENU:  m_render.RenderWave2(m_game);
                                    m_render.RenderCustMenuOver(m_game); break;
        case SLGame::SCR_CUSTLEVEL: m_render.RenderWave2(m_game);
                                    m_render.RenderCustLevelOver(m_game); break;
        case SLGame::SCR_FINAL:     m_render.RenderWave2(m_game);
                                    m_render.RenderFinalOver(m_game); break;
        // v2.74: the wave-2 screens draw their own art (frame 16/17/26-35)
        default:                    m_render.RenderWave2(m_game); break;
    }
}

} // namespace fnaf
