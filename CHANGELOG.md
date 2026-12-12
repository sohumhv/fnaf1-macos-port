# Changelog

What changed in the native macOS port, newest first.

## v2.193 — Space closes the monitor, Esc pauses, app icon

- Space (A on a pad) on the camera already showing lowers the monitor; on a
  different pre-selected camera it still switches to it.
- Escape no longer quits: it pauses and resumes a night (it still skips the
  newspaper). Switching away from the window or minimizing pauses. Quit with
  Cmd+Q or the window's close button.
- The app icon is the one built into your own copy of the game: the install
  script extracts it from `FiveNightsatFreddys.exe` (`GAME_EXE`, or the Steam
  copy in Documents by default) with `tools/extract_exe_icon.py`. A plain
  placeholder is used if no copy is found. No game art is committed.

## v2.192 — graphics options, Metal frame pipeline, source cleanup

- Graphics settings (press G on the title screen or while paused; F11 toggles
  fullscreen): V-Sync, render resolution (HD 1280x720, Full HD 1920x1080,
  QHD 2560x1440), anti-aliasing (off or MSAA 4x) and fullscreen. All default
  to the original look and are saved in `fnaf_gfx.ini`.
- The frame is drawn into an offscreen scene target at the chosen resolution
  and letterboxed onto the window, so any window shape works; mouse input is
  mapped through the same letterbox. The window is resizable and uses native
  pixel density.
- Metal: vertices go through a per-frame arena instead of a new buffer per
  draw, the drawable is acquired only at present time, and up to three frames
  are kept in flight.
- Bonnie and Chica no longer kill the instant they walk in. If the monitor is
  up when they enter ("got you left/right"), they wait inside and the scare
  starts when the monitor goes down (dump groups 22/23/225/231; Chica wins a
  tie). Their breathing now plays in that state (groups 276/278), and the
  door-jam click of v2.191 can finally fire. `fnaf_ai_mirror` covers it.
- Removed the code and files of the other games, the console-only systems
  and the old project files; the repository is the macOS FNAF1 port only.
  Save storage, achievements and docs were reduced to what the port uses.

## v2.191 — the door no longer jams when Bonnie or Chica reach the doorway

- Bug (macOS and all platforms): the close-door button played the error click
  and did nothing whenever Bonnie stood at the left doorway or Chica at the
  right one, so a door could not be shut on them. The dump's error click
  (groups 97/101/107/109) fires only while they overlap "got you left/right",
  the pose after they are inside the office; the doorway is "ready to attack"
  (groups 214/215), where closing the door sends them back. Now only an
  occupant of the office jams the buttons.
- AI audit against the dump (groups 188-244, 389-412, 315-329; new host test
  `fnaf_ai_mirror`, which checks the RNG, the room graphs, the timers, Freddy,
  Foxy and the night tables):
  - Freddy's door-zone kill (group 406) has no door condition and rolls on the
    global one-second Timer grid; the port required an open door and a fresh
    60-tick wait after the monitor went down.
  - A blocked Freddy step (stage occupied, right light on, 4A watched on the
    way back) now waits and goes through when it clears, as alterable[12]
    stays 2 in the dump; it used to be lost until the next roll.
  - A successful Freddy roll now disarms a pending step (alterable[12] := 1).
  - The opportunity timers run from the start of the night even at AI 0, so
    Bonnie/Chica/Foxy joining at 2/3 AM keep the dump's grid.
  - Foxy's kill/bang waits for a settled door (groups 323/324).

- Power-out is the dump's sequence again (groups 272-302): dark office, the
  music box with the face re-rolled every 50 ms (it was every 0.5 s), a 21-frame
  buzz blink, black, then the kill on a 2 s / 20 s grid. The shortened staging
  and the footsteps cue are removed. Timer rolls sit on the night clock's grid.
- macOS: the window, the app bundle and the installer use the name
  "Five Nights at Freddy's" (the app installs as
  `~/Applications/Five Nights at Freddy's.app`). Save names are unchanged.

## v2.190 — monitor reopens on its last camera; pause (macOS)

- The monitor reopens on the camera it was left on (1A at the start of a
  night) instead of always on 1A (all platforms).
- macOS: P, Return or Start pauses during a night, and so does switching to
  another app. The clock, the AI and the sound stop. While paused, Backspace
  leaves to the title; Return used to do that at once.
- Playtest: `FNAF_PAUSE=<frame>`.

## v2.189 — black frame backgrounds

- The clear colour under each screen was tinted (green on 6 AM, dark red on
  game over, grey under the scares, navy in the office). The dump's frames are
  all black behind their art, so every state clears to black now.

## v2.188 — night card: the blip flash plays once

- The night card ("12:00 AM / 1st Night") looped the white-noise blip frames
  for the whole card, which showed as large flashing white bars. The dump's
  "blip flash" object plays its 11 frames once (45 fps, about 0.24 s) and is
  destroyed, leaving the card on black (all platforms).
