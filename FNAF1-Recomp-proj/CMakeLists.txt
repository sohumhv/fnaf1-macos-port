cmake_minimum_required(VERSION 3.20)
project(FNAF1RecompMacOSPort LANGUAGES CXX OBJCXX)

if(NOT APPLE)
    message(FATAL_ERROR "The macOS port targets Apple platforms only")
endif()

set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_STANDARD 98)
set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)

find_package(SDL3 CONFIG REQUIRED)
find_library(METAL_FRAMEWORK Metal REQUIRED)
find_library(QUARTZCORE_FRAMEWORK QuartzCore REQUIRED)
find_library(FOUNDATION_FRAMEWORK Foundation REQUIRED)
find_library(COREGRAPHICS_FRAMEWORK CoreGraphics REQUIRED)
find_library(IMAGEIO_FRAMEWORK ImageIO REQUIRED)
find_library(APPKIT_FRAMEWORK AppKit REQUIRED)

add_library(fnaf_macos_input STATIC
    src/InputSystem.cpp
)
target_include_directories(fnaf_macos_input PUBLIC include)
target_compile_definitions(fnaf_macos_input PUBLIC FNAF_MACOS)
target_compile_options(fnaf_macos_input PRIVATE -Wall -Wextra -Werror)
target_link_libraries(fnaf_macos_input PUBLIC SDL3::SDL3)

add_executable(fnaf_input_mapping_test
    tools/test_input_mapping.cpp
)
target_link_libraries(fnaf_input_mapping_test PRIVATE fnaf_macos_input)

add_library(fnaf_metal_sprite_batch STATIC
    src/MacMetalContext.mm
    src/MetalSpriteBatch.mm
)
target_include_directories(fnaf_metal_sprite_batch PUBLIC include)
target_compile_definitions(fnaf_metal_sprite_batch PUBLIC FNAF_MACOS)
target_compile_options(fnaf_metal_sprite_batch PRIVATE
    -Wall -Wextra -Werror
    $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>
)
target_link_libraries(fnaf_metal_sprite_batch PUBLIC
    SDL3::SDL3
    ${METAL_FRAMEWORK}
    ${QUARTZCORE_FRAMEWORK}
    ${FOUNDATION_FRAMEWORK}
    ${COREGRAPHICS_FRAMEWORK}
    ${IMAGEIO_FRAMEWORK}
    ${APPKIT_FRAMEWORK}
)

add_library(fnaf_macos_text_renderer STATIC
    src/TextRenderer.cpp
)
target_include_directories(fnaf_macos_text_renderer PUBLIC include)
target_compile_definitions(fnaf_macos_text_renderer PUBLIC FNAF_MACOS)
target_compile_options(fnaf_macos_text_renderer PRIVATE -Wall -Wextra -Werror)
target_link_libraries(fnaf_macos_text_renderer PUBLIC fnaf_metal_sprite_batch)

add_library(fnaf_macos_pak_loader STATIC
    src/PakLoader.cpp
)
target_include_directories(fnaf_macos_pak_loader PUBLIC include)
target_compile_definitions(fnaf_macos_pak_loader PUBLIC FNAF_MACOS)
target_compile_options(fnaf_macos_pak_loader PRIVATE -Wall -Wextra -Werror)
target_link_libraries(fnaf_macos_pak_loader PUBLIC fnaf_metal_sprite_batch)

add_library(fnaf_macos_audio STATIC
    src/AudioDecoders.cpp
    src/AudioSystemMac.cpp
)
target_include_directories(fnaf_macos_audio PUBLIC include)
target_compile_definitions(fnaf_macos_audio PUBLIC FNAF_MACOS)
target_compile_options(fnaf_macos_audio PRIVATE -Wall -Wextra)
target_link_libraries(fnaf_macos_audio PUBLIC SDL3::SDL3 fnaf_macos_pak_loader)

add_executable(fnaf_macos_audio_test
    tools/test_macos_audio.cpp
)
target_compile_options(fnaf_macos_audio_test PRIVATE -Wall -Wextra -Werror)
target_link_libraries(fnaf_macos_audio_test PRIVATE fnaf_macos_audio)

