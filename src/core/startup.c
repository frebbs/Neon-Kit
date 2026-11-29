/* =============================================================================
 * core/startup.c: see startup.h
 *
 * The messages are a table indexed by the failure (one row each): what went
 * wrong, why that usually happens, what to try. startup_format glues a row,
 * the details and the log's place together with SDL_snprintf into a buffer
 * the caller owns, so nothing here allocates memory.
 * ============================================================================= */

#include "core/startup.h"

#include <stdio.h>          /* printf, fputs */
#include <SDL3/SDL.h>
#include "core/words.h"     /* GAME_WINDOW_NAME (through game/game_info.h) */
#include "neon_version.h"   /* NEON_GAME_VERSION, NEON_KIT_VERSION (written by CMake) */

/* The start-up's state. 'static' at file level: private to this file, and
 * alive for the whole program (not on any function's stack). */
static StartupFailure g_failure = STARTUP_OK;
static char           g_detail[512];      /* a COPY: SDL's error text changes with the next call */
static int            g_check_frames = 0; /* frames a --check run still has to draw; 0: not a check */
static bool           g_check = false;

enum { CHECK_DEFAULT_FRAMES = 120 };

typedef struct StartupText {
    const char *what;   /* one sentence */
    const char *why;    /* the usual causes */
    const char *todo;   /* what to try, one per line */
} StartupText;

/* Indexed by (failure - STARTUP_NO_DISPLAY). */
static const StartupText TEXTS[] = {
    [0] = {   /* STARTUP_NO_DISPLAY, the first */
        "No desktop was found to open a window on.",
        "It was started outside a desktop session: over SSH, from a text console, or with neither\n"
        "WAYLAND_DISPLAY nor DISPLAY set.",
        "- Start it from a terminal or a file manager inside your desktop (Wayland or X11).\n"
        "- Over SSH, start it on the computer's own desktop instead." },
    [STARTUP_SDL - STARTUP_NO_DISPLAY] = {
        "SDL, the library that opens the window and plays sound, could not start.",
        "A part of the desktop it needs is missing, or the folder of the download is incomplete.",
        "- Keep the lib/ folder next to the launcher: extract the whole download again.\n"
        "- Try the other display system: SDL_VIDEO_DRIVER=x11 (or =wayland) before the command." },
    [STARTUP_WINDOW - STARTUP_NO_DISPLAY] = {
        "The window could not be opened.",
        "The display system refused it (an unusual compositor, a remote session, no Vulkan surface).",
        "- Try the other display system: SDL_VIDEO_DRIVER=x11 (or =wayland) before the command.\n"
        "- Update the graphics driver." },
    [STARTUP_NO_GPU - STARTUP_NO_DISPLAY] = {
        "No graphics card with Vulkan was found. The game draws with Vulkan.",
        "The Vulkan driver for the graphics card is not installed, the card is too old for Vulkan,\n"
        "or this is a virtual machine without 3D acceleration.",
        "- Install the Vulkan loader and the driver for your card:\n"
        "    Ubuntu, Debian, Mint:  sudo apt install libvulkan1 mesa-vulkan-drivers\n"
        "    Fedora:                sudo dnf install vulkan-loader mesa-vulkan-drivers\n"
        "    Arch, Manjaro:         sudo pacman -S vulkan-icd-loader and vulkan-radeon, vulkan-intel or nvidia-utils\n"
        "    NVIDIA's own driver:   install its Vulkan part with it (nvidia-utils, libnvidia-gl)\n"
        "- Then 'vulkaninfo --summary' (package vulkan-tools) should list the card." },
    [STARTUP_SWAPCHAIN - STARTUP_NO_DISPLAY] = {
        "The graphics card was found but cannot draw into the window.",
        "The driver and the display system do not agree (an old driver, a remote or nested session).",
        "- Update the graphics driver.\n"
        "- Try the other display system: SDL_VIDEO_DRIVER=x11 (or =wayland) before the command." },
    [STARTUP_FILES - STARTUP_NO_DISPLAY] = {
        "A file that comes with the game is missing.",
        "The download was extracted only in part, or files were moved out of its folder.",
        "- Extract the whole download again and start the game from that folder,\n"
        "  keeping its folders (game/, lib/) together." },
    [STARTUP_RENDERER - STARTUP_NO_DISPLAY] = {
        "The graphics card could not set up the game's drawing.",
        "The driver does not support something the game needs, or it ran out of memory.",
        "- Update the graphics driver.\n"
        "- Close other programs that use the graphics card, and try again." },
};