- Playtest: `FNAF_CAMTOUR=1` clicks through all 11 cameras and captures each.

## v2.187 — macOS mouse controls

- The mouse plays the game as in the original: edge hover pans the office, the
  door and light buttons, monitor bar, camera map, mute call, title rows and
  Customize arrows work, and a click skips the warning and the newspaper.
- Button areas follow the drawn panels; the original's click objects sit higher.
- Playtest: `FNAF_MOUSE="STATE:frame:move|click|shot:x:y;..."`.

## v2.186 — title screen, creepy start, Escape; macOS app

- Title static is drawn additively (ink effect 9), so the Freddy behind it
  shows through (all platforms).
- "Creepy start" (frame 14): each arrival at the title has a 1/1000 chance of
  the silent face, eyes at 9.5 s, back to the title at 10 s (all platforms).
- macOS: Escape quits as in the original, and skips the newspaper.
- `tools/make_macos_app.sh` installs the build and your pack as `FNAF1.app`;
  see `README.md`.
- Playtest: `FNAF_ESC=<state>`, `FNAF_FORCE_CREEPY_START=1`.

## v2.185 — original behaviour: random seed, creepy end, title rows, static

- Both random generators are seeded from the clock at start-up (`FNAF_SEED`
  repeats a run) and use their high bits.
- "Creepy end" (frame 15) now matches the dump on all three routes into it: the
  Golden Freddy kill, 1987 on Customize, and the 1/10000 roll after a game
  over. It shows image 548, plays XSCREAM2 for 1 s and closes the game.
- Title: 6th Night (after night 5) and Custom Night (after night 6) can be
  selected. Continue never goes past night 5. The night number shows only while
  Continue is selected. Return confirms, as well as Space.
- Camera static: back to the event data (groups 13/14, alpha about 0.12-0.41)
  in place of the fixed 0.48 chosen in v2.46.
- Playtest: `FNAF_KEYTEST=1`, `FNAF_MENU`, `FNAF_MENU_RETURN`, `FNAF_MINIMIZE`,
  `FNAF_FORCE_EGG`.
- Playtest runs are hidden and stay in the background (`FNAF_VISIBLE=1` shows
  the window).

## v2.184 — macOS stability, clock and asset fixes; unattended playtest

- Stray white pixels: CTFAK-CPP's "Recomp Pack" DXT encoder writes some
  blocks with wrong colours. `tools/repair_pak.py` finds them against the
  image dump and re-encodes them (3,992 blocks in 161 FNAF1 textures).
- Clock: the macOS loop added `Sleep(16)` on top of each frame's work and ran
  about 7% slow. It now paces to 60 Hz from a deadline, drains an autorelease
  pool every frame and opts out of App Nap.
- The app no longer quits itself after 36,000 ticks (10 minutes) on macOS.
- 6 AM on nights 5-7 jumped to the title after 5 s and never saved
  `beatgame`, `beat6` or `beat7`, so Night 6 did not unlock (all platforms).
- Night 4: Freddy now starts at 1 or 2 (`1 + Random(2)`), not 2 or 3.
- `dev.ini` is read from beside the macOS executable; `god=1` now reaches the
  game, and god mode also stops the Golden Freddy kill.
- Text (achievement toasts, DEV menu, debug console) was drawn upside down:
  the font atlas was flipped while decoding.
- Removed undefined behaviour found by UBSan (RNG overflow, a negative shift).
- Fixed a missing brace that sent the nose-honk rumble every frame.
- Added an opt-in playtest (`FNAF_PLAYTEST=1`): scripted controls, a night
  timescale after the first minute, forced scares, frame captures and an
  audio output meter.

## v2.183 — Claude handoff and interactive playtest plan

- Added repository instructions and a session handoff covering the verified
  Steam asset pack, macOS smoke-test status, and remaining gameplay validation.
- Added an interactive checklist for Nights 1–7 and the separate
  20/20/20/20 Custom Night run, with an observation template.

## v2.182 — Steam asset and native macOS build instructions

- Updated the bilingual READMEs to clarify that `fnaf1.pak` is generated
  locally from the user's Steam executable with CTFAK-CPP, not included in
  the Steam install or repository.
- Added the native arm64 macOS build/run steps and keyboard controls; corrected
  the outdated claim that cross-platform builds were not supported.

## v2.175 – v2.181 — the native macOS target

- Platform-neutral controller input with an SDL3 gamepad/keyboard adapter.
- A Metal sprite batch (quad batching, point sampling, perspective capture and
  warp, the optional deuteranomaly filter) on an SDL-owned Metal context.
- Eager pak texture upload to Metal, a bitmap text backend (ImageIO/CoreGraphics
  atlas decode), SDL3 audio playback with little-endian PCM, the FNAF1 module
  registry, local achievements and saves under Application Support.
- CMake builds the `fnaf_macos` arm64 executable and the headless test harness.
