# =============================================================================
# CMakeLists.txt: build description for Neon Kit (K1: the imported baseline)
#
# CMake doesn't compile anything itself. It generates build files (Makefiles or
# Ninja files) that do the compiling. CLion reads this file directly, so the
# targets and build types below appear in CLion's run configurations.
# =============================================================================

cmake_minimum_required(VERSION 3.25)

project(NeonKit
        VERSION 0.1.0
        DESCRIPTION "A framework for neon arcade games"
        LANGUAGES C)

# --- Language standard -------------------------------------------------------
# C17 is a stable, widely supported C standard. "EXTENSIONS OFF" means plain
# -std=c17 rather than -std=gnu17, which keeps us honest about portable C.
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Writes compile_commands.json, which clangd and other tools use to understand
# the code. CLion doesn't need it, but it's harmless and helps other editors.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default to a Debug build when none is chosen (CLion normally picks one for us).
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# --- Dependencies ------------------------------------------------------------
# SDL3 is installed system-wide by the Arch package and ships a CMake config
# file (/usr/lib/cmake/SDL3), so find_package can locate it.
find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3-shared)

# --- Engine library + game executable ----------------------------------------
# All code except main.c goes into a STATIC LIBRARY (neon_core). Both the game
# and the tests link against it, so the tests exercise exactly the same code.
# New .c files must be added to this list. Listing them explicitly (rather than
# using a wildcard) is the recommended CMake practice.
# --- Tuning (M15) -------------------------------------------------------------
# data/tuning.cfg holds every gameplay number; tools/bake_tuning.py checks it
# against src/game/tuning_list.h and writes it as C into the build folder, so
# every build (Release too) plays the file's values. A typo stops the build.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(NEON_TUNING_VALUES ${CMAKE_CURRENT_BINARY_DIR}/generated/tuning_values.h)
add_custom_command(
        OUTPUT  ${NEON_TUNING_VALUES}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_tuning.py
                ${CMAKE_CURRENT_SOURCE_DIR}/src/game/tuning_list.h
                ${CMAKE_CURRENT_SOURCE_DIR}/data/tuning.cfg
                ${NEON_TUNING_VALUES}
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_tuning.py
                ${CMAKE_CURRENT_SOURCE_DIR}/src/game/tuning_list.h
                ${CMAKE_CURRENT_SOURCE_DIR}/data/tuning.cfg
        COMMENT "Baking data/tuning.cfg"
        VERBATIM)

# --- The Classic waves (M10) --------------------------------------------------
# data/groves/classic.txt holds Classic's hand-made waves; tools/bake_waves.py
# checks every line and writes them as C into the build folder, the same
# idea as the tuning file above. A typo stops the build and names the line.
# (It reads wyrm_every from the tuning file and a few limits from the C
# headers, so those are DEPENDS too.)
set(NEON_CLASSIC_WAVES ${CMAKE_CURRENT_BINARY_DIR}/generated/classic_waves.h)
add_custom_command(
        OUTPUT  ${NEON_CLASSIC_WAVES}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_waves.py
                ${CMAKE_CURRENT_SOURCE_DIR}/data/groves/classic.txt
                ${CMAKE_CURRENT_SOURCE_DIR}/data/tuning.cfg
                ${CMAKE_CURRENT_SOURCE_DIR}/src/game
                ${NEON_CLASSIC_WAVES}
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_waves.py
                ${CMAKE_CURRENT_SOURCE_DIR}/data/groves/classic.txt
                ${CMAKE_CURRENT_SOURCE_DIR}/data/tuning.cfg
                ${CMAKE_CURRENT_SOURCE_DIR}/src/game/waves.h
                ${CMAKE_CURRENT_SOURCE_DIR}/src/game/layout.h
                ${CMAKE_CURRENT_SOURCE_DIR}/src/game/grove.c
        COMMENT "Baking data/groves/classic.txt"
        VERBATIM)

