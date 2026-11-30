# =============================================================================
# CMakeLists.txt: build description for Neon Kit and the games built with it
#
# CMake doesn't compile anything itself. It generates build files (Ninja
# files) that do the compiling. CLion reads this file directly, so the
# targets and build types below appear in CLion's run configurations.
# =============================================================================

cmake_minimum_required(VERSION 3.25)

# VERSION is the ENGINE's version. A game notes the one it was last built
# with (NEON_GAME_NEEDS_KIT in its game.cmake: documentation, not a gate);
# CHANGELOG.md says what each version changed for a game.
project(NeonKit
        VERSION 0.33
        DESCRIPTION "An engine for neon arcade games"
        LANGUAGES C)

# --- Language standard -------------------------------------------------------
# C17 is a stable, widely supported C standard. "EXTENSIONS OFF" means plain
# -std=c17 rather than -std=gnu17, which keeps us honest about portable C.
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Writes compile_commands.json, which clang-tidy and clangd use to understand
# the code.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default to a Debug build when none is chosen (CLion normally picks one for us).
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# --- Dependencies ------------------------------------------------------------
# SDL3 is installed system-wide and ships a CMake config file, so
# find_package can locate it. Python runs the build's own tools; glslc (from
# shaderc) compiles the shaders, or glslangValidator (from glslang) where
# there is no glslc (Ubuntu 22.04, which builds the releases: tools/release/).
find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3-shared)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(GLSLC glslc)
if(GLSLC)
    set(NEON_SHADER_COMPILER ${GLSLC})
else()
    find_program(GLSLANG_VALIDATOR glslangValidator)
    if(NOT GLSLANG_VALIDATOR)
        message(FATAL_ERROR "No shader compiler: install glslc (package shaderc or glslc) or glslangValidator (glslang).")
    endif()
    set(NEON_SHADER_COMPILER ${GLSLANG_VALIDATOR} -V)   # -V: compile to SPIR-V for Vulkan
endif()

# --- Which games -------------------------------------------------------------
# The engine is compiled TOGETHER WITH A GAME: the game supplies its lists
# (events, stats, sounds, tuning, art) as header files the engine includes,
# so there is no ready-made engine library, only "the engine built for this
# game". NEON_GAMES lists the game folders to build, each with its own copy:
# by default the example games in this repository (sample, arena, rooms: 2D;
# orbit: 3D projected; halls: 3D depth) and the three starters that
# tools/new_game.py copies (starters/2d, projected, depth), so every engine
# change builds and tests them. Another game is added or built alone
# by naming its folder:
#     cmake -S . -B build -DNEON_GAMES="sample;/path/to/mygame"
# A game folder holds game.cmake (its id, its executable's name, its source
# list), game/ (its code and manifest headers) and data/ (tuning.cfg,
# achievements.txt). Everything a game needs at run time lands in
# <build>/<id>/, next to its executable.
set(NEON_GAMES "sample;arena;rooms;orbit;halls;starters/2d;starters/projected;starters/depth" CACHE STRING "The game folders to build (relative to this folder, or absolute)")

# --- The engine's sources, by part ---------------------------------------------
# The engine is cut into four PARTS, each a list of files below. A part may use
# (include the headers of) only the parts it names as "needs"; tools/check_parts.py
# (ctest kit.parts) reads these lists and every #include in src/ and fails when a
# file reaches into a part it does not need, or when a file in src/ is in no list
# (or in two). So a NEW engine file goes into exactly one of these lists: the .c
# (compiled) and its .h (only listed: CMake knows a header is not compiled, and
# the check needs to know its part). ARCHITECTURE.md ("Parts") has the table.
#
# The parts are SOURCE LISTS, not folders: a header keeps its path
# (#include "physics/tilemap.h"), whatever part it is in. Today every game is
# still compiled with ALL four parts (NEON_KIT_SOURCES below is their union);
# the linker leaves out what a game never calls.
#
# A CMake list is one string with ';' between the items; set(NAME a b c)
# makes one, and ${NAME} pastes it where it is used.

