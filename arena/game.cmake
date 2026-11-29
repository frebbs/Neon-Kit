# =============================================================================
# arena/game.cmake: what the ARENA game adds to the build
#
# The engine's CMakeLists.txt includes this file from every game folder it
# builds (NEON_GAMES). A game says here what it is called and which source
# files it has; the engine does the rest.
# =============================================================================

# A short id (letters, digits, _): the game's folder in the build tree
# (<build>/arena/) and the prefix of its test names (arena.systems...).
set(NEON_GAME_ID arena)

# The executable's name.
set(NEON_GAME_EXE neon_arena)

# The game's own code, relative to this folder. New .c files go in this list.
set(NEON_GAME_SOURCES
        game/world.c
        game/world_enemies.c
        game/world_objects.c
        game/world_draw.c
        game/scenery.c
        game/demo_bot.c
        game/backdrop.c
        game/ship.c
        game/howto_pages.c
)

# The oldest engine version this game builds with (CMakeLists.txt's project
# VERSION). The build stops with a clear message on an older engine;
# CHANGELOG.md says what each version changed for a game.
set(NEON_GAME_NEEDS_KIT 0.6)

# The game's own tests (tests/test_<name>.c in this folder).
set(NEON_GAME_TESTS arena)

# The tidy target analyses this game's tests too (tests/*.c), not only game/.
set(NEON_GAME_TIDY_TESTS ON)