add_library(neon_core STATIC
        src/core/app.c
        src/core/app_dev.c
        src/core/rng.c
        src/core/snap.c
        src/core/events.c
        src/core/paths.c
        src/input/input.c
        src/render/shader.c
        src/render/texture.c
        src/render/renderer.c
        src/render/postfx.c
        src/render/neon.c
        src/render/font.c
        src/game/tuning.c
        ${NEON_TUNING_VALUES}
        src/game/difficulty.c
        src/game/mode.c
        src/game/waves.c
        ${NEON_CLASSIC_WAVES}
        src/game/world_waves.c
        src/game/grid.c
        src/game/layout.c
        src/game/world.c
        src/game/world_guardian.c
        src/game/world_bosses.c
        src/game/world_boss_matriarch.c
        src/game/world_boss_lantern.c
        src/game/world_boss_tanglewood.c
        src/game/world_boss_heart.c
        src/game/world_draw_bosses.c
        src/game/world_rewards.c
        src/game/world_specials.c
        src/game/world_upgrades.c
        src/game/world_cheats.c
        src/game/world_draw_rewards.c
        src/game/rewards.c
        src/game/ship.c
        src/game/world_shots.c
        src/game/world_coils.c
        src/game/world_draw_types.c
        src/game/world_creatures.c
        src/game/world_grove.c
        src/game/world_sower.c
        src/game/world_blight.c
        src/game/world_weaver.c
        src/game/critters.c
        src/game/world_draw_critters.c
        src/game/grove.c
        src/game/moth.c
        src/game/world_draw.c
        src/game/coil.c
        src/game/pruner.c
        src/game/demo_bot.c
        src/game/hud.c
        src/game/art.c
        src/game/backdrop.c
        src/game/particle.c
        src/systems/kvfile.c
        src/systems/save.c
        src/game/video.c
        src/audio/sfx_m12.c
        src/game/world_grove_life.c
        src/game/world_surges.c
        src/systems/achievements.c
        src/systems/stats.c
        src/systems/scores.c
        src/ui/menu.c
        src/ui/toast.c
        src/states/state.c
        src/states/title.c
        src/states/launch.c
        src/states/name_entry.c
        src/states/hiscores.c
        src/states/howto.c
        src/states/play.c
        src/states/pause.c
        src/states/settings.c
        src/states/achievements.c
        src/states/controls.c
        src/states/access.c
        src/states/demo.c
        src/audio/sfx.c
        src/audio/audio.c
        src/audio/music.c
        src/audio/music_stream.c
        src/audio/stb_vorbis_impl.c
        src/audio/wav.c
        src/audio/sound_events.c
)
target_include_directories(neon_core PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/generated)
# Debug builds re-read the SOURCE tree's tuning file (F7), so an edit in
# CLion can be tried at once, before a rebuild bakes it in.
target_compile_definitions(neon_core PRIVATE $<$<CONFIG:Debug>:NEON_TUNING_FILE="${CMAKE_CURRENT_SOURCE_DIR}/data/tuning.cfg">)
# ...and the Classic wave file, with the same key.
target_compile_definitions(neon_core PRIVATE $<$<CONFIG:Debug>:NEON_WAVES_FILE="${CMAKE_CURRENT_SOURCE_DIR}/data/groves/classic.txt">)
# PUBLIC: anything linking neon_core also gets these include paths and SDL3.
# This lets us write #include "core/app.h" from anywhere under src/.
target_include_directories(neon_core PUBLIC src)
# 'm' is the C maths library (sin, pow, exp...). On Linux it's separate from
# the main C library; stb_vorbis (audio/music.c) needs it.
target_link_libraries(neon_core PUBLIC SDL3::SDL3 m)

# sanitizer_suppressions.c is compiled straight into each EXECUTABLE, not into
# the library. A linker only pulls an object file out of a static library
# when something CALLS a function in it, and nothing calls
# __lsan_default_suppressions: the sanitizer looks it up itself at exit. In
# the library, that file would be silently left out.
add_executable(neon_sample src/main.c src/core/sanitizer_suppressions.c)
target_link_libraries(neon_sample PRIVATE neon_core)

# --- Tests -------------------------------------------------------------------
# Headless tests of the game rules. Run: ctest --test-dir build --output-on-failure
enable_testing()
# Every test program links test_common.c (CHECK's counter and the shared
# helpers). The game-rule tests are split by topic (Neon Bulwark M14):
# world (sessions, phases, events), grid (cells, the root zone), and later
# coils, thicket, creatures...
set(NEON_TEST_COMMON tests/test_common.c src/core/sanitizer_suppressions.c)
foreach(t world grid coils thicket guardian bosses creatures critters rewards modes systems achievements)
    add_executable(test_${t} tests/test_${t}.c ${NEON_TEST_COMMON})
    target_link_libraries(test_${t} PRIVATE neon_core)
    add_test(NAME ${t} COMMAND test_${t})
endforeach()

