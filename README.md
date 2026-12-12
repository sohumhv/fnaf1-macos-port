# Five Nights at Freddy's — native macOS port

An unofficial, native Apple Silicon (arm64) build of the first game, using
CMake, SDL3 and Metal. It reimplements the game's logic in C++ and reads art
and sound from a pack that you generate from your own copy of the game.

**No game assets are included.** You need a legally owned Steam copy of
*Five Nights at Freddy's* (`FiveNightsatFreddys.exe`). Do not share the pack
or an app bundle that contains it. This project is not affiliated with the
game's creator or publisher.

It is derived from an MIT-licensed recompilation by Sergey004 (see
[LICENSE](LICENSE)).

## Requirements

- An Apple Silicon Mac (tested on macOS 26)
- Xcode command line tools, and `brew install cmake sdl3`
- Python 3 with `numpy` and `Pillow`, for the pack repair step
- CTFAK-CPP, to read your copy of
  the game (see its README for how to build it; tested with commit `ddeb8d1`)

## 1. Make the asset pack

Run CTFAK-CPP twice against your game executable, once for each tool:

```sh
ctfak-cpp -path "/path/to/FiveNightsatFreddys.exe" -tool "Recomp Pack" -dumps "/path/to/output" -closeonfinish
ctfak-cpp -path "/path/to/FiveNightsatFreddys.exe" -tool "Image Dumper" -dumps "/path/to/output" -closeonfinish
```

This produces `RecompPack/fnaf1.pak` and `Images/`. Some texture blocks in the
pack come out with wrong colours (stray white pixels), so repair it, then check
it:

```sh
python3 FNAF1-Recomp-proj/tools/repair_pak.py /path/to/fnaf1.pak "/path/to/Images"
python3 FNAF1-Recomp-proj/tools/verify_pak.py /path/to/fnaf1.pak "/path/to/Images"
```

## 2. Build

```sh
cmake -S FNAF1-Recomp-proj -B build -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## 3. Install and run

This makes `~/Applications/Five Nights at Freddy's.app` with your pack inside it:

```sh
FNAF1-Recomp-proj/tools/make_macos_app.sh build /path/to/fnaf1.pak
```

Open it from Finder or Spotlight. The app uses Homebrew's SDL3, so keep it
installed. To run without installing, put `fnaf1.pak` beside the binary and
start `build/fnaf_macos`.

Progress is saved under `~/Library/Application Support/FNAFRecomp`.

## Controls

The port is played with the mouse, as the original is, or with a keyboard or an
SDL-compatible gamepad.

**Mouse:** move toward the left or right edge to look around; click the DOOR and
LIGHT buttons; move down onto the bar at the bottom to raise or lower the
monitor; click a camera on the map or the MUTE CALL button. Menus and the Custom
Night arrows are clickable, and a click skips the warning and the newspaper.

| Action | Key | Gamepad |
|---|---|---|
| Look around | A / D (W / S) | Left stick |
| Camera monitor up or down / confirm | Space | A |
| Choose a camera | Arrow keys | D-pad |
| Left / right door light | Q / E | LB / RB |
| Left / right door (press to toggle) | 1 / 2 | LT / RT |
| Confirm on the title | Return | Start |
| Pause (while paused, Backspace quits to the title) | P or Return | Start |
| Back (mutes the phone call) | Backspace | B |
| X / Y buttons | F / R | X / Y |
| Quit, as in the original (skips the newspaper) | Escape | |
| Graphics settings (title screen or paused) | G | |
| Fullscreen | F11 | |

## Graphics settings

Press G on the title screen or while paused. V-Sync, render resolution (HD,
Full HD, QHD), anti-aliasing (off or MSAA 4x) and fullscreen are optional and
default to the original look. The 16:9 picture is letterboxed in any window.
Settings are stored in `fnaf_gfx.ini` in the app's Application Support folder.

## Known issues

- Camera static may be brighter than the original's.
- The white flash on a camera switch is at 50%, a setting of this project. The
  original draws it at 100%.
- Not yet checked by a person: how it sounds, screen tearing, a physical
  gamepad, and a full night played without god mode. Nights were verified with
  scripted input; see
  [the playtest notes](docs/sessions/2026-12-10-claude-playtest.md), which
  also list the test switches.
