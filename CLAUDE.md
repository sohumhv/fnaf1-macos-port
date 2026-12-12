# Claude handoff — FNAF1 Recomp

Start with `fnaf1_handoff.md` for the current macOS port status and the
interactive playtest checklist. This file gives the repository-specific rules
for continuing that work.

## Workspace map

- The git root is this directory. The C++ project is in `FNAF1-Recomp-proj/`.
- `FNAF1-Recomp-proj/src/` contains the game and platform code;
  `include/` contains headers; `docs/` contains dump-derived evidence.
- The target is native macOS: CMake + SDL3 + Metal, FNAF 1 only.

## Source-of-truth and coding constraints

- For original behavior, use the local CTFAK dump under
  `ctfak-cppnew/ctfak-cpp/build/Dumps/Five Nights at Freddys/` when available
  (also kept at `/tmp/fnaf1-dump/`). `FNAF1-Recomp-proj/docs/DUMP_ATLAS.md`
  explains dump caveats, including timer units (raw milliseconds) and
  corrected frame transitions.
- Read `docs/AI_MECHANICS.md` before AI/movement changes; read
  `docs/OVERLAY_MAP.md`, `docs/PERSPECTIVE.md`, and
  `docs/CAMERA_FINDINGS.md` before rendering/layer changes. Read
  `docs/FRAME_TRANSITIONS.md` for frame flow.
- Do not use external references as evidence in project docs or code comments.
  If a verified user preference intentionally differs from the dump, mark the
  deviation in a concise English code comment.
- `fnaf_ai_mirror` (CTest) checks the AI, RNG, timers, power-out and night
  tables against the dump; extend it when you touch those.
- The changelog is `CHANGELOG.md`; the version banner is in `src/main.cpp`.
- Do not overwrite or discard existing worktree changes. The macOS pak and
  executable live under `/tmp`; never add generated game assets to git.

## macOS build and test

The current local build directory is `/tmp/fnaf1-recomp-macos-build`; it
contains the arm64 `fnaf_macos` binary and a locally generated `fnaf1.pak`.
To rebuild from the repository root:

```sh
cmake -S FNAF1-Recomp-proj -B /tmp/fnaf1-recomp-macos-build \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DFNAF_RUN_METAL_SMOKE_TESTS=ON
cmake --build /tmp/fnaf1-recomp-macos-build
ctest --test-dir /tmp/fnaf1-recomp-macos-build --output-on-failure
```

Run the app from its build directory so it finds `fnaf1.pak` beside the
executable:

```sh
cd /tmp/fnaf1-recomp-macos-build
./fnaf_macos
```

Follow `fnaf1_handoff.md` for interactive playtests. Startup logs and automated
tests are not evidence that a complete night or the custom-night victory path
has been played through.