# tools/replay.c: a fingerprint of the rules for safe refactoring (see the
# file). Not built by default: cmake --build build --target neon_replay
add_executable(neon_replay EXCLUDE_FROM_ALL tools/replay.c src/core/sanitizer_suppressions.c)
target_link_libraries(neon_replay PRIVATE neon_core)
# The game's own synth sounds as WAV files, to listen to (review/sounds).
add_executable(neon_sfx_dump EXCLUDE_FROM_ALL tools/sfx_dump.c src/core/sanitizer_suppressions.c)
target_link_libraries(neon_sfx_dump PRIVATE neon_core)

# M14: no file or function may grow past the limits in CLAUDE.md
# (tools/check_sizes.py prints any that do and fails).
# M15: the bake refuses a broken tuning file (unknown name, missing values).
add_test(NAME tuning_bake_rejects COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_tuning.py
         ${CMAKE_CURRENT_SOURCE_DIR}/src/game/tuning_list.h ${CMAKE_CURRENT_SOURCE_DIR}/tests/data/tuning_bad.cfg
         ${CMAKE_CURRENT_BINARY_DIR}/tuning_bad_out.h)
set_tests_properties(tuning_bake_rejects PROPERTIES WILL_FAIL TRUE)
# M10: ...and the wave bake refuses a broken wave file (a Coil with no side).
add_test(NAME waves_bake_rejects COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_waves.py
         ${CMAKE_CURRENT_SOURCE_DIR}/tests/data/waves_bad.txt ${CMAKE_CURRENT_SOURCE_DIR}/data/tuning.cfg
         ${CMAKE_CURRENT_SOURCE_DIR}/src/game ${CMAKE_CURRENT_BINARY_DIR}/waves_bad_out.h)
set_tests_properties(waves_bake_rejects PROPERTIES WILL_FAIL TRUE)
add_test(NAME sizes COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_sizes.py)

