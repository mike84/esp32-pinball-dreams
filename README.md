# Pinball Dreams for ESP32-S3

Native four-table pinball with tracker music, effects, side flippers and five high scores per table. Includes Ignition, Steel Wheel, Beat Box and Nightmare.

**Supply your own DOS game files.** This repository contains source and preparation tools. It excludes game archives, generated data and firmware images. The application starts on its own, without Retro-Go or a separate launcher.

## 1. Choose the hardware

Use a dual-core ESP32-S3 N16R8 with 16 MiB QIO flash, 8 MiB octal PSRAM, a landscape 320 × 240 ILI9341 display and a writable FAT32 microSD card. Both profiles use one-bit SDMMC. A shared SPI card reader requires a different storage driver.

| Profile | Controls | Audio |
| --- | --- | --- |
| `freenove` | FNK0104 with an external MCP23017 at 0x20 | Onboard ES8311 |
| `generic` | Eleven direct GPIO switches | Standard I²S amplifier such as MAX98357A |

Wire each normally open switch between its input and ground. Reset is a game input separate from EN. Check the [pin table and SD pull-ups](https://github.com/mike84/esp32-arcade-platform/tree/2a8aa0717eb95d573542c16a35d4150366a2a5af#hardware) against your board. The generic example uses GPIO 11/12/10/13/21 for LCD MOSI/CLK/CS/DC/backlight, 38/40/39 for SD CLK/CMD/D0 and 5/7/8 for audio BCLK/WS/data out.

## 2. Prepare the project and data

Install Git and [ESP-IDF 5.3.5](https://github.com/espressif/esp-idf/releases/tag/v5.3.5) with ESP32-S3 tools, CMake, Ninja and Python 3.11. The tested host is Windows x64. Start in ESP-IDF PowerShell in a short path without spaces. Keep the same terminal open throughout. The first preparation needs internet access to fetch pinned dependencies.

```powershell
git clone https://github.com/mike84/esp32-pinball-dreams.git
cd esp32-pinball-dreams
$env:IDF_COMPONENT_MANAGER = "0"
$env:PYTHONUTF8 = "1"
```

Supply a ZIP of the DOS installation with the lowercase files at its root, including `pd.exe`, `flippers.spr`, `table2m.ign`, the other table resources and MOD files. The Amiga disks have a different format.

```powershell
python -B pack.py "C:/Games/Pinball Dreams.zip"
python -B prepare.py --board freenove
```

For direct GPIO, replace `--board freenove` with `--board generic`. Append `--pins my-pins.json` to the prepare.py command for local overrides, e.g. `{"spi_hz": 20000000, "backlight": 41}`. Repeat preparation after editing the source or changing pins. Keep edits outside the generated `build/` directory.

Copy **Pinball Dreams.img** and **pd-tables2.dat** from `build/pin/` to `/roms/dos/`. Keep the card writable. The game alternates `pdreams-a.dat` and `pdreams-b.dat` for score recovery.

## 3. Build and run

```powershell
idf.py -C build/app -D IDF_TARGET=esp32s3 build
```

**Flashing replaces the bootloader, partition table and application.** Use a dedicated board or back up the existing firmware first. This factory layout would overwrite an existing multigame cabinet installation. Insert the prepared microSD with power off, connect USB and substitute your own serial port for COM7.

```powershell
idf.py -C build/app -p COM7 flash monitor
```

Press Ctrl+] to close the monitor. If the game restarts during loading, check the card format, data paths, SD pull-ups and PSRAM detection. If the screen is blank, check backlight enable, D/C and LCD orientation. Use a lower SPI clock for longer wires.

## 4. Play

Use Up/Down to choose a table, A or Start to play, and B to see the top five. Hold Down and release to launch. L/R or A/B work the flippers. Tap Left, Right or Up to nudge. Repeated nudges can tilt the table. Start pauses. Tap Reset while paused, waiting to launch or at game over to return to the table list.

For initials, change letters with Up/Down, move with Left/Right and advance with A. Start saves immediately. Reset skips entry.

Physics, lamp timing, scoring and bonus rules are cabinet adaptations. Nightmare simulates its Multi-Jackpot with a single active ball.

Volume cycles through mute, low, normal and high. Hold Reset alone for three seconds to restart the game. Unsaved progress will be lost.

## PC checks

After preparation, open an x64 Visual Studio Developer PowerShell in the repository with MSVC and Python available. Run `python -B test.py`. Exercises all four tables, launches, ramp crossings, 220 play-state lamps, audio, initials and interrupted score writes.

Both board profiles were cross-compiled with ESP-IDF 5.3.5. The standalone firmware still needs physical play-testing. See [dependency credits and terms](NOTICE.md).
