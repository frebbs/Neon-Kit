# =============================================================================
# game.cmake: what this game adds to the build
#
# The engine's CMakeLists.txt includes this file from every game folder it
# builds (NEON_GAMES). Begun from the engine's "3D depth" starter
# (starters/depth): first person on foot through a room and a yard made of
# brushes, drawn by the engine's lit, depth-buffered pass
# (render3d/depth3d.h), with the 3D world kit's door, key, pickup, barrels
# and walkers. The engine's halls/ is the full example of the kind.
# =============================================================================

# A short id (letters, digits, _): the build folder and the tests' prefix.
set(NEON_GAME_ID starter_depth)

# The executable's name.
set(NEON_GAME_EXE neon_starter_depth)

# The game's own code, relative to this folder. New .c files go in this list.
set(NEON_GAME_SOURCES
        game/world.c
        game/level.c
        game/world_draw.c
        game/scene_draw.c
        game/demo_bot.c
        game/backdrop.c
        game/ship.c
        game/howto_pages.c
        game/dev.c
)

# The oldest engine version this game builds with (the world kit came in 0.28).
set(NEON_GAME_NEEDS_KIT 0.30)

# The game's own tests (tests/test_<name>.c in this folder).
set(NEON_GAME_TESTS starter_depth)

# The tidy target analyses this game's tests too (tests/*.c), not only game/.
set(NEON_GAME_TIDY_TESTS ON)