StartupCommand startup_parse_args(int argc, char **argv)
{
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (SDL_strcmp(arg, "--version") == 0) {
            printf("%s %s (Neon Kit %s)\n", GAME_WINDOW_NAME, NEON_GAME_VERSION, NEON_KIT_VERSION);
            return STARTUP_EXIT_OK;
        }
        if (SDL_strcmp(arg, "--check") == 0) {
            g_check = true;
            g_check_frames = CHECK_DEFAULT_FRAMES;
            /* An optional number after it: how many frames. */
            if (i + 1 < argc && SDL_atoi(argv[i + 1]) > 0) g_check_frames = SDL_atoi(argv[++i]);
            continue;
        }
        const bool help = SDL_strcmp(arg, "--help") == 0 || SDL_strcmp(arg, "-h") == 0;
        if (!help) fprintf(stderr, "Unknown argument: %s\n", arg);
        printf("%s %s\n"
               "  --version    print the version and quit\n"
               "  --check [N]  start, draw N frames (120), quit: exit code 0 means it runs here\n"
               "  --help       this text\n", GAME_WINDOW_NAME, NEON_GAME_VERSION);
        return help ? STARTUP_EXIT_OK : STARTUP_EXIT_USAGE;
    }
    return STARTUP_RUN;
}

bool startup_check_requested(void) { return g_check; }

bool startup_check_frame(void)
{
    if (!g_check) return false;
    if (g_check_frames > 0) g_check_frames--;
    return g_check_frames == 0;
}

void startup_fail(StartupFailure what, const char *detail)
{
    if (g_failure != STARTUP_OK || what == STARTUP_OK) return;   /* the first reason is the real one */
    g_failure = what;
    /* SDL_strlcpy copies at most sizeof g_detail - 1 characters and always
     * ends the copy with '\0'. */
    SDL_strlcpy(g_detail, detail ? detail : "", sizeof g_detail);
}

bool startup_display_missing(const char *wayland, const char *x11)
{
    return (wayland == NULL || wayland[0] == '\0') && (x11 == NULL || x11[0] == '\0');
}

void startup_fail_sdl_init(const char *detail)
{
    const bool none = startup_display_missing(SDL_getenv("WAYLAND_DISPLAY"), SDL_getenv("DISPLAY"));
    startup_fail(none ? STARTUP_NO_DISPLAY : STARTUP_SDL, detail);
}

StartupFailure startup_failure(void) { return g_failure; }

size_t startup_format(StartupFailure what, const char *game, const char *detail,
                      const char *log_file, char *out, size_t size)
{
    if (out == NULL || size == 0) return 0;
    const int row = (int)what - (int)STARTUP_NO_DISPLAY;
    const int rows = (int)(sizeof TEXTS / sizeof TEXTS[0]);   /* elements = bytes of the array / bytes of one */
    const StartupText general = {
        "It stopped while starting.", "The log says what it was doing.",
        "- Start it from a terminal to read the log, and report the problem with it." };
    const StartupText *t = (row >= 0 && row < rows) ? &TEXTS[row] : &general;
    const bool has_detail = detail != NULL && detail[0] != '\0';
    const bool has_log = log_file != NULL && log_file[0] != '\0';
    int len = SDL_snprintf(out, size, "%s could not start. %s\n\nWhy this happens:\n%s\n\nWhat to try:\n%s\n%s%s%s%s%s",
                           game ? game : "The game", t->what, t->why, t->todo,
                           has_detail ? "\nDetails: " : "", has_detail ? detail : "",
                           has_log ? "\nThe full log: " : "\nStart it from a terminal to read its full log.",
                           has_log ? log_file : "", "\n");
    if (len < 0) {
        out[0] = '\0';
        return 0;
    }
    /* SDL_snprintf returns the length it WANTED: cut to what fitted. */
    return (size_t)len < size ? (size_t)len : size - 1;
}

int startup_report(void)
{
    char text[3072];
    startup_format(g_failure, GAME_WINDOW_NAME, g_detail, SDL_getenv("NEON_LOG_FILE"), text, sizeof text);
    fputs(text, stderr);
    /* A message box needs no GPU, so it works for every reason but the
     * missing desktop (where it simply fails). SDL may show it before
     * SDL_Init or after SDL_Quit. */
    const char *no_dialog = SDL_getenv("NEON_NO_DIALOG");
    if (!g_check && (no_dialog == NULL || no_dialog[0] == '\0') && g_failure != STARTUP_NO_DISPLAY) {
        char title[128];
        SDL_snprintf(title, sizeof title, "%s could not start", GAME_WINDOW_NAME);
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, text, NULL);
    }
    return g_failure == STARTUP_OK ? 1 : (int)g_failure;
}

void startup_reset(void)
{
    g_failure = STARTUP_OK;
    g_detail[0] = '\0';
    g_check = false;
    g_check_frames = 0;
}
