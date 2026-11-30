# =============================================================================
# game.cmake: what this game adds to the build
#
# The engine's CMakeLists.txt includes this file from every game folder it
# builds (NEON_GAMES). A game says here what it is called and which source
# files it has; the engine does the rest (ARCHITECTURE.md, docs/MAKING_A_GAME.md).
# =============================================================================

# A short id (letters, digits, _): the game's folder in the build tree and
# the prefix of its test names.
set(NEON_GAME_ID starter_2d)

# The executable's name.
set(NEON_GAME_EXE neon_starter_2d)

# The game's own code, relative to this folder. YOUR GAME: new .c files go in this list.
set(NEON_GAME_SOURCES
        game/world.c
        game/world_draw.c
        game/demo_bot.c
        game/backdrop.c
        game/ship.c
        game/howto_pages.c
        game/dev.c
)

# The oldest engine version this game builds with. The build stops with a
# clear message on an older engine; CHANGELOG.md says what each version
# changed for a game.
set(NEON_GAME_NEEDS_KIT 0.30)

# The game's own tests (tests/test_<name>.c in this folder).
set(NEON_GAME_TESTS starter_2d)

# The tidy target analyses this game's tests too (tests/*.c), not only game/.
set(NEON_GAME_TIDY_TESTS ON)
