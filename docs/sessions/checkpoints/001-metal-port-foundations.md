<overview>
The user wants help making this Xbox 360 recompilation run natively on macOS, not merely running the Xbox build in an emulator. The agreed target is FNAF1 first on Apple Silicon, using SDL3 for desktop input/window/audio services and Metal for rendering, while leaving the Xbox project intact. The native port is still incomplete; work so far establishes and tests input and sprite-rendering foundations.
</overview>

<history>
1. The user asked for help recompiling the project for macOS.
   - Repository inspection showed the current app directly depends on Xbox-only XDK, D3D9, XAudio2, XInput, XContent, and Xbox services.
   - Clarified the goal as a native port, then the user selected FNAF1 first, Metal, and Apple Silicon.
   - The user accepted SDL3 for platform services.
   - Renamed the session to “macOS recomp support” and branch to `sohumhv-macos-recomp-support` before editing files.

2. Implemented the first platform boundary: input.
   - Added platform-neutral controller snapshots and a shared `GameInput` mapper.
   - Preserved the Xbox XInput adapter and added SDL3 gamepad/keyboard input for macOS.
   - Added C++03 input-mapping tests; strict build and tests passed.

3. Implemented a first Metal sprite-rendering backend.
   - Added an SDL-owned Metal context and an Objective-C++ `SpriteBatch` implementation for batching, point sampling, perspective capture/warp, and deuteranomaly filtering.
   - Added a runtime smoke test that creates a Metal window, compiles shaders, and renders a solid quad.
   - Fixed a `SpriteBatch.h` comment containing `*/` inside a block comment, which caused strict compilation to fail.

4. Added a macOS CMake test harness.
   - It builds the SDL3 input mapper and Metal renderer tests, but **does not build the game**.
   - Apple Silicon CMake configuration, build, input CTest, and the opt-in Metal runtime smoke test all passed.

5. Most recent work: began adding Metal texture loading for `.pak` assets.
   - Added `MacMetalCreateTexture` / release helpers and a Metal upload branch in `PakLoader.cpp`.
   - A direct strict syntax check of `PakLoader.cpp` then failed due to unguarded Windows/XDK thread and critical-section APIs, plus unused locals in an existing 8-bit PCM vote branch.
   - Work stopped at diagnosing these compile failures; they remain unresolved.
</history>
<work_done>
Files created:
- `FNAF1-Recomp-proj/include/MacMetalContext.h`: Metal context and texture helper declarations.
- `FNAF1-Recomp-proj/src/MacMetalContext.mm`: SDL/Metal context setup and texture upload/release helpers.
- `FNAF1-Recomp-proj/src/MetalSpriteBatch.mm`: Objective-C++ Metal implementation of `SpriteBatch`.
- `FNAF1-Recomp-proj/tools/test_input_mapping.cpp`: tests for snapshot-to-game-input behavior.
- `FNAF1-Recomp-proj/tools/test_metal_sprite_batch.mm`: runtime Metal window/render smoke test.
- `FNAF1-Recomp-proj/CMakeLists.txt`: macOS-only test harness (not a game target).

Files modified:
- `FNAF1-Recomp-proj/include/InputSystem.h`, `src/InputSystem.cpp`: platform-neutral input model; XInput and SDL3 adapters; keyboard map uses WASD/JLIK, arrows, Q/E, 1/2, Space, Backspace, Return, F/R, Ctrl keys.
- `FNAF1-Recomp-proj/include/SpriteBatch.h`, `src/SpriteBatch.cpp`: common API support for the Metal backend; Xbox implementation retained.
- `FNAF1-Recomp-proj/src/PakLoader.cpp`: added Metal upload/release branches; not yet compiling on macOS due to platform-thread dependencies.
- `FNAF1-Recomp-proj/src/main.cpp`: version banner raised to v2.177.
- `FNAF1-Recomp-proj/docs/ARCHITECTURE.md`: documents the input boundary and test-only macOS CMake harness.
- `CHANGELOG.en.md`, `CHANGELOG.ru.md`: entries v2.175–v2.177.

Verified before the latest PakLoader changes:
- CMake configured and built for `arm64`.
- Default CTest: input mapping passed.
- Opt-in Metal smoke test: input mapping and Metal rendering both passed.
- Objective-C++ Metal files and SDL3 input compiled with C++03/strict warnings.

