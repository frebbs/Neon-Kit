@NAME@ @VERSION@ for Linux (@ARCH@)
====================================

TO PLAY
  Open a terminal in this folder and run:   ./@SLUG@
  or double-click "@SLUG@" in a file manager (choose "Run" or "Execute" if it asks).
  Keep the folder together: the launcher starts game/@EXE@ with the library in lib/.

WHAT IT NEEDS
  - a 64-bit Intel or AMD PC
  - a graphics card with Vulkan, and its Vulkan driver
      Ubuntu, Debian, Mint:  sudo apt install libvulkan1 mesa-vulkan-drivers
      Fedora:                sudo dnf install vulkan-loader mesa-vulkan-drivers
      Arch, Manjaro:         sudo pacman -S vulkan-icd-loader and vulkan-radeon, vulkan-intel or nvidia-utils
      (NVIDIA's own driver brings its Vulkan part with it.)
  - a desktop on Wayland or X11
  - glibc @MIN_GLIBC@ or newer: Ubuntu 22.04, Debian 12, Fedora 36 and newer distributions
  Nothing has to be installed for the game itself; it writes nothing into this folder.

IF IT DOES NOT START
  It says why and what to try. To test this computer without playing:
      ./@SLUG@ --check        (exit code 0: it runs here)
  The last run's log:  ~/.local/state/@ID@/last-run.log
  'vulkaninfo --summary' (package vulkan-tools) shows whether Vulkan works.

WHERE IT KEEPS THINGS
  Settings, scores and achievements:  ~/.local/share/@SAVE_DIR@/
  To remove the game, delete this folder and that one.

INSIDE
  @SLUG@        the launcher (a shell script)
  game/         the program and its shaders, data and assets
  lib/          SDL @SDL_VERSION@ (zlib licence)
  licenses/     the licences of the engine and of SDL
  VERSION       what this build is

Made with Neon Kit @KIT_VERSION@ and SDL @SDL_VERSION@.
