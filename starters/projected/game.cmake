# =============================================================================
# game.cmake: what this game adds to the build
#
# The engine's CMakeLists.txt includes this file from every game folder it
# builds (NEON_GAMES). A game says here what it is called and which source
# files it has; the engine does the rest. This folder is the engine's
# "projected 3D" starter: a 3D world drawn through the 2D batch in
# perspective (render3d/view3d.h, painter3d.h, mesh3d.h, clip3d.h), far
# things first, with no depth buffer. See docs/MAKING_A_GAME.md.
# =============================================================================

# A short id (letters, digits, _): the game's folder in the build tree
# (<build>/<id>/) and the prefix of its test names (<id>.systems...).
set(NEON_GAME_ID starter_projected)

# The executable's name.
set(NEON_GAME_EXE neon_starter_projected)

# The game's own code, relative to this folder. New .c files go in this list.
# YOUR GAME: add your own .c files here.
set(NEON_GAME_SOURCES
        game/world.c
        game/scene_draw.c
        game/demo_bot.c
        game/backdrop.c
        game/ship.c
        game/howto_pages.c
        game/dev.c
)

# The oldest engine version this game builds with (CMakeLists.txt's project
# VERSION); CHANGELOG.md says what each version changed for a game.
set(NEON_GAME_NEEDS_KIT 0.28)

# The game's own tests (tests/test_<name>.c in this folder).
set(NEON_GAME_TESTS starter_projected)

# The tidy target analyses this game's tests too (tests/*.c), not only game/.
set(NEON_GAME_TIDY_TESTS ON)