# core: the arcade shell every game needs. The App and its loop, input, sound,
# the save file and the other systems, the screens round the game, the menus,
# the renderer and the drawing every game does (neon lines, the font, art,
# particles). Needs: nothing but itself. (physics/wrap.h, the wrapping world's
# maths, is here because both 2d and 3d use it; render3d/math3d.h, the Vec3
# maths, because wrap.h's two Vec3 forms need it: header-only arithmetic that
# includes nothing but core/math.h, so a 2D game pays nothing for it.)
set(NEON_KIT_PART_CORE
        src/core/app.c src/core/app_dev.c src/core/app_hooks.c src/core/rng.c src/core/snap.c src/core/bench.c src/core/events.c src/core/paths.c src/core/startup.c src/core/tuning.c src/core/game_mode.c src/core/difficulty.c src/core/noise.c src/core/pacing.c
        src/core/heapcount.c src/core/heapcount.h src/core/bench_soak.c src/core/sort.c src/core/sort.h
        src/core/app.h src/core/bench.h src/core/config.h src/core/difficulty.h src/core/events.h src/core/game_mode.h src/core/hash.h src/core/math.h src/core/noise.h src/core/paths.h src/core/rng.h src/core/snap.h
        src/core/startup.h src/core/tuning.h src/core/tuning_kit_list.h src/core/words.h src/core/pacing.h
        src/input/input.c src/input/actions.c src/input/input.h
        src/audio/sfx.c src/audio/audio.c src/audio/music.c src/audio/music_stream.c src/audio/stb_vorbis_impl.c src/audio/wav.c src/audio/sound_events.c
        src/audio/audio.h src/audio/music.h src/audio/music_stream.h src/audio/sfx.h src/audio/sfx_internal.h src/audio/sound_events.h src/audio/wav.h
        src/systems/kvfile.c src/systems/kvfile.h src/systems/save.c src/systems/save.h src/systems/rack.c src/systems/rack.h src/systems/worldchanges.c src/systems/worldchanges.h src/systems/run.c src/systems/run.h
        src/systems/achievements.c src/systems/achievements.h src/systems/stats.c src/systems/stats.h src/systems/scores.c src/systems/scores.h src/systems/lineparse.c src/systems/lineparse.h
        src/states/state.c src/states/title.c src/states/launch.c src/states/name_entry.c src/states/hiscores.c src/states/howto.c src/states/play.c src/states/pause.c src/states/settings.c
        src/states/achievements.c src/states/controls.c src/states/access.c src/states/demo.c src/states/state.h src/states/screens.h src/states/howto.h
        src/ui/menu.c src/ui/menu.h src/ui/toast.c src/ui/toast.h src/ui/theme.c src/ui/theme.h src/ui/hud.c src/ui/hud.h src/ui/inventory.c src/ui/inventory.h src/ui/speech.c src/ui/speech.h src/ui/perf_overlay.c src/ui/perf_overlay.h
        src/render/shader.c src/render/texture.c src/render/renderer.c src/render/renderer_collect.c src/render/renderer_timing.c src/render/postfx.c src/render/neon.c src/render/font.c src/render/art.c src/render/shake.c
        src/render/backdrop_lights.c src/render/particle.c src/render/shader.h src/render/texture.h src/render/renderer.h src/render/postfx.h src/render/neon.h src/render/font.h src/render/art.h
        src/render/shake.h src/render/backdrop_lights.h src/render/particle.h src/render/color.h
        src/render/gpu_ledger.c src/render/gpu_ledger.h src/render/gpu_staging.c src/render/gpu_staging.h
        src/physics/wrap.h src/render3d/math3d.h
)
# Two files of core are compiled into each PROGRAM (the game, each test, each
# tool), not into the library: main.c (the game's main) and
# sanitizer_suppressions.c (see add_executable below for why). They are named
# where the programs are made; this list only gives them their part.
set(NEON_KIT_PART_CORE_PROGRAM
        src/main.c src/core/sanitizer_suppressions.c
)

# 2d: worlds seen flat, from the side or from above. Land with gravity and its
# generator, solid blocks, tile maps, generated rooms, flow fields, spreading
# cells, walls of cells, 2D shots and aiming; a 2D camera, vector shapes,
# parallax hills, a star field, video clips from an atlas. Needs: core.
set(NEON_KIT_PART_2D
        src/physics/ground.c src/physics/ground.h src/physics/landgen.c src/physics/landgen.h src/physics/blocks.c src/physics/blocks.h src/physics/tilemap.c src/physics/tilemap.h src/physics/flow.c src/physics/flow.h
        src/physics/mapgen.c src/physics/mapgen.h src/physics/spread.c src/physics/spread.h src/physics/cellwall.c src/physics/cellwall.h src/physics/shots2d.c src/physics/shots2d.h src/physics/aim2d.h
        src/render/camera.c src/render/camera.h src/render/shape.c src/render/shape.h src/render/parallax.c src/render/parallax.h src/render/starfield.c src/render/starfield.h src/render/atlas_clip.c src/render/atlas_clip.h
)

# 3d: anything drawn in perspective through the 2D batch ("projected": sorted
# far to near by render3d/painter3d.h, no depth buffer). Vectors, cameras,
# meshes, clipping, orientation, 3D particles, fog, the sky, lands from a
# height map; 3D collision questions, aiming a falling shot, scattering;
# the HUD pieces that read them (radar, minimap, reticle). Needs: core.
set(NEON_KIT_PART_3D
        src/render3d/view3d.c src/render3d/view3d.h src/render3d/painter3d.c src/render3d/painter3d.h src/render3d/mesh3d.c src/render3d/mesh3d.h src/render3d/billboard.c src/render3d/billboard.h src/render3d/clip3d.c src/render3d/clip3d.h src/render3d/particle3d.c src/render3d/particle3d.h
        src/render3d/orient3d.c src/render3d/orient3d.h src/render3d/mesh3d_oriented.c src/render3d/mesh3d_oriented.h src/render3d/sky3d.c src/render3d/sky3d.h src/render3d/chase3d.c src/render3d/chase3d.h src/render3d/landdraw.c src/render3d/landdraw.h
        src/render3d/fog3d.h src/render3d/shake3d.h
        src/physics/aim3d.c src/physics/aim3d.h src/physics/collide3d.c src/physics/collide3d.h src/physics/heightmap.c src/physics/heightmap.h src/physics/scatter.c src/physics/scatter.h
        src/ui/minimap.c src/ui/minimap.h src/ui/radar.c src/ui/radar.h src/ui/reticle.c src/ui/reticle.h src/ui/blip.h
)

