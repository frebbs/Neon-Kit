# =============================================================================
# halls/game.cmake: what NEON HALLS adds to the build
#
# The engine's CMakeLists.txt includes this file from every game folder it
# builds (NEON_GAMES). Neon Halls is the engine's example of the 3D WORLD
# KIT: a short first-person walk through brush rooms and a courtyard, with
# a locked door and its key, pickups, explosive barrels, walkers and trees,
# lit by render3d/depth3d.h. See docs/guide/3d-world-kit.md.
# =============================================================================

set(NEON_GAME_ID halls)
set(NEON_GAME_EXE neon_halls)

set(NEON_GAME_SOURCES
        game/world.c
        game/combat.c
        game/level.c
        game/world_draw.c
        game/scene_draw.c
        game/depth_demo.c
        game/lights_demo.c
        game/water_demo.c
        game/hud_draw.c
        game/demo_bot.c
        game/dev.c
        game/backdrop.c
        game/ship.c
        game/howto_pages.c
)

# The oldest engine version this game builds with: the world kit
# (render3d/props3d.h, systems/doors3d.h, pickups3d.h, hazards3d.h,
# walker3d.h) comes with the version after 0.27.
set(NEON_GAME_NEEDS_KIT 0.28)

# The game's own tests (tests/test_<name>.c in this folder).
set(NEON_GAME_TESTS halls)

# The tidy target analyses this game's tests too (tests/*.c), not only game/.
set(NEON_GAME_TIDY_TESTS ON)
