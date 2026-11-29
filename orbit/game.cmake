# =============================================================================
# orbit/game.cmake: what NEON ORBIT adds to the build
#
# The engine's CMakeLists.txt includes this file from every game folder it
# builds (NEON_GAMES). Neon Orbit is the engine's 3D example: a fighter that
# flies every way (yaw, pitch and roll) round a ring station, so it uses
# render3d (the rolling camera, oriented meshes, clipping, 3D particles),
# collide3d, aim3d, the weapon rack, spread, the inventory, speech, the HUD
# anchors, the mouse (look and wheel), analog triggers and the game's own
# actions and settings. See docs/MAKING_A_GAME.md.
# =============================================================================

# A short id (letters, digits, _): the game's folder in the build tree
# (<build>/orbit/) and the prefix of its test names (orbit.systems...).
set(NEON_GAME_ID orbit)

# The executable's name.
set(NEON_GAME_EXE neon_orbit)

# The game's own code, relative to this folder. New .c files go in this list.
set(NEON_GAME_SOURCES
        game/world.c
        game/flight.c
        game/station.c
        game/foes.c
        game/rocks.c
        game/arms.c
        game/loot.c
        game/shapes.c
        game/sky.c
        game/scene_draw.c
        game/hud_draw.c
        game/demo_bot.c
        game/dev.c
        game/backdrop.c
        game/ship.c
        game/howto_pages.c
)

# The oldest engine version this game builds with: 0.16 draws clipped lines
# and particles through a camera that rolls (render3d/clip3d.h, particle3d.h).
set(NEON_GAME_NEEDS_KIT 0.16)

# The game's own tests (tests/test_<name>.c in this folder).
set(NEON_GAME_TESTS orbit orbit_parts)

# The tidy target analyses this game's tests too (tests/*.c), not only game/.
set(NEON_GAME_TIDY_TESTS ON)
