# M5Stack CoreS3 bring-up

A template for new [M5Stack CoreS3 (K128)](https://docs.m5stack.com/en/core/CoreS3) projects. It's built for fast, offline iteration, by people and by AI agents.

- **Portable app, two targets.** The same C++ app runs on the device (ESP-IDF) and in a headless host simulator.
- **Screens as PNG files.** Scenario scripts drive the simulator with virtual time, scripted multi-touch, fake battery states, and a configurable I2C bus. Each 320×240 snapshot is compared byte-for-byte with a golden image, and a magenta diff image is written on failure.
- **Fast.** Host build and every test finish in a few seconds, with no emulator and no hardware.
- **Agent-ready docs.** [resources/HARDWARE.md](resources/HARDWARE.md) lists every pin and I2C address with its source. Datasheets can be fetched and grepped, and [CLAUDE.md](CLAUDE.md) gives agents their rules.
- **Few dependencies.**
  - Required: M5GFX and M5Unified (pinned submodules at `0.3.1`), plus ESP-IDF at a pinned version (`v6.1.1`).
  - Host build only: Bazel (fetched by bazelisk), plus SDL2 on macOS because M5GFX needs a desktop backend. Linux needs nothing extra.
  - No test framework, PNG library or Arduino.

![hello screen](test/e2e/goldens/hello_boot.png)

## Status

- **Simulator and tests:** pass on macOS (UBSan) and Linux CI (ASan + UBSan) with byte-identical goldens.
- **Firmware:** builds cleanly locally and in CI (`espressif/idf:v6.1.1`).
- **Hardware:** first run on a real M5Stack CoreS3 + DinBase on 2026-12-09: flashes cleanly over USB-C (`/dev/cu.usbmodem101`), boots as `board_M5StackCoreS3` with 16 MB flash and 8 MB Quad PSRAM (`8,385,860` bytes free), detects the `ILI9342E` panel with the 1 px orange border visible on all 4 edges, matches `img <hash>`, reports all **9/9** internal I2C devices `OK`, reads AXP2101 battery voltage/charging once the DinBase battery switch (`S1`) is ON, and tracks single taps and drags accurately. **Touch caveat:** although the FT6336U is marketed as multi-touch, self-capacitance panel routing merges horizontal touches into `T:1` and only barely registers `T:2` when fingers are stacked vertically — treat the CoreS3 as **single-touch** for real UIs (pinch-zoom etc. are not practical). Remaining unchecked peripherals are tracked in [resources/HARDWARE.md](resources/HARDWARE.md).

## Built-in bring-up views

The template boots into a clean 320×240 bring-up UI with a 1 px orange perimeter border (for confirming panel offset/rotation), top-right firmware version + `img <hash>`, uptime, and AXP2101 battery % / voltage / charging state:

| Tab | What it checks |
|---|---|
| **Touch** | Live 2-point capacitive multi-touch crosshairs (`P0` cyan, `P1` yellow), tap counter, coordinate readout, tap markers, and a `Clear` button. |
| **I2C Scan** | Probes the internal I2C bus (`SDA G12 / SCL G11`, `0x08..0x77`) and reports `OK` / `NO` for all 9 expected CoreS3 chips (`GC0308`, `LTR553`, `AXP2101`, `AW88298`, `FT6336U`, `ES7210`, `BM8563`, `AW9523B`, `BMI270`), plus any extra devices and a `Rescan` button. |

## Prerequisites

- **[Nix](https://nixos.org) with flakes enabled.** Provides bazelisk, a C++ compiler, clang-format, pkg-config, Python, pdftotext (plus SDL2 on macOS), and cmake/ninja for ESP-IDF. `make` enters the dev shell automatically.
  - Optional: with [direnv](https://direnv.net) and nix-direnv, run `direnv allow` once.
- **Disk:** about 2 GB for ESP-IDF in `~/esp` and `~/.espressif` (only needed for firmware builds).

## Quick start

```sh
git clone --recursive https://github.com/electronjoe/m5stack-cores3-bringup
cd m5stack-cores3-bringup

make check-fast     # host build + unit and e2e tests (bazel test //...)
make snapshot       # writes out/*.png and out/*@4x.png

make idf-setup      # once: installs the ESP-IDF version in .idf-version
make fw             # build firmware
make flash monitor  # with the CoreS3 plugged in
```

Run `make help` to list every target. If you cloned without `--recursive`, run `git submodule update --init` first.

## Build system

The host build (simulator, tests and lint checks) uses **Bazel**. The firmware is ESP-IDF's own CMake build, driven by `idf.py`. The `make` targets wrap both:

```sh
bazel test //...                         # = make check-fast
bazel test //test/e2e:touch              # one scenario
bazel run //test/e2e:snapshot            # = make snapshot
bazel run //test/e2e:update_goldens      # = make goldens
bazel run //firmware:build               # = make fw (wrapper around idf.py)
bazel run //firmware:flash               # = make flash; add `-- monitor` or `-- PORT=...`
bazel run //firmware:flash_clean         # = make flash-clean: empty build dir, nothing stale
bazel run //firmware:monitor             # = make monitor
```

## Starting a new project from this template

1. On GitHub, click **Use this template**, then clone the new repo with `--recursive`.
2. Rename the project in `firmware/CMakeLists.txt` (`project(...)`), `Makefile` (`FW_ELF`), and `MODULE.bazel`. Update this README and `LICENSE`.
3. Replace the bring-up app in `src/app/`, plus its scenarios and goldens in `test/e2e/`. Keep `make check-fast` green as you go.

## Reference demos & peripheral bring-up guides

Every CoreS3 peripheral has official reference examples — either already checked out in `third_party/M5Unified/examples/` or linked upstream for future bring-up (see [resources/INDEX.md](resources/INDEX.md) for the full map):

| Peripheral / Capability | Local submodule example | Upstream reference demo / driver |
|---|---|---|
| **Display (ILI9342C 320×240)** | `third_party/M5Unified/examples/Basic/Displays`, `third_party/M5GFX/examples/` | [M5CoreS3 `display`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/display) |
| **Capacitive Multi-Touch (FT6336U)** | `third_party/M5Unified/examples/Basic/Touch` | [M5CoreS3 `touch`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/touch) |
| **Power & PMU (AXP2101 + AW9523B, battery, 5V out)** | `third_party/M5Unified/examples/Basic/Axp2101` | [M5CoreS3 `power`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/power) / [`wakeup`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/wakeup) |
| **6-Axis IMU + Magnetometer (BMI270 + BMM150)** | `third_party/M5Unified/examples/Basic/Imu` | [M5CoreS3 `imu`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/imu) |
| **Proximity & Ambient Light (LTR-553ALS-WA)** | — | [M5CoreS3 `ltr553`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/ltr553) |
| **0.3 MP Camera (GC0308)** | — | [M5CoreS3 `camera`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/camera), [espressif/esp32-camera](https://github.com/espressif/esp32-camera) |
| **Dual Microphones (ES7210)** | `third_party/M5Unified/examples/Basic/Microphone`, `Advanced/Mic_FFT` | [M5CoreS3 `mic`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/mic) / [`mic_wav_record`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/mic_wav_record) |
| **1W Speaker (AW88298)** | `third_party/M5Unified/examples/Basic/Speaker`, `Advanced/Speaker_SD_wav_file` | [M5CoreS3 `speaker`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/speaker) |
| **RTC & Timed Wake (BM8563)** | `third_party/M5Unified/examples/Basic/Rtc` | [M5CoreS3 `rtc`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/rtc) |
| **microSD Card (shared SPI with LCD)** | `third_party/M5Unified/examples/Advanced/Speaker_SD_wav_file` | [M5CoreS3 `sdcard`](https://github.com/m5stack/M5CoreS3/tree/main/examples/Basic/sdcard) |
| **Grove Ports A/B/C, M-BUS, Wi-Fi, BLE, USB OTG** | — | [ESP-IDF v6.1.1 examples](https://github.com/espressif/esp-idf/tree/v6.1.1/examples) (`wifi`, `bluetooth`, `peripherals/usb`, `peripherals/i2c`, `peripherals/uart`) |
| **Full Factory User Demo (all-in-one)** | — | [m5stack/CoreS3-UserDemo](https://github.com/m5stack/CoreS3-UserDemo) |

## Hardware notes

- **Board:** M5Stack CoreS3 (K128) — ESP32-S3, 16 MB flash, 8 MB **Quad** PSRAM (`CONFIG_SPIRAM_MODE_QUAD=y`).
- **Flash layout (16 MB):**
  - factory app: 4 MB
  - core dump: 64 KB
  - LittleFS: ~11.8 MB
- **Flashing:** USB-C uses the ESP32-S3's built-in USB Serial/JTAG (`/dev/cu.usbmodem*` on macOS, no driver needed).
- **What's running:** the screen shows the git version and `img <hash>`. `make fw` / `make flash` print the matching `image hash:`. `make flash-clean` rebuilds from scratch before flashing.
- **Download mode:** connect USB-C, power on, press and hold **RST** for ~2–3 seconds until the internal green LED lights up, then release.

## License

MIT. M5GFX is MIT and M5Unified is MIT. M5GFX bundles LovyanGFX, which is FreeBSD-licensed.
