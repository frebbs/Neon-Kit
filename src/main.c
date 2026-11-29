/* =============================================================================
 * main.c: program entry point
 *
 * main() is deliberately tiny. It reads the command line, creates the App,
 * runs it and shuts it down. All the real work lives in modules under src/.
 * When the start fails, core/startup.h says why to the player (stderr and a
 * message box) and gives the exit code for that reason.
 * ============================================================================= */

#include <stdio.h>            /* printf */
#include "core/app.h"
#include "core/startup.h"
#include "game/game_info.h"   /* the game's name */

/* SDL_main.h lets SDL adapt the entry point to each platform. On Linux it
 * changes almost nothing, but SDL3 expects it to be included in the file that
 * defines main(). */
#include <SDL3/SDL_main.h>

int main(int argc, char *argv[])
{
    /* --version, --help and --check (core/startup.h). 'argv' is an array of
     * 'argc' pointers to the words of the command line, owned by the C
     * runtime: we only read them. */
    const StartupCommand command = startup_parse_args(argc, argv);
    if (command == STARTUP_EXIT_OK) return 0;
    if (command == STARTUP_EXIT_USAGE) return 2;

    /* 'app' is a LOCAL variable, so it lives on the stack. Its memory is
     * reserved when main() starts and released automatically when main()
     * returns. We give the other functions its ADDRESS (&app) so they all work
     * on this one App rather than on copies of it. */
    App app;

    if (!app_init(&app, GAME_WINDOW_NAME)) {
        return startup_report();   /* a non-zero exit code tells the shell something went wrong */
    }

    app_run(&app);
    app_shutdown(&app);
    if (startup_check_requested()) printf("%s: check passed\n", GAME_WINDOW_NAME);
    return 0;
}