# fps: the first-person kit, for a world you walk through ("depth"). The lit
# depth-buffered pass (with its shadows and detail pictures, and the array
# textures only it loads), posed solid shapes and the world kit's props;
# convex brushes, box traces, movers and the grid that speeds them up; Quake's
# player movement; the walking map, doors, pickups, barrels and walkers, and
# the table that turns their events into a game's.
# Needs: core and 3d.
set(NEON_KIT_PART_FPS
        src/render3d/depth3d.c src/render3d/depth3d_shadow.c src/render3d/depth3d_detail.c src/render3d/depth3d_mesh.c src/render3d/depth3d_cull.c src/render3d/depth3d_lights.c src/render3d/depth3d_terrain.c src/render3d/depth3d_terrain_gpu.c src/render3d/depth3d_water.c src/render3d/depth3d_water_gpu.c src/render3d/shape3d.c src/render3d/props3d.c src/render3d/props3d_build.c src/render3d/props3d_rig.c
        src/render3d/depth3d.h src/render3d/depth3d_shadow.h src/render3d/depth3d_detail.h src/render3d/depth3d_mesh.h src/render3d/depth3d_cull.h src/render3d/depth3d_lights.h src/render3d/depth3d_internal.h src/render3d/depth3d_terrain.h src/render3d/depth3d_terrain_internal.h src/render3d/depth3d_water.h src/render3d/depth3d_water_internal.h src/render3d/shape3d.h src/render3d/props3d.h src/render3d/props3d_parts.h
        src/render/texture_array.c src/render/texture_array.h
        src/physics/brush3d.c src/physics/brush3d.h src/physics/mover3d.c src/physics/mover3d.h src/physics/brushgrid3d.c src/physics/brushgrid3d.h src/physics/pmove3d.c src/physics/pmove3d.h
        src/systems/nav3d.c src/systems/nav3d_flow.c src/systems/nav3d.h src/systems/doors3d.c src/systems/doors3d.h src/systems/pickups3d.c src/systems/pickups3d.h
        src/systems/hazards3d.c src/systems/hazards3d.h src/systems/walker3d.c src/systems/walker3d.h src/systems/events3d.c src/systems/events3d.h
)

# Every game gets every part (for now: a game choosing its parts is a later
# step of docs/RESTRUCTURE_PLAN.md).
set(NEON_KIT_SOURCES ${NEON_KIT_PART_CORE} ${NEON_KIT_PART_2D} ${NEON_KIT_PART_3D} ${NEON_KIT_PART_FPS})
# The engine's own tests (tests/test_<name>.c): built and run once per game,
# because they are compiled with that game's lists.
set(NEON_KIT_TESTS systems achievements physics render3d run helpers parts world3d nav3d depth3d brush3d
        props3d doors3d pickups3d hazards3d walker3d events3d defaults land3d perf lights3d water3d)

# A Debug build optimises the engine's few heavy METHOD files (the lit 3D
# pass and its shapes, which run over every vertex of a 3D frame, and the
# array texture loader's mipmaps): at -O0 with the sanitizers a 3D game on
# them plays at a fraction of its speed. The sanitizers stay on; the rest of
# the engine stays at -O0, to step through. -DNEON_KIT_FAST_DEBUG=OFF puts
# these back to -O0 too (to step through them in a debugger).
option(NEON_KIT_FAST_DEBUG "Optimise the engine's heavy method files in a Debug build" ON)
if(NEON_KIT_FAST_DEBUG)
    set_source_files_properties(
            src/render3d/depth3d.c
            src/render3d/depth3d_detail.c
            src/render3d/depth3d_lights.c
            src/render3d/shape3d.c
            src/render3d/props3d.c
            src/render3d/props3d_build.c
            src/render3d/props3d_rig.c
            src/render/texture_array.c
            PROPERTIES COMPILE_OPTIONS "$<$<CONFIG:Debug>:-O2>")
endif()

option(NEON_SANITIZE "Enable ASan/UBSan in Debug builds" ON)
option(NEON_DEV_CHEATS "Enable developer cheat keys in Debug builds" ON)
# NEON_MEDIA keeps the Debug scenes (NEON_SCENE...) and the snapshot recorder
# (NEON_SNAP...) in a Release build too, so a game's README pictures and clips
# can be recorded at full speed without the sanitizers (tools/capture_media.py).
# Never for a build that is handed out: tools/release/package.sh turns it off.
option(NEON_MEDIA "Keep the Debug scenes and snapshot runs in every build type (for recording media)" OFF)

