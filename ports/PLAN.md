# Sunset Riders on every platform: what it takes, and in what order

This repository is the port of the decompilation (github.com/cheviman/sunset-decomp): a clone of it with its
history, as simpsons-port is of simpsons-decomp and tmnt-port of tmntarcade-decomp. What changes the decompilation
(src/, symbols.txt, sound_symbols.txt, tools/, runtime/ and the core) is done there and merged here ("Merge
sunset-decomp: ..."); this repository adds console/, the ports, their documents and the CI.

It builds two games from the same C:

- **Sunset Riders Arcade**: the decompiled game as it is, the same frame by frame as the reference (the coins, the
  test mode, the four players, the EEPROM), on every platform.
- **Sunset Riders: Most Wanted Edition**: the console version, the game made for playing at home (console/PLAN.md).

Sebas, 10-12-2026: "quiero que le hagamos el mismo tratamiento de port que el de los simpsons", and on the base:
"Sí, base de TMNT". So:

- **The shell is tmnt-port's**: `ports/sdl` on SDL 3 (3.4.20, pinned by its tar's SHA-256), `port_sdl.h`,
  `sdl2_layer.h` for the Anbernic, the Raspberry Pi, iOS. tmnt-port is the same CPU (a 68000 whose program runs in
  tasks: `runtime/src/tasks.c` is the same file, with its aarch64, ARM32 and Apple paths) and the same board family
  (the K052109, the YM2151, four players on one board).
- **What the port offers is simpsons-port's**: the console version's features (console/PLAN.md), the packages and
  makers, the players' reports already answered there (issues 2 to 45).
- Their folders are read, never run or changed from here.

## What the decompilation gives today (a3e6d78, 10-12-2026)

- `ssriders` (ports/sdl/main.c, 480 lines): the game in a window on SDL 3, the keyboard and four game controllers,
  `--script`, the hashes; the factory EEPROM at every start (nothing is kept).
- `ssriders_game_headless` (the decompiled program) and `kref` (the reference on MAME's CPU and chips).
- The assets come from the Python tools (`data_assets.py`, `graphics_assets.py`, `sound_assets.py`,
  `sound_data_assets.py`, `eeprom_assets.py`) and the game loads the folder (`runtime/src/assets.c`,
  `assets_graphics.c`, `assets_sound.c`); `--assets-check` compares them with the ROM set. Nothing yet says that
  no executable holds a byte of the ROM set: the decomp has no `tools/rom_in_executables.py` (A1).
- `CONSOLE_ORIGINAL(name)` in `runtime/include/game/support.h` (under `SSRIDERS_CONSOLE`).
- The 22 scenarios identical in state, picture and sound; the picture is 288 x 224 (tmnt2.cpp's screen).

## A. The base

### A0. The clone
- [x] The clone, its remotes (`origin` cheviman/sunset-port, `upstream` cheviman/sunset-decomp, `local-decomp`
      D:/vs-cheviman/sunset-decomp), the core on its `ssriders` branch (b66f564), `lan` (arcade-lan ad5dfe7, as
      tmnt-port and simpsons-port), `rom/`, `assets/`, SDL 3 in `build/downloads/sdl3`, the references in
      `build/frames/scenarios` and `build/sound` (10-12-2026).
- [x] It builds and runs as in the decompilation (MSVC, `build/frames`, frame timing): the 22 scenarios identical
      in state, picture and sound (`check_scenarios.py --native-only --video --sound --jobs 8`, 10-12-2026).
- [x] `.gitignore`: `local/` (Sebas's pictures: `icon_cormano.png`, `banner_cormano.jpg`,
      `chevimanports_logo.png`), the kits when the CI makes them.
- [ ] The repository on GitHub (cheviman/sunset-port): Sebas's to make, empty.

### A1. What the decompilation does for the port (in sunset-decomp, merged here)
- [ ] `tools/rom_in_executables.py` (simpsons-decomp's 0.2.0, with Sunset's regions: the 68000's program, the
      Z80's, the tiles, the sprites, the samples, the EEPROM): no stretch of the ROM set in any of the games.
- [ ] The first run in C, as simpsons-decomp's: the layout the Python tools write, read by C
      (`runtime/src/assets_layout.c`), the pack (`ssriders.assets`, `runtime/src/assets_pack.c`) and a check that
      the pack written, read back and made from the ROM set are the same bytes (`ssriders_assets_check`).
- [ ] The screen's edges by name (`PAST_LEFT`, `PAST_RIGHT`, `SCREEN_SPAN`, `X_BETWEEN` in support.h, with
      `screen_more_left` and `screen_more_right` for a wider screen, 0 on the board), as simpsons-decomp ce5a2e6 and
      tmntarcade-decomp 9fe8856: WIDE's base.
- [ ] The video measured by parts (`runtime/src/video.c`, timers around each layer, the sprites, the palette and the
      colours, under an `#ifdef` taken out after): a slow device's frame (the Switch, 6 to 8 times slower than a
      PC) must fit. Only then made faster, as Simpsons' issue 21 (a tile's row at a time, a layer with one scroll a
      tile at a time), with the differential test against the old video.
