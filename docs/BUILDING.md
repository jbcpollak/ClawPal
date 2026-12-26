# Building

Everything builds in the devcontainer in `.devcontainer/` (ESP-IDF 5.5.2 pinned like CI, Python, the host's
virtual environment), on a Linux PC. Outside it you need ESP-IDF **v5.5.2 with its submodules** and its ESP32-S3
toolchain; run the commands below from an exported ESP-IDF environment.

## On a Mac

The same commands work on a Mac, without installing ESP-IDF. You need Docker Desktop or OrbStack running, and
Python 3.10 or newer.

```sh
python3 scripts/build-firmware.py --flash                # build in the container, flash from the Mac
python3 scripts/write-display-settings.py --port auto    # the display's settings, the same way
python3 tests/firmware_host/run.py                       # the parser checks, in the container
```

Docker on a Mac can't reach USB devices, so `scripts/mac_idf.py` compiles in the container CI uses and flashes with
esptool on the Mac, which it installs in `.tools/`. With no port named, it finds the display (`/dev/cu.usbmodem*`).
If `IDF_PATH` is set, your own ESP-IDF is used for everything instead.

The simulator runs natively and draws the same frames as on Linux:

```sh
python3 -m venv .tools/simulator
.tools/simulator/bin/pip install --require-hashes -r tests/simulator/requirements.txt
.tools/simulator/bin/python tests/simulator/run.py
```

The devcontainer itself is for Linux PCs. The host program (`scripts/start.sh`) runs on a Mac with less to show; see
[linux/README.md](../linux/README.md#on-a-mac).

## Firmware

```sh
python scripts/build-firmware.py                         # build into firmware/build
python scripts/build-firmware.py --flash /dev/ttyACM0    # and flash it
```

The mascot is chosen when building: the orange cat, a grey tabby with `--mascot greycat`, or the crab with `--mascot crab`. A build carries one mascot's pictures
and captions, so changing it means building and flashing again; saved settings stay. The mascot has nothing to do with
the look: the looks called Crab and Crab v2 show whichever mascot was built in.

There is one board, the Waveshare ESP32-S3-Touch-LCD-4.3 (`firmware/components/board/include/board_profile.h`),
and one configuration, `firmware/sdkconfig.defaults`. Either of the board's ports flashes: the **USB** port (the
PC link, `/dev/ttyACM*` with Espressif's vendor ID 303a) or the **UART** port (a CH343 bridge, vendor 1a86). Stop
the Linux host first if it holds the USB port (`systemctl --user stop clawpal` when it runs as a service).

The console, logs and crash output go to the UART port, because the USB port carries only the PC link's frames
(`firmware/main/network/buddy_usb_link.h`). Watch them with `picocom -b 115200 /dev/ttyACM1` (or whichever port
the CH343 is). The display's own Wi-Fi is for weather and time only and is set up in its Wi-Fi app.

The firmware is not signed and has no update slots: it is updated by flashing over USB, which keeps its saved
settings. `python scripts/write-display-settings.py --port /dev/ttyACM0 [--theme T] [--accent A]` writes a fresh
settings partition with a look; it erases the other saved settings, Wi-Fi included. With `--cats` it sets the
display up to run without a PC ([CATS.md](CATS.md)).

## The Linux host

`scripts/start.sh` sets up its virtual environment and runs it; see [linux/README.md](../linux/README.md). Its tests:

```sh
linux/.venv/bin/python -m unittest discover -s linux/tests
```

## Tests and the simulator

```sh
python tests/firmware_host/run.py                         # the firmware's parsers on this PC, with fuzzing
python -m unittest discover -s tests -p "test_*.py"      # translation catalog checks
python tests/simulator/run.py                            # the display's UI in every look, then a contact sheet
```

The firmware host tests need ESP-IDF's cJSON and mbedTLS through `IDF_PATH`. The simulator compiles the real UI,
assets and translations with `zig cc` (`python -m pip install --require-hashes -r tests/simulator/requirements.txt`,
which the devcontainer does) into `.sim-output/clawpal_sim`; `.sim-output/contact-sheet.html` shows every frame.
It does not emulate the LCD, touch controller or PSRAM.

Run `python scripts/check-publication.py` before staging changes. It checks the files Git would publish for
personal paths and private files; it is no replacement for reviewing `git diff --cached`.

## Changing assets and translations

Edit `languages/en.json` and `languages/pl.json`, then run `python scripts/generate_languages.py`. If new
characters need fonts, use `scripts/generate_language_fonts.py` with lv_font_conv and the included original font
([languages/README.md](../languages/README.md)). Keep the font's OFL notice and all original asset sources.