add_library(fnaf_macos_fnaf1_core STATIC
    src/Achievements.cpp
    src/AnimatronicAI.cpp
    src/CameraSystem.cpp
    src/DoorSystem.cpp
    src/Game.cpp
    src/GameRender.cpp
    src/GameTimer.cpp
    src/MenuSystem.cpp
    src/NightConfig.cpp
    src/PowerSystem.cpp
    src/Progress.cpp
    src/Room.cpp
)
target_include_directories(fnaf_macos_fnaf1_core PUBLIC include)
target_compile_definitions(fnaf_macos_fnaf1_core PUBLIC FNAF_MACOS)
target_compile_definitions(fnaf_macos_fnaf1_core PRIVATE FNAF_LIVE_SAFE)
target_compile_options(fnaf_macos_fnaf1_core PRIVATE -Wall -Wextra)
target_link_libraries(fnaf_macos_fnaf1_core PUBLIC
    fnaf_macos_input
    fnaf_macos_audio
    fnaf_macos_pak_loader
    fnaf_macos_text_renderer
)

add_executable(fnaf_macos
    src/AppModules.cpp
    src/AppRegistryMac.cpp
    src/DebugConsole.cpp
    src/RoLMac.cpp
    src/MacMouse.cpp
    src/MacPlaytest.mm
    src/main.cpp
)
set_source_files_properties(src/MacPlaytest.mm PROPERTIES
    COMPILE_OPTIONS "-fobjc-arc")
target_include_directories(fnaf_macos PRIVATE include)
target_compile_definitions(fnaf_macos PRIVATE FNAF_MACOS FNAF_LIVE_SAFE)
target_compile_options(fnaf_macos PRIVATE -Wall -Wextra)
target_link_libraries(fnaf_macos PRIVATE fnaf_macos_fnaf1_core)

add_executable(fnaf_ai_mirror_test
    tools/test_ai_mirror.cpp
)
target_include_directories(fnaf_ai_mirror_test PRIVATE include)
target_compile_definitions(fnaf_ai_mirror_test PRIVATE FNAF_MACOS)
target_link_libraries(fnaf_ai_mirror_test PRIVATE fnaf_macos_fnaf1_core)

add_executable(fnaf_macos_mouse_test
    src/MacMouse.cpp
    tools/test_macos_mouse.cpp
)
target_include_directories(fnaf_macos_mouse_test PRIVATE include)
target_compile_definitions(fnaf_macos_mouse_test PRIVATE FNAF_MACOS)
target_link_libraries(fnaf_macos_mouse_test PRIVATE SDL3::SDL3)

add_executable(fnaf_macos_pak_loader_test
    tools/test_macos_pak_loader.cpp
)
target_link_libraries(fnaf_macos_pak_loader_test PRIVATE fnaf_macos_pak_loader)

add_executable(fnaf_metal_sprite_batch_test
    tools/test_metal_sprite_batch.mm
)
target_compile_options(fnaf_metal_sprite_batch_test PRIVATE
    $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>
)
target_link_libraries(fnaf_metal_sprite_batch_test PRIVATE
    fnaf_macos_text_renderer
)

enable_testing()
add_test(NAME fnaf_input_mapping COMMAND fnaf_input_mapping_test)
add_test(NAME fnaf_macos_mouse COMMAND fnaf_macos_mouse_test)
add_test(NAME fnaf_ai_mirror COMMAND fnaf_ai_mirror_test)
add_test(NAME fnaf_macos_pak_loader COMMAND fnaf_macos_pak_loader_test)
add_test(NAME fnaf_macos_audio COMMAND fnaf_macos_audio_test)
set_tests_properties(fnaf_macos_audio PROPERTIES
    ENVIRONMENT "SDL_AUDIO_DRIVER=dummy"
)

option(FNAF_RUN_METAL_SMOKE_TESTS
       "Run Metal rendering smoke tests that create a macOS window" OFF)
if(FNAF_RUN_METAL_SMOKE_TESTS)
    add_test(NAME fnaf_metal_sprite_batch COMMAND fnaf_metal_sprite_batch_test)
endif()
