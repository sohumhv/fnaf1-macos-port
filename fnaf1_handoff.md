# FNAF1 macOS port — session handoff

## Current state

The native Apple Silicon target builds at
`/tmp/fnaf1-recomp-macos-build/fnaf_macos`. A local Steam-derived pack is at
`/tmp/fnaf1-recomp-macos-build/fnaf1.pak`; it was generated from the user's
Steam executable using a local CTFAK-CPP build. The pack is outside the git
repository and must remain local.

The full CTFAK-CPP build dumped 605 images and 52 sounds to
`/tmp/fnaf1-steam-recomp/Five Nights at Freddys/`. The project verifier
`FNAF1-Recomp-proj/tools/verify_pak.py` passed: all 605 dimensions matched,
sampled DXT decodes were close to their source PNGs, all 52 sound payloads
matched byte-for-byte, and required key assets were present.

The app was run against this pack for a 10-second smoke test. Logs confirmed
that it loaded 605 textures and 52 sounds, initialized SDL3 audio and Metal,
presented a frame, and continued through the game loop. Four CTests and
`git diff --check` passed at the time of handoff.

**2026-12-10:** scripted playtests of nights 1-7, 20/20/20/20 and every
jumpscare are recorded in `docs/sessions/2026-12-10-claude-playtest.md`,
including what is still unverified (human play, tearing, sound by ear).

**v2.192:** the AI, RNG, timer and power-out logic is checked against the dump
by the `fnaf_ai_mirror` CTest (extend it when touching those). Unattended runs
of nights 1-6 and custom 20/20/20/20 (visible window, 10x clock, Full HD +
MSAA and default settings) each reached a jumpscare and the game-over flow
without a crash. Graphics options (G on the title or while paused, F11 for
fullscreen) are in `GraphicsSettings.h`; playtests can force them with
`FNAF_GFX_RES` (0-2), `FNAF_GFX_AA` (0/1), `FNAF_GFX_VSYNC` (0/1) and open the
panel with `FNAF_GFX_PANEL=<row>`. Still open: a human night played through
at the keyboard, tearing and sound judged by ear.

## Continue without damaging existing work

The current worktree contains the native macOS implementation and other
uncommitted changes. Inspect `git status --short` and the existing diff before
editing. Do not reset, clean, revert, or overwrite work that is already here.
Keep the generated pak and CTFAK dumps under `/tmp`; do not commit them.

## Interactive playtest setup

From the repository root, rebuild and run the automated checks:

```sh
cmake -S FNAF1-Recomp-proj -B /tmp/fnaf1-recomp-macos-build \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DFNAF_RUN_METAL_SMOKE_TESTS=ON
cmake --build /tmp/fnaf1-recomp-macos-build
ctest --test-dir /tmp/fnaf1-recomp-macos-build --output-on-failure
```

Confirm `/tmp/fnaf1-recomp-macos-build/fnaf1.pak` exists, then launch
interactively:

```sh
cd /tmp/fnaf1-recomp-macos-build
./fnaf_macos
```

Use the visible app window with the mouse, a keyboard or an SDL-compatible
gamepad. Mouse controls are in `README.md`. Current macOS keyboard mapping:

| Action | Key |
|---|---|
| Look left/right/up/down | A/D/W/S |
| Camera monitor up/down | Space |
| Navigate cameras | Arrow keys |
| Left/right door light | Q/E |
| Left/right door | 1/2 (toggle) |
| Confirm / Start | Space / Return (Return also confirms on the title) |
| Back | Backspace |
| Quit (skips the newspaper) | Escape |
| Debug menu (diagnostics only) | Return + Backspace |

Use the title menu and in-game progression for acceptance runs. The optional
numeric command-line argument `1` through `7` starts directly at that night and
is useful for isolated diagnostics, but it does not verify title-menu unlocks,
save progression, or the Custom Night selector flow. Do not use debug shortcuts
to declare a full night completed.

## Required playtest matrix

The game's normal presets are Nights 1–6. Night 7 is the Custom Night setup;
the 20/20/20/20 challenge is a Night 7 configuration, not the Night 6 preset.
Use the title screen's actual progression for the standard path, then run a
separate maximum-AI custom run.

| Run | Setup | Exercise and record |
|---|---|---|
| Night 1 | Start New Game | Title/new-game flow, intro, night card, office HUD/clock/power, camera and door/light controls, survive or record the first loss. |
| Night 2 | Continue through normal progression | Unlock/continue path, increased AI activity, phone call/audio, control response, 6 AM or loss transition. |
| Night 3 | Continue normally | Camera switching, lights/doors, animatronic movement and reactions, power use, 6 AM or loss transition. |
| Night 4 | Continue normally | Record randomized Freddy start and behavior, audio/visual feedback, 6 AM or loss transition. |
| Night 5 | Continue normally | Higher AI pressure, power drain and Foxy behavior, 6 AM/paycheck transition or loss. |
| Night 6 | Use the unlocked sixth-night option | Confirm the selected night and AI are the Night 6 preset (4/10/12/6), not 20/20/20/20; exercise the full night and ending/unlock behavior. |
| Night 7 / Custom Night | Open Custom Night from title | Change all four sliders, verify displayed values and row order, start a non-max custom configuration once if time permits, and record its start/gameplay transition. |
| 20/20/20/20 | Custom Night, set Freddy/Bonnie/Chica/Foxy each to 20 | Verify all four values before starting; run interactively until 6 AM or death. Record AI movement, door/camera response, power drain, audio, failure/win screen, and return/menu progression. |

For each run, capture:

- Date/time, macOS version, hardware, commit/branch, build command and binary.
- Whether a keyboard or gamepad was used and any controls that misfired.
- The selected night and exact four AI settings for Custom Night.
- Start/finish time, whether the run ended at 6 AM or in a jumpscare, and the
  on-screen transition afterward.
- Visible rendering artifacts, missing textures, audio dropouts, input lag,
  crashes, and relevant terminal logs. Attach screenshots or a short recording
  when possible.

Allow about nine minutes of uninterrupted in-game time for a complete night:
the documented clock advances one in-game hour every 90 seconds from 12 AM to
6 AM. Real elapsed time may be longer due to menu transitions or pauses. A
death is a valid gameplay result, not a pass/fail for the game; record whether
the observed cause and game-over flow are coherent. Do not count a startup
smoke test or forced/debugged 6 AM as a completed interactive playtest.

## Result log template

Copy one block per run and fill it with observations; leave unknowns explicit.

```text
Run / night:
AI settings (Freddy / Bonnie / Chica / Foxy):
Build / commit:
Input device:
Start and end time:
Outcome (6 AM / jumpscare / crash / stopped):
Controls exercised and response:
Visual issues:
Audio issues:
Progression/save result:
Evidence (log / screenshot / recording):
Notes / reproduction steps:
```