# --- Settings every target gets ------------------------------------------------
# A CMake 'function' is a block of commands with parameters; 'target' is the
# name it is called with.
function(neon_target_settings target)
    # Warnings: treat the compiler as a teacher. These flags make it point out
    # suspicious code; reading and fixing warnings is one of the fastest ways
    # to learn C.
    target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic
            -Wshadow            # a local variable hides another with the same name
            -Wconversion        # implicit conversions that may lose data (e.g. float -> int)
            -Wno-sign-conversion
            -Wstrict-prototypes # in C, "void f()" means "unknown args"; require "void f(void)"
            -Wmissing-prototypes
            $<$<CONFIG:Release>:-O2>)
    # Sanitizers in Debug builds. AddressSanitizer adds checks around every
    # memory access: using freed memory, reading past the end of an array or
    # leaking memory is reported at once, with the file and line. UBSan does
    # the same for "undefined behaviour" such as signed integer overflow.
    if(NEON_SANITIZE)
        target_compile_options(${target} PRIVATE $<$<CONFIG:Debug>:-fsanitize=address,undefined -fno-omit-frame-pointer>)
        target_link_options(${target} PRIVATE $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
    endif()
    # Dev cheats: Debug builds get developer keys (F9 immortal, F10 skip a
    # wave...). Release builds never contain them: the key bindings and the
    # code that reacts to them are inside #ifdef NEON_DEV_CHEATS.
    if(NEON_DEV_CHEATS)
        target_compile_definitions(${target} PRIVATE $<$<CONFIG:Debug>:NEON_DEV_CHEATS=1>)
    endif()
    # Media builds: core/app.h turns NEON_MEDIA into NEON_DEV_SCENES.
    if(NEON_MEDIA)
        target_compile_definitions(${target} PRIVATE NEON_MEDIA=1)
    endif()
endfunction()

# --- Shaders -----------------------------------------------------------------
# GPU shaders are written in GLSL (assets/shaders/*.vert, *.frag) and compiled
# to SPIR-V, the bytecode Vulkan understands. They are compiled once into
# <build>/shaders/ and copied next to each game (the renderer looks for them
# beside the executable).
set(NEON_SHADERS
        assets/shaders/shape.vert
        assets/shaders/shape.frag
        assets/shaders/flow.frag
        assets/shaders/fullscreen.vert
        assets/shaders/bloom_down.frag
        assets/shaders/bloom_up.frag
        assets/shaders/composite.frag
        assets/shaders/kit_depth3d.vert     # the lit 3D pass (render3d/depth3d.h): named kit_ so no game's can clash
        assets/shaders/kit_depth3d.frag
        assets/shaders/kit_shadow3d.vert
        assets/shaders/kit_shadow3d.frag
        assets/shaders/kit_depth3d_mesh.vert   # retained meshes, instanced (render3d/depth3d_mesh.h)
        assets/shaders/kit_shadow3d_mesh.vert
        assets/shaders/kit_depth3d_terrain.vert   # the ground kept on the GPU (render3d/depth3d_terrain.h)
        assets/shaders/kit_shadow3d_terrain.vert
        assets/shaders/kit_depth3d_water.vert   # water, a sea round the eye (render3d/depth3d_water.h)
        assets/shaders/kit_depth3d_water.frag
)
# Files the shaders above #include (GL_GOOGLE_include_directive, found beside
# the including file): not compiled alone, but a change to one recompiles all.
set(NEON_SHADER_INCLUDES
        assets/shaders/kit_terrain3d.glsl
        assets/shaders/kit_water3d.glsl
)
list(TRANSFORM NEON_SHADER_INCLUDES PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/ OUTPUT_VARIABLE NEON_SHADER_INCLUDE_PATHS)
set(NEON_SHADER_OUTPUTS "")
foreach(shader ${NEON_SHADERS})
    get_filename_component(shader_name ${shader} NAME)
    set(spv ${CMAKE_CURRENT_BINARY_DIR}/shaders/${shader_name}.spv)
    # A custom command reruns only when its DEPENDS file changes, so editing
    # a shader triggers a recompile on the next build.
    add_custom_command(
            OUTPUT  ${spv}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/shaders
            COMMAND ${NEON_SHADER_COMPILER} ${CMAKE_CURRENT_SOURCE_DIR}/${shader} -o ${spv}
            DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${shader} ${NEON_SHADER_INCLUDE_PATHS}
            COMMENT "Compiling shader ${shader_name}"
            VERBATIM)
    list(APPEND NEON_SHADER_OUTPUTS ${spv})
endforeach()
add_custom_target(neon_shaders DEPENDS ${NEON_SHADER_OUTPUTS})

include(tools/release/release_files.cmake)   # neon_release_place: where a game's release files go

enable_testing()
set(NEON_TEST_COMMON tests/test_common.c src/core/sanitizer_suppressions.c)

# --- One game ------------------------------------------------------------------
# Builds the engine with the game in 'dir': a static library (the engine plus
# the game's code: the executable and the tests link the same one, so the
# tests exercise exactly the code that ships), the executable, the tests,
# and a target that copies shaders, data and assets beside them.
function(neon_add_game dir)
    get_filename_component(dir "${dir}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    unset(NEON_GAME_NEEDS_KIT)
    unset(NEON_GAME_GENERATED)        # optional: files the game's own build steps make (full paths), compiled with it
    unset(NEON_GAME_TOOLS)            # optional: the game's own command-line tools (tools/<name>.c), built on request as neon_<id>_<name>
    unset(NEON_GAME_DEFINITIONS)      # optional: compile definitions for the game's code and its tests
    unset(NEON_GAME_ASSET_FOLDERS)    # optional: more folders of assets/ to copy beside the game (besides sprites, backgrounds, music, sfx)
    unset(NEON_GAME_TEST_SOURCES)     # optional: files of the game's own (relative to its folder) linked into EVERY one of its tests: shared helpers
    unset(NEON_GAME_VERSION)          # optional: the game's version (--version, the release's name); default: the top-level project's VERSION
    unset(NEON_GAME_RELEASE_FILES)    # optional: files of the game's own (relative to its folder) put at the top of its release folder: LICENSE...
    unset(NEON_GAME_SHADERS)          # optional: the game's own GLSL shaders (relative to its folder), compiled beside the engine's
    unset(NEON_GAME_TIDY_TESTS)       # optional: ON = the tidy target analyses the game's tests/*.c too (TD-019)
    set(NEON_GAME_DIR ${dir})         # for game.cmake: the game's own folder
    include(${dir}/game.cmake)   # sets NEON_GAME_ID, NEON_GAME_EXE, NEON_GAME_SOURCES, NEON_GAME_TESTS, NEON_GAME_NEEDS_KIT
    # NEON_GAME_NEEDS_KIT documents the engine a game was last built with; it is
    # not a gate (decided 2026-11-30). If it names a newer engine than this one,
    # say so, since a missing header or function may follow; the build goes on.
    if(DEFINED NEON_GAME_NEEDS_KIT AND NEON_GAME_NEEDS_KIT VERSION_GREATER PROJECT_VERSION)
        message(WARNING "${NEON_GAME_ID} was made on Neon Kit ${NEON_GAME_NEEDS_KIT}; this is ${PROJECT_VERSION}. If the build fails, update the engine (CHANGELOG.md).")
    endif()
    set(id ${NEON_GAME_ID})
    set(out ${CMAKE_CURRENT_BINARY_DIR}/${id})
    set(core neon_core_${id})
    list(TRANSFORM NEON_GAME_SOURCES PREPEND ${dir}/)
    # The versions, for --version (core/startup.h) and the release's name:
    # written into the build folder as a header. file(CONFIGURE) rewrites it
    # only when its text changes, so a configure does not rebuild everything.
    # CMAKE_PROJECT_VERSION is the TOP-LEVEL project's: a game in its own
    # repository gets its own version, an example game here the engine's.
    if(NOT DEFINED NEON_GAME_VERSION)
        set(NEON_GAME_VERSION ${CMAKE_PROJECT_VERSION})
    endif()
    file(CONFIGURE OUTPUT ${out}/generated/neon_version.h CONTENT
         "/* Written by CMake (neon_add_game): the versions --version prints. */\n#pragma once\n#define NEON_GAME_VERSION \"${NEON_GAME_VERSION}\"\n#define NEON_KIT_VERSION  \"${PROJECT_VERSION}\"\n")

    # Tuning: the engine's numbers have defaults (src/core/tuning_kit.cfg);
    # the game's data/tuning.cfg holds its own numbers and any defaults it
    # changes. tools/bake_tuning.py checks both against their lists and
    # writes them as C into the build folder, so every build (Release too)
    # plays the files' values. A typo stops the build.
    set(kit_tuning ${CMAKE_CURRENT_SOURCE_DIR}/src/core/tuning_kit_list.h ${CMAKE_CURRENT_SOURCE_DIR}/src/core/tuning_kit.cfg)
    set(tuning_values ${out}/generated/tuning_values.h)
    # (A big game may split its list into game/tuning_list_<part>.h files,
    # included from game/tuning_list.h: the bake must run again when one changes.)
    file(GLOB tuning_lists CONFIGURE_DEPENDS ${dir}/game/tuning_list*.h)
    add_custom_command(
            OUTPUT  ${tuning_values}
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_tuning.py
                    ${dir}/game/tuning_list.h ${dir}/data/tuning.cfg ${tuning_values} ${kit_tuning}
            DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_tuning.py
                    ${tuning_lists} ${dir}/data/tuning.cfg ${kit_tuning}
            COMMENT "Baking ${id}/data/tuning.cfg"
            VERBATIM)

    # Optional lists (game/sfx.def, music.def, actions.def, settings.def): a
    # game may have its own or take the engine's default (src/defaults/game/).
    # The engine's files never find either one directly: "game/sfx.def" finds
    # a one-line WRAPPER written here into the build folder, which includes
    # the game's list if it has one and the default if not. Why: a compiler
    # remembers only the files a source DID include. If "game/sfx.def" were
    # found by search order alone, a list the game adds later would go
    # unnoticed (sfx.c last read the default, which did not change), and the
    # program would mix two lists (TECH_DEBT TD-020). The glob is
    # CONFIGURE_DEPENDS: when one of the four names appears in or leaves the
    # game's folder, the next build re-runs CMake first; the wrapper's text
    # then changes, file(CONFIGURE) rewrites it, and everything that included
    # it is compiled again. (A glob of plain names matches the files present.)
    set(optional_lists sfx.def music.def actions.def settings.def)
    set(optional_patterns ${optional_lists})
    list(TRANSFORM optional_patterns PREPEND ${dir}/game/)
    file(GLOB game_optional_lists CONFIGURE_DEPENDS ${optional_patterns})
    foreach(name ${optional_lists})
        if(${dir}/game/${name} IN_LIST game_optional_lists)
            set(list_file ${dir}/game/${name})
        else()
            set(list_file ${CMAKE_CURRENT_SOURCE_DIR}/src/defaults/game/${name})
        endif()
        file(CONFIGURE OUTPUT ${out}/lists/game/${name} CONTENT
             "/* Written by CMake (neon_add_game): the game's list if it has one, else the engine's default. */\n#include \"${list_file}\"\n")
    endforeach()

    add_library(${core} STATIC ${NEON_KIT_SOURCES} ${NEON_GAME_SOURCES} ${NEON_GAME_GENERATED} ${tuning_values})
    # PUBLIC: anything linking the library also gets these include paths and
    # SDL3. 'src' lets us write #include "core/app.h"; '${dir}' makes
    # "game/world.h" THIS game's; the generated folder holds its tuning values.
    # '${out}/lists' comes BEFORE the game's folder: its game/ holds the
    # wrappers of the four optional lists (above), so "game/sfx.def" is
    # always the wrapper, which names the game's list or the default.
    target_include_directories(${core} PUBLIC src ${out}/lists ${dir} ${out}/generated)
    # Debug builds re-read the SOURCE tree's tuning file (F7), so an edit can
    # be tried at once, before a rebuild bakes it in.
    target_compile_definitions(${core} PRIVATE $<$<CONFIG:Debug>:NEON_TUNING_FILE="${dir}/data/tuning.cfg">
                               $<$<CONFIG:Debug>:NEON_KIT_TUNING_FILE="${CMAKE_CURRENT_SOURCE_DIR}/src/core/tuning_kit.cfg">)
    if(NEON_GAME_DEFINITIONS)
        target_compile_definitions(${core} PUBLIC ${NEON_GAME_DEFINITIONS})   # PUBLIC: the tests get them too
    endif()
    # 'm' is the C maths library (sin, pow, exp...), separate on Linux.
    target_link_libraries(${core} PUBLIC SDL3::SDL3 m)
    neon_target_settings(${core})

    # sanitizer_suppressions.c is compiled straight into each EXECUTABLE, not
    # into the library: a linker only pulls an object file out of a static
    # library when something CALLS a function in it, and nothing calls
    # __lsan_default_suppressions (the sanitizer looks it up itself at exit).
    add_executable(${NEON_GAME_EXE} src/main.c src/core/sanitizer_suppressions.c)
    set(programs ${NEON_GAME_EXE})

    # Tests: the engine's own, then the game's (its tests/ folder). Run with
    # ctest --test-dir build --output-on-failure; each is named <game>.<test>.
    foreach(t ${NEON_KIT_TESTS})
        add_executable(test_${id}_${t} tests/test_${t}.c ${NEON_TEST_COMMON})
        add_test(NAME ${id}.${t} COMMAND test_${id}_${t})
        list(APPEND programs test_${id}_${t})
    endforeach()
    list(TRANSFORM NEON_GAME_TEST_SOURCES PREPEND ${dir}/)
    foreach(t ${NEON_GAME_TESTS})
        add_executable(test_${id}_${t} ${dir}/tests/test_${t}.c ${NEON_GAME_TEST_SOURCES} ${NEON_TEST_COMMON})
        target_include_directories(test_${id}_${t} PRIVATE tests)   # test_common.h
        add_test(NAME ${id}.${t} COMMAND test_${id}_${t})
        list(APPEND programs test_${id}_${t})
    endforeach()

    # The game's own tools (a replay fingerprint, a sound dump...): not built
    # by default: cmake --build build --target neon_<id>_<name>
    foreach(t ${NEON_GAME_TOOLS})
        add_executable(neon_${id}_${t} EXCLUDE_FROM_ALL ${dir}/tools/${t}.c src/core/sanitizer_suppressions.c)
        list(APPEND programs neon_${id}_${t})
    endforeach()

    # What the game needs at run time, copied beside its programs:
    # copy_directory_if_different only copies files that changed, and the
    # target runs on every build, so a replaced file shows up after the next build.
    # The engine's shaders are copied BY NAME (not the whole of <build>/shaders):
    # a file left there by an older build (a game's shader compiled there
    # before 0.26) is never copied over the game's own.
    set(copies COMMAND ${CMAKE_COMMAND} -E make_directory ${out}/shaders
               COMMAND ${CMAKE_COMMAND} -E copy_if_different ${NEON_SHADER_OUTPUTS} ${out}/shaders/
               COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${dir}/data ${out}/data)
    foreach(assets sprites backgrounds music sfx ${NEON_GAME_ASSET_FOLDERS})
        if(EXISTS ${dir}/assets/${assets})
            list(APPEND copies COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${dir}/assets/${assets} ${out}/assets/${assets})
        endif()
    endforeach()
    add_custom_target(neon_assets_${id} ${copies} COMMENT "Copying ${id}'s shaders, data and assets next to its executable")
    add_dependencies(neon_assets_${id} neon_shaders)

    # The game's own shaders (NEON_GAME_SHADERS), compiled to SPIR-V straight
    # into ITS shaders/ folder, beside the engine's: render/shader.h's
    # shader_load finds both by name, and the release takes the folder whole.
    # Each game's go to its own folder, so two games may use the same names;
    # a name of the engine's own is refused (one would hide the other).
    set(game_spvs "")
    foreach(shader ${NEON_GAME_SHADERS})
        get_filename_component(shader_name ${shader} NAME)
        if(shader_name MATCHES "^kit_")
            message(FATAL_ERROR "${id}: NEON_GAME_SHADERS: ${shader_name}: names starting kit_ are the engine's; choose another")
        endif()
        foreach(engine_shader ${NEON_SHADERS})
            get_filename_component(engine_name ${engine_shader} NAME)
            if(shader_name STREQUAL engine_name)
                message(FATAL_ERROR "${id}: NEON_GAME_SHADERS: ${shader_name} is the name of an engine shader; choose another")
            endif()
        endforeach()
        set(spv ${out}/shaders/${shader_name}.spv)
        add_custom_command(
                OUTPUT  ${spv}
                COMMAND ${CMAKE_COMMAND} -E make_directory ${out}/shaders
                COMMAND ${NEON_SHADER_COMPILER} ${dir}/${shader} -o ${spv}
                DEPENDS ${dir}/${shader}
                COMMENT "Compiling ${id}'s shader ${shader_name}"
                VERBATIM)
        list(APPEND game_spvs ${spv})
    endforeach()
    if(game_spvs)
        add_custom_target(neon_shaders_${id} DEPENDS ${game_spvs})
        add_dependencies(neon_assets_${id} neon_shaders_${id})
    endif()

    # A release (tools/release/package.sh): "cmake --install <build>
    # --component <id> --prefix <folder>" puts the game in <folder>/game/ in
    # the layout it has in the build folder (the program, shaders/, data/,
    # assets/) and its release files at the top. The program finds its
    # libraries in <folder>/lib/ (the RPATH, a search path written into the
    # program: $ORIGIN is the program's own folder); the build folder's copy
    # keeps the path CMake gives it.
    set_target_properties(${NEON_GAME_EXE} PROPERTIES INSTALL_RPATH "$ORIGIN/../lib")
    install(TARGETS ${NEON_GAME_EXE} RUNTIME DESTINATION game COMPONENT ${id})
    install(DIRECTORY ${out}/shaders ${out}/data ${out}/assets DESTINATION game COMPONENT ${id} OPTIONAL)
    # The game's own release files keep their paths from its folder
    # (assets/LICENSE goes to <release>/assets/LICENSE), so two of the same
    # name do not meet; tools/release/release_files.cmake has the rule.
    foreach(f ${NEON_GAME_RELEASE_FILES})
        neon_release_place("${f}" ${NEON_GAME_EXE} place)
        if(place MATCHES "^ERROR: (.*)")
            message(FATAL_ERROR "${id}: NEON_GAME_RELEASE_FILES: ${CMAKE_MATCH_1}")
        endif()
        string(REGEX REPLACE "/+$" "" f "${f}")
        if(IS_DIRECTORY ${dir}/${f})
            install(DIRECTORY ${dir}/${f} DESTINATION ${place} COMPONENT ${id})
        elseif(EXISTS ${dir}/${f})
            install(FILES ${dir}/${f} DESTINATION ${place} COMPONENT ${id})
        else()
            message(FATAL_ERROR "${id}: NEON_GAME_RELEASE_FILES: ${f} is not in ${dir}")
        endif()
    endforeach()

    foreach(program ${programs})
        target_link_libraries(${program} PRIVATE ${core})
        set_target_properties(${program} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${out})
        add_dependencies(${program} neon_assets_${id})
        neon_target_settings(${program})
    endforeach()

    # The bake refuses a broken tuning file (unknown name, missing values).
    add_test(NAME ${id}.tuning_bake_rejects COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_tuning.py
             ${dir}/game/tuning_list.h ${CMAKE_CURRENT_SOURCE_DIR}/tests/data/tuning_bad.cfg ${out}/tuning_bad_out.h ${kit_tuning})
    set_tests_properties(${id}.tuning_bake_rejects PROPERTIES WILL_FAIL TRUE)
    # No file or function may grow past the size limits (tools/check_sizes.py).
    add_test(NAME ${id}.sizes COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_sizes.py ${dir})
    # A game's shots file (docs/media/shots.cfg: its README's pictures and
    # clips, tools/capture_media.py) must read cleanly. Only if it has one.
    if(EXISTS ${dir}/docs/media/shots.cfg)
        add_test(NAME ${id}.shots COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/capture_media.py
                 --check ${dir}/docs/media/shots.cfg)
    endif()

    # For the lists below (a function's variables vanish when it returns;
    # a GLOBAL property stays).
    set_property(GLOBAL APPEND PROPERTY NEON_GAME_IDS ${id})
    set_property(GLOBAL APPEND PROPERTY NEON_GAME_FOLDERS ${dir})
    if(NEON_GAME_TIDY_TESTS)
        set_property(GLOBAL APPEND PROPERTY NEON_GAME_TIDY_TEST_FOLDERS ${dir})
    endif()
endfunction()

# A game's release files keep their paths, and none replaces the release's own parts.
add_test(NAME kit.release_files COMMAND ${CMAKE_COMMAND} -DMODULE=${CMAKE_CURRENT_SOURCE_DIR}/tools/release/release_files.cmake
         -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_release_files.cmake)
# The media tool (tools/capture_media.py) reads a shots file as meant and
# refuses each kind of mistake, with no game and no display; the example
# games' shots files (docs/media/shots-<game>.cfg) must read cleanly.
file(GLOB kit_shots ${CMAKE_CURRENT_SOURCE_DIR}/docs/media/shots-*.cfg)
add_test(NAME kit.capture_media COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_capture_media.py ${kit_shots})
# One test of the engine alone: its strings hold no game's words (tools/check_words.py).
add_test(NAME kit.words COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_words.py)
# The engine's parts stay apart: no file includes a header of a part its own
# does not need, and every file in src/ is in exactly one part's list above
# (tools/check_parts.py; --list prints each header's part).
add_test(NAME kit.parts COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_parts.py)
# The documents hold: every relative link in docs/ and the top-level .md files
# resolves, every snippet marked <!-- from: path --> is verbatim in that file,
# and the guide's contents table lists each chapter's titles (tools/check_docs.py).
add_test(NAME kit.docs COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_docs.py)
# Every public header has its entry in the API reference, docs/reference/
# (tools/api_index.py: --write makes the pages again after a change).
add_test(NAME kit.api_reference COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/api_index.py --check)
# The reference's parser reads a made-up header (tests/data/api_fixture.h) as
# meant: comments, groups, #ifdef, macros, inline functions, structs.
add_test(NAME kit.api_index_parse COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_api_index.py)
# tools/new_game.py makes a game repository from each starter (starters/*):
# every file there, no starter name left, a second run refused, and CMake
# configures the new game against this engine (tests/check_new_game.py).
# Only in the engine's own build: a game's build does not test the engine's tools.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    add_test(NAME kit.new_game COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_new_game.py
             --work ${CMAKE_CURRENT_BINARY_DIR}/new_game_check --cmake ${CMAKE_COMMAND}
             --generator ${CMAKE_GENERATOR} --cc ${CMAKE_C_COMPILER})
    set_tests_properties(kit.new_game PROPERTIES TIMEOUT 300)   # about a second: three configures side by side
endif()
# A game's optional list (game/sfx.def) added to a folder that was built
# without it is picked up by the next build, and its removal too (the
# wrappers in neon_add_game; tests/check_optional_lists.py builds one object
# of a copy of the sample game three times).
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    add_test(NAME kit.optional_lists COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_optional_lists.py
             --work ${CMAKE_CURRENT_BINARY_DIR}/optional_lists_check --cmake ${CMAKE_COMMAND}
             --generator ${CMAKE_GENERATOR} --cc ${CMAKE_C_COMPILER})
    set_tests_properties(kit.optional_lists PROPERTIES TIMEOUT 300)   # a configure and three one-file builds
endif()
# The tuning bake reads a list split into parts (tests/data/parts: a list
# that includes one part). The first run must succeed; the second gives a
# file without the part's number and must be refused, which shows the part
# really was read.
set(parts ${CMAKE_CURRENT_SOURCE_DIR}/tests/data/parts)
set(kit_tuning_files ${CMAKE_CURRENT_SOURCE_DIR}/src/core/tuning_kit_list.h ${CMAKE_CURRENT_SOURCE_DIR}/src/core/tuning_kit.cfg)
add_test(NAME kit.tuning_parts COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_tuning.py
         ${parts}/game/tuning_list.h ${parts}/tuning.cfg ${CMAKE_CURRENT_BINARY_DIR}/tuning_parts_out.h ${kit_tuning_files})
add_test(NAME kit.tuning_parts_missing COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_tuning.py
         ${parts}/game/tuning_list.h ${parts}/tuning_missing.cfg ${CMAKE_CURRENT_BINARY_DIR}/tuning_parts_missing_out.h ${kit_tuning_files})
set_tests_properties(kit.tuning_parts_missing PROPERTIES WILL_FAIL TRUE)
# A game's value for one of the engine's numbers replaces the default (the
# rule the tuning split rests on): the script bakes such a file and reads
# the result.
list(GET kit_tuning_files 0 kit_tuning_list)
list(GET kit_tuning_files 1 kit_tuning_cfg)
add_test(NAME kit.tuning_override COMMAND ${CMAKE_COMMAND} -DPYTHON=${Python3_EXECUTABLE}
         -DBAKE=${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_tuning.py -DLIST=${parts}/game/tuning_list.h -DCFG=${parts}/tuning_override.cfg
         -DOUT=${CMAKE_CURRENT_BINARY_DIR}/tuning_override_out.h -DKIT_LIST=${kit_tuning_list} -DKIT_CFG=${kit_tuning_cfg}
         -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_tuning_override.cmake)

foreach(game ${NEON_GAMES})
    neon_add_game(${game})
endforeach()
get_property(NEON_GAME_IDS GLOBAL PROPERTY NEON_GAME_IDS)
get_property(NEON_GAME_FOLDERS GLOBAL PROPERTY NEON_GAME_FOLDERS)
list(GET NEON_GAME_IDS 0 NEON_FIRST_GAME)

# The engine's synth sounds as WAV files, to listen to. Not built by default:
# cmake --build build --target neon_sfx_dump
add_executable(neon_sfx_dump EXCLUDE_FROM_ALL tools/sfx_dump.c src/core/sanitizer_suppressions.c)
target_link_libraries(neon_sfx_dump PRIVATE neon_core_${NEON_FIRST_GAME})
neon_target_settings(neon_sfx_dump)

# --- Static analysis -----------------------------------------------------------
# clang-tidy with the project's .clang-tidy (not part of the normal build: it
# takes a while). Run: cmake --build build --target tidy
find_program(CLANG_TIDY clang-tidy)
if(CLANG_TIDY)
    file(GLOB_RECURSE NEON_TIDY_SOURCES CONFIGURE_DEPENDS
         ${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.c ${CMAKE_CURRENT_SOURCE_DIR}/src/render/*.c
         ${CMAKE_CURRENT_SOURCE_DIR}/src/audio/*.c ${CMAKE_CURRENT_SOURCE_DIR}/src/systems/*.c
         ${CMAKE_CURRENT_SOURCE_DIR}/src/states/*.c ${CMAKE_CURRENT_SOURCE_DIR}/src/input/*.c
         ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/*.c ${CMAKE_CURRENT_SOURCE_DIR}/src/physics/*.c
         ${CMAKE_CURRENT_SOURCE_DIR}/src/render3d/*.c)
    foreach(folder ${NEON_GAME_FOLDERS})
        file(GLOB game_sources CONFIGURE_DEPENDS ${folder}/game/*.c)
        list(APPEND NEON_TIDY_SOURCES ${game_sources})
    endforeach()
    # The tests too (TD-019): the engine's (tests/; built once for each game, and clang-tidy reads a file once for
    # every way compile_commands.json builds it) and those of each game whose game.cmake sets NEON_GAME_TIDY_TESTS
    # (on purpose optional: a game whose tests were never analysed keeps a clean tidy run until it opts in).
    get_property(NEON_GAME_TIDY_TEST_FOLDERS GLOBAL PROPERTY NEON_GAME_TIDY_TEST_FOLDERS)
    foreach(folder ${NEON_GAME_TIDY_TEST_FOLDERS})
        file(GLOB game_tests CONFIGURE_DEPENDS ${folder}/tests/*.c)
        list(APPEND NEON_TIDY_SOURCES ${game_tests})
    endforeach()
    file(GLOB kit_test_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.c)
    list(APPEND NEON_TIDY_SOURCES ${kit_test_sources})
    # The vendored stb_vorbis is compiled in its own file: not ours to analyse.
    list(FILTER NEON_TIDY_SOURCES EXCLUDE REGEX "stb_vorbis_impl\\.c$")
    # Many files at once: the list goes to xargs, which runs NEON_TIDY_JOBS clang-tidy processes side by side
    # (default: the machine's threads less two). xargs fails if any of them does, so the target still fails on a warning.
    cmake_host_system_information(RESULT NEON_HOST_THREADS QUERY NUMBER_OF_LOGICAL_CORES)
    set(NEON_TIDY_DEFAULT_JOBS 1)
    if(NEON_HOST_THREADS GREATER 2)
        math(EXPR NEON_TIDY_DEFAULT_JOBS "${NEON_HOST_THREADS} - 2")
    endif()
    set(NEON_TIDY_JOBS ${NEON_TIDY_DEFAULT_JOBS} CACHE STRING "clang-tidy processes run side by side by the tidy target")
    string(REPLACE ";" "\n" NEON_TIDY_LIST "${NEON_TIDY_SOURCES}")
    file(WRITE ${CMAKE_BINARY_DIR}/tidy_sources.txt "${NEON_TIDY_LIST}\n")
    add_custom_target(tidy
            # -include strings.h: under analysis SDL maps SDL_strcasecmp to strcasecmp
            COMMAND xargs -P ${NEON_TIDY_JOBS} -n 2 ${CLANG_TIDY} -p ${CMAKE_BINARY_DIR} --quiet --extra-arg=-includestrings.h
                    < ${CMAKE_BINARY_DIR}/tidy_sources.txt
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            COMMENT "clang-tidy, ${NEON_TIDY_JOBS} at a time (settings in .clang-tidy)")
endif()