# M14: static analysis with the project's .clang-tidy (not part of the
# normal build: it takes a minute). Run: cmake --build build --target tidy
find_program(CLANG_TIDY clang-tidy)
if(CLANG_TIDY)
    file(GLOB_RECURSE NEON_TIDY_SOURCES CONFIGURE_DEPENDS
         ${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.c ${CMAKE_CURRENT_SOURCE_DIR}/src/game/*.c
         ${CMAKE_CURRENT_SOURCE_DIR}/src/render/*.c ${CMAKE_CURRENT_SOURCE_DIR}/src/audio/*.c
         ${CMAKE_CURRENT_SOURCE_DIR}/src/systems/*.c ${CMAKE_CURRENT_SOURCE_DIR}/src/states/*.c
         ${CMAKE_CURRENT_SOURCE_DIR}/src/input/*.c ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/*.c)
    # The vendored stb_vorbis is compiled in its own file: not ours to analyse.
    list(FILTER NEON_TIDY_SOURCES EXCLUDE REGEX "stb_vorbis_impl\\.c$")
    add_custom_target(tidy
            # -include strings.h: under analysis SDL maps SDL_strcasecmp to strcasecmp
            COMMAND ${CLANG_TIDY} -p ${CMAKE_BINARY_DIR} --quiet --extra-arg=-includestrings.h ${NEON_TIDY_SOURCES}
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            COMMENT "clang-tidy (settings in .clang-tidy)"
            VERBATIM)
endif()

# The warning and sanitizer settings below apply to every target in this list.
set(NEON_TARGETS neon_core neon_sample neon_replay neon_sfx_dump test_world test_grid test_coils test_thicket test_guardian test_bosses test_creatures test_critters test_rewards test_modes test_systems test_achievements)

# --- Shaders -----------------------------------------------------------------
# GPU shaders are written in GLSL (assets/shaders/*.vert, *.frag) and compiled
# to SPIR-V, the bytecode Vulkan understands, using glslc (from the shaderc
# package). The .spv files go to <build dir>/shaders/, next to the
# executable, which is where the renderer looks for them at runtime.
find_program(GLSLC glslc REQUIRED)

set(NEON_SHADERS
        assets/shaders/shape.vert
        assets/shaders/shape.frag
        assets/shaders/flow.frag
        assets/shaders/fullscreen.vert
        assets/shaders/bloom_down.frag
        assets/shaders/bloom_up.frag
        assets/shaders/composite.frag
)

set(NEON_SHADER_OUTPUTS "")
foreach(shader ${NEON_SHADERS})
    get_filename_component(shader_name ${shader} NAME)
    set(spv ${CMAKE_CURRENT_BINARY_DIR}/shaders/${shader_name}.spv)
    # A custom command reruns only when its DEPENDS file changes, so
    # editing a shader triggers a recompile on the next build.
    add_custom_command(
            OUTPUT  ${spv}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/shaders
            COMMAND ${GLSLC} ${CMAKE_CURRENT_SOURCE_DIR}/${shader} -o ${spv}
            DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${shader}
            COMMENT "Compiling shader ${shader_name}"
            VERBATIM)
    list(APPEND NEON_SHADER_OUTPUTS ${spv})
endforeach()

add_custom_target(neon_shaders DEPENDS ${NEON_SHADER_OUTPUTS})
add_dependencies(neon_sample neon_shaders)

# --- Art and audio assets ----------------------------------------------------
# The game loads images from assets/ NEXT TO THE EXECUTABLE (like the
# shaders), so copy them into the build folder. copy_directory_if_different
# only copies files that changed, and the target runs on every build, so a
# replaced PNG shows up after the next build.
# Only the folders that exist yet: the art and music arrive from M5.
set(NEON_ASSET_DIRS sprites backgrounds groves music video)   # each 4k/ subfolder goes with its folder
set(NEON_ASSET_COPY_COMMANDS "")
foreach(dir ${NEON_ASSET_DIRS})
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/assets/${dir})
        continue()
    endif()
    list(APPEND NEON_ASSET_COPY_COMMANDS
            COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
                    ${CMAKE_CURRENT_SOURCE_DIR}/assets/${dir}
                    ${CMAKE_CURRENT_BINARY_DIR}/assets/${dir})
endforeach()
# Game data files (data/achievements.txt, later waves and enemies) go
# next to the executable the same way.
list(APPEND NEON_ASSET_COPY_COMMANDS
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
                ${CMAKE_CURRENT_SOURCE_DIR}/data
                ${CMAKE_CURRENT_BINARY_DIR}/data)
add_custom_target(neon_assets ${NEON_ASSET_COPY_COMMANDS}
        COMMENT "Copying assets next to the executable")
add_dependencies(neon_sample neon_assets)
add_dependencies(test_achievements neon_assets)   # checks the real data/achievements.txt
# test_modes reads the SOURCE tree's wave file with the game's own parser and
# compares it with what the baker compiled in (so the two can't drift apart).
target_compile_definitions(test_modes PRIVATE NEON_TEST_WAVES_FILE="${CMAKE_CURRENT_SOURCE_DIR}/data/groves/classic.txt")

# --- Warnings: treat the compiler as a teacher -------------------------------
# These flags make the compiler point out suspicious code: unused variables,
# implicit type conversions, missing prototypes and so on. Reading and fixing
# warnings is one of the fastest ways to learn C.
foreach(target ${NEON_TARGETS})
target_compile_options(${target} PRIVATE
        -Wall -Wextra -Wpedantic
        -Wshadow            # a local variable hides another with the same name
        -Wconversion        # implicit conversions that may lose data (e.g. float -> int)
        -Wno-sign-conversion
        -Wstrict-prototypes # in C, "void f()" means "unknown args"; require "void f(void)"
        -Wmissing-prototypes
)
endforeach()

# --- Sanitizers in Debug builds ---------------------------------------------
# AddressSanitizer (ASan) adds checks around every memory access. Using freed
# memory, reading past the end of an array, or leaking memory is reported
# immediately, with the file and line where it happened. This makes it the best
# memory-learning tool there is. UBSan does the same for "undefined behaviour"
# such as signed integer overflow. Both slow the program down, so they are
# Debug-only.
option(NEON_SANITIZE "Enable ASan/UBSan in Debug builds" ON)
if(NEON_SANITIZE)
    foreach(target ${NEON_TARGETS})
        target_compile_options(${target} PRIVATE
                $<$<CONFIG:Debug>:-fsanitize=address,undefined -fno-omit-frame-pointer>)
        target_link_options(${target} PRIVATE
                $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
    endforeach()
endif()

# --- Dev cheats ---------------------------------------------------------------
# Debug builds get developer cheat keys (F9 infinite lives, F10 skip wave) for
# testing later waves. Release builds never contain them: the key bindings and
# the code that reacts to them are inside #ifdef NEON_DEV_CHEATS. The cheat
# RULES themselves (world_cheat_*) are always compiled so the tests can use them.
option(NEON_DEV_CHEATS "Enable developer cheat keys in Debug builds" ON)
if(NEON_DEV_CHEATS)
    foreach(target ${NEON_TARGETS})
        target_compile_definitions(${target} PRIVATE $<$<CONFIG:Debug>:NEON_DEV_CHEATS=1>)
    endforeach()
endif()

# Release builds: optimise fully.
foreach(target ${NEON_TARGETS})
    target_compile_options(${target} PRIVATE $<$<CONFIG:Release>:-O2>)
endforeach()
