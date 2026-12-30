# PSP Button Checker

A standalone button and analog-stick tester for Sony PlayStation Portable (PSP). Built in C with PSPDEV, without Godot or custom firmware.

[Download the latest release](https://github.com/fructose888/psp-button-checker/releases/latest)

## Features

- Tests all 12 standard game buttons: D-pad, Triangle/Circle/Cross/Square, L/R, START and SELECT.
- Green `*` means held down; amber `+` means detected at least once. The main counter totals all 16 buttons; game and system inputs are also counted separately.
- Shows the analog stick's raw X/Y coordinates (0–255), live position, and observed minima/maxima.
- START and SELECT are individual test buttons; hold both for 1.2 seconds and release to save a new BMP screenshot and TXT report in the app's results folder. HOME exits.
- All system buttons are tested on the same screen. An audible stereo test tone starts automatically on launch and continues until HOME exits. It does not modify the system volume or mute setting.
- No firmware modification, installation utility, or network access required.

Volume +/-, display brightness and music-note system buttons appear separately. User-mode raw bits are displayed if delivered by the firmware; absence does not mean the button is defective. No manual judgement is required. HOME remains system-controlled. No kernel APIs or firmware alterations.

The BMP is 480x272, and the TXT lists button detection, analog extrema and raw system-button detection. Each save uses a new numbered pair (results/test_0001.bmp and .txt), never overwrites an existing result.

## Installation / インストール

1. Download and extract the release ZIP.
2. Connect the PSP in USB mode and copy the `PSP/GAME/PSPButtonChecker/` folder from the ZIP to the root of the Memory Stick (so the resulting path is `PSP/GAME/PSPButtonChecker/EBOOT.PBP`).
3. Safely disconnect USB, then launch **PSP Button Checker** under Game → Memory Stick.
4. Press each button and move the analog stick. Use HOME to exit.

PSP-2000の実機で起動・動作確認済みです（2026-12-29、v1.0）。v1.2.3はエミュレーター検証後、実機確認予定。未検証の機種・ファームウェアでの動作は保証しません。

## Build

Requires [PSPDEV v20261203](https://github.com/pspdev/pspdev/releases/tag/v20261203) (GCC 15.2.0), GNU make and a supported development environment.

```sh
export PSPDEV=/path/to/pspdev
export PATH="$PSPDEV/bin:$PATH"
make
```

The Makefile builds and packages a user-mode PRX for official firmware using PSPDEV's supported signing tools. Copy the resulting `EBOOT.PBP` into a separate folder under `PSP/GAME`.

## Dependencies and notices

Third-party license notices are in [third-party-licenses](third-party-licenses/).
The build uses the PSPDEV toolchain and its bundled [PSPSDK](https://github.com/pspdev/pspsdk), [newlib](https://sourceware.org/newlib/) and pthread-embedded. The exact toolchain release and corresponding source links are available from the PSPDEV release above.

This project is an independent utility, not affiliated with Sony Interactive Entertainment. PSP and PlayStation are trademarks of their respective owners.