- [ ] The tasks on every device: `runtime/src/tasks.c` is tmnt-port's (Windows fibers, its own switch on aarch64
      and ARM32, ucontext on Apple's systems); the scenarios under qemu-arm (ARM32), and iOS's "A task could not be
      created" to watch on the simulator.

### A2. The port's shell, from tmnt-port (`TMNT_` -> `SSRIDERS_`)
- [ ] `ports/sdl/main.c` around Sunset's `game.h` and board (`ssriders/machine.h`), the decomp's window replaced.
- [ ] Controls (`ports/sdl/controls.c`, `controls.ini`), the mappings built in (`ports/sdl/controllerdb`,
      `embed.cmake`), a game controller before a TV's remote.
- [ ] The window's first run (`ports/sdl/first_run.c`, `letters.c`, the font), `.zip` and `.7z` (simpsons-port's
      `rom_set_7z.c` and the LZMA SDK).
- [ ] The EEPROM kept (`ssriders.nv`): the arcade's settings and high scores between sessions.
- [ ] The icons from Sebas's pictures (`local/icon_cormano.png`, 256 x 256; the Android TV banner from
      `local/banner_cormano.jpg`, 473 x 300).
- [ ] The Recomp Standards simpsons-port has: the logs of the last three runs, `portable.txt`, the ini explained,
      high-DPI on Windows, `--game` and `--prepare`, `recomplauncher.json`, the arcade's quit with Back and Start.
- [ ] CMake: Release by default, `ssriders` (Sunset Riders Arcade), `ssriders_console`, `ssriders_package`,
      `SSRIDERS_STATIC_SDL`, the version and `SSRIDERS_VERSION_SUFFIX`.
- [ ] The headless for the port: `--actions`, `--script`, `--video-dump`, `--wide`, `--wide-check`,
      `--wide-hashes`, `--arcade-start`.
- [ ] The documents: the port's `README.md` (the player first), `docs/port.md`, `docs/package/README.txt`,
      `licenses/`.
- [ ] No frames left out on a slow device (Sebas on tmnt-port, 20-11-2026: "acordate, nada de frameskip"): the
      pace as tmnt-port's, not simpsons-port's `late_skip`.

### A3. The Windows package
- [ ] `ssriders_package` and the CI's build job (`.github/workflows/build.yml`).

## B. The console version on Windows, complete (console/PLAN.md)

## C. The computers
- [ ] Linux (WSL), its package; the Steam Deck through `ports/linux` (`install.sh`, `uninstall.sh`,
      `steam_shortcuts.py`, as the other ports).
- [ ] macOS: both games as universal `.app`s, the arcade's in a package of its own.
- [ ] Raspberry Pi 3 and later (arm64, Debian 12): `ports/raspberrypi` from tmnt-port.
- [ ] The CI: the three computers and the Pi, the release on a tag `v*`, the testing pre-release.

## D. The devices
- [ ] Every device: the feature macros (`SSRIDERS_HANDHELD`, `SSRIDERS_TOUCH`, `SSRIDERS_SYSTEM_EXIT`,
      `SSRIDERS_SCREEN_WIDE`, `SSRIDERS_DEVICE_CONTROLS`), `device_folder`, `device_assets`.
- [ ] Nintendo Switch: `ports/switch/switch.cmake` (devkitPro, SDL 3's switch-sdl-3.4 branch), the `.nro`s and the
      NSP maker, CONTROLS with the Switch's letters, the 1280 x 720 window, never full screen.
- [ ] Android: `ports/android/android.cmake` (no Gradle), arm64 and armeabi-v7a, the APK maker, the touch controls
      by DPI, WIDE by the screen's shape, Android TV (LEANBACK_LAUNCHER, the banner, the remote), CONTROLS.
- [ ] iOS and iPadOS: `ports/ios`, two unsigned `.ipa`s, the Documents folder, the safe area.
- [ ] Anbernic H700: `ports/anbernic` (Zig, `sdl2_layer.h`, the stub, `check_sdl.py`), the PORTS folder and maker.

## E. The release
- [ ] A package for each computer and one for each device (`ports/pack_devices.py`), nothing of the ROM in any.
- [ ] The release's notes (`docs/releases/`): what each change answers, and what was not tried on a device.

## What was done

- 10-12-2026: the inventory of simpsons-port (its plans, CI, CMake, window, console and release notes), the base
  chosen (tmnt-port's shell, simpsons-port's features), the clone and this plan.