Not verified after the latest changes:
- PakLoader macOS compilation or Metal compressed texture upload against real `.pak` assets.
- No native game executable or playable macOS build exists yet.
- Xbox XDK build could not be run in this environment.
</work_done>
<technical_details>
- The repository’s authoritative project root is nested at `FNAF1-Recomp-proj/`; do not edit `.vcxproj` or `.vcxproj.filters`.
- SDL3 3.4.20 and Apple Clang 21 are installed in the current Apple Silicon environment.
- CMake target currently builds only input/renderer tests. It deliberately does not pretend the game is buildable.
- `SpriteBatch::Begin(u32 clearColor)` supports the future Metal app loop; Xbox frame clearing remains in the existing D3D frame wrapper. Metal needs `End()`, optional post-processing, then `Present()`.
- Pak texture formats in `docs/pak_format.md`: `0=DXT1`, `2=DXT5`, `3=A8R8G8B8`; DXT data is big-endian-encoded and aligned dimensions are padded. The new Metal conversion attempts to transform the project’s documented pak byte ordering into Metal BC1/BC3 block ordering. This permutation is inferred from documentation and has not yet been validated against actual textures.
- The Metal sprite renderer uses shader source compiled at runtime and a fixed 1280×720 logical coordinate space.
- Current PakLoader compile errors: unguarded Windows `HANDLE`/`CRITICAL_SECTION` APIs and worker/event functions; additionally, the 8-bit PCM vote branch defines unused `scan`, `sumLE`, `sumBE`, which fail under `-Werror`.
- FNAF1 uses eager pak loading. For this initial FNAF1-only port, consider implementing real pthread mutexes for any common critical-section paths, and explicitly reject/disable `LoadStreaming` on macOS rather than providing fake thread success. Ensure the non-streaming path and texture ownership/release are correct.
- Architecture blockers still include extraction/adaptation of the current Xbox-heavy `main.cpp` loop, SDL window/event loop integration, Metal texture use throughout the game, SDL audio, local macOS save/achievement behavior, and a real macOS game build target.
</technical_details>
<important_files>
- `FNAF1-Recomp-proj/src/PakLoader.cpp`
  - Most recent edits; Metal texture upload/release added near `UploadTexture` and `Unload`.
  - Immediate blocker: thread/event/critical-section calls prevent macOS compilation.
- `FNAF1-Recomp-proj/src/MacMetalContext.mm`
  - SDL Metal context and newly added BC1/BC3/RGBA texture upload logic.
  - Compressed texture format and byte-order transformation need runtime validation against actual pak textures.
- `FNAF1-Recomp-proj/src/MetalSpriteBatch.mm`
  - Metal rendering implementation; compiled and passed the smoke test before the newest PakLoader work.
- `FNAF1-Recomp-proj/include/MacMetalContext.h`
  - Opaque context/helper declarations for C++ callers and full context fields under Objective-C++.
- `FNAF1-Recomp-proj/src/InputSystem.cpp`, `include/InputSystem.h`
  - SDL3 input backend and platform-neutral mapping; input tests passed.
- `FNAF1-Recomp-proj/CMakeLists.txt`
  - macOS-only test targets; no full game target.
- `FNAF1-Recomp-proj/tools/test_metal_sprite_batch.mm`, `tools/test_input_mapping.cpp`
  - Metal runtime and input logic test programs.
- `FNAF1-Recomp-proj/docs/ARCHITECTURE.md`, `CHANGELOG.en.md`, `CHANGELOG.ru.md`, `src/main.cpp`
  - Architecture/build notes, bilingual changelog, and version banner, currently v2.177.
</important_files>
<next_steps>
Remaining work:
- Resolve PakLoader macOS compile errors with a real macOS synchronization approach for used critical-section paths; explicitly keep streaming unavailable for this FNAF1-only target unless implemented.
- Remove or correct the unused 8-bit PCM vote locals so strict compilation can pass.
- Rebuild/test the CMake harness and compile PakLoader with `FNAF_MACOS`.
- Add a Metal texture test using representative DXT1, DXT5, and RGBA data, then validate color/alpha and dimensions against real FNAF1 assets.
- Continue integrating the game: platform-neutral loop, Metal window/event handling, texture/font rendering, SDL audio, local saves, achievement behavior, and a real native game target.
- Keep the Xbox Visual Studio project untouched; continue bilingual changelog/version updates for meaningful changes.

The native macOS port is not complete. Do not mark the task complete until the game target is integrated and validated, or clearly state a genuine blocker.
</next_steps>