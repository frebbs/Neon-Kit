# =============================================================================
# sample/game.cmake: what the SAMPLE GAME adds to the build
#
# The engine's CMakeLists.txt includes this file from every game folder it
# builds (NEON_GAMES). A game says here what it
# is called and which source files it has; the kit does the rest. A new game
# starts as a copy of this folder with its own names.
# =============================================================================

# A short id (letters, digits, _): the game's folder in the build tree
# (<build>/sample/) and the prefix of its test names (sample.systems...).
set(NEON_GAME_ID sample)

# The executable's name.
set(NEON_GAME_EXE neon_sample)

# The game's own code, relative to this folder. New .c files go in this list.
set(NEON_GAME_SOURCES
        game/world.c
        game/world_draw.c
        game/demo_bot.c
        game/art.c
        game/backdrop.c
        game/difficulty.c
        game/mode.c
        game/ship.c
        game/howto_pages.c
)

# The game's own tests (tests/test_<name>.c in this folder).
set(NEON_GAME_TESTS sample)
