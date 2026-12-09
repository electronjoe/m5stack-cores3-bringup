# CLAUDE.md

Guidance for AI agents (and people) working in this repo. Read it fully before changing code.

## What this is

A bring-up template for the **M5Stack CoreS3 (K128)** (ESP32-S3, 16 MB flash, 8 MB Quad PSRAM, 320x240 ILI9342C IPS LCD, FT6336U capacitive multi-touch, AXP2101 PMU, AW9523B IO expander).

The same portable app runs in two places:
- on the device: an ESP-IDF build in `firmware/`
- in a headless host simulator, which writes the screen out as PNG files

Most work should be done and checked in the simulator, which takes seconds. Hardware is only for checking the parts the simulator can't model.

**Hardware status:** first run on a real M5Stack CoreS3 + DinBase on 2026-12-09. Boot (`board_M5StackCoreS3`), 16 MB flash, 8 MB Quad PSRAM (`8,385,860` bytes free), `ILI9342E` display + 1 px perimeter border, `img <hash>`, all 9/9 internal I2C devices (`0x21..0x69`), AXP2101 battery/charging (with DinBase slide switch `S1` ON), and FT6336U single-touch tap/drag are confirmed. **Touch caveat:** although FT6336U advertises 2-point touch, self-capacitance routing merges horizontal fingers into `T:1` and only barely triggers `T:2` when stacked vertically — design UIs for single-touch. Other peripherals remain unchecked: see the checklist at the bottom of `resources/HARDWARE.md`. Don't describe any hardware behaviour as working unless it has been checked on a device and recorded there with status **hw**.

## Commands

| Command | What | When |
|---|---|---|
| `make check-fast` | boundary lint, clang-format check, host build with sanitizers, unit + e2e tests | **before saying any change is done** |
| `make e2e` | only the e2e scenario tests | while iterating on the UI |
| `make check` | `check-fast` + firmware build | before committing anything that touches `src/` or `firmware/` |
| `make snapshot` | render every scenario to `out/*.png` and `out/*@4x.png` | to see the screen |
| `make goldens` | accept the current renders as the golden images | only after looking at them (see below) |
| `make format` | apply clang-format | after editing C++ |
| `make fw` / `make flash` / `make monitor` | firmware build, flash, serial monitor | when hardware is plugged in |
| `make fw-clean` / `make flash-clean` | the same from an empty build dir (~1 min): nothing stale | when a device result looks wrong, before trusting a hardware observation |
| `make idf-setup` | install the pinned ESP-IDF (`.idf-version`) | once per machine, and after `nix flake update` |
| `scripts/fetch-resources.sh` | download datasheets into `resources/vendor/` | once per checkout |

**The host build is Bazel.** The `make` host targets wrap it. Inside the dev shell you can call it directly: `bazel test //...` (= `make check-fast`), `bazel test //test/e2e:<scenario>`, `bazel run //test/e2e:snapshot`, `bazel run //test/e2e:update_goldens` (= `make goldens`, same rules apply). The firmware stays on ESP-IDF; `bazel run //firmware:build` / `:build_clean` / `:flash` / `:flash_clean` / `:monitor` wrap the matching `make` targets (args after `--` go to make, e.g. `-- PORT=...`).

`make` runs host tools inside the Nix dev shell (`flake.nix`) automatically. It does the same for firmware targets, because ESP-IDF 6 expects cmake and ninja on PATH.

## Layout

```
src/hal/hal.hpp          HAL interfaces: Clock, Power, Touch, I2cBus (the only door to hardware)
src/drivers/             pure hardware logic with no I/O (e.g. CoreS3 internal I2C device table), host-tested
src/app/                 portable 320x240 app (compiled into both host and firmware builds)
src/sim/                 host HAL fakes, PNG writer/reader, scenario runner, cores3-sim CLI
firmware/                ESP-IDF project: real M5Unified HAL implementations + app_main
bazel/                   Bazel helpers (host tools, copts), toolchain notes
test/unit/               test_*.cpp (tiny built-in harness, test/unit/check.hpp)
test/e2e/                *.scenario scripts + goldens/*.png
resources/               HARDWARE.md (facts with sources), INDEX.md, manifest.tsv
third_party/             M5GFX, M5Unified as pinned git submodules (do not edit)
```

## Rules

1. **Portable code stays portable.** `src/app` and `src/drivers` may include only `hal/hal.hpp`, `<M5GFX.h>` and the standard library.
   - No `esp_*`, FreeRTOS, `driver/`, Arduino, M5Unified or SDL.
   - No direct `millis()`, `rand()`, `time()` or delays. Time comes from `hal::Clock`.
   - `make boundaries` enforces this.
2. **Hardware facts come from `resources/HARDWARE.md`.** Before hard-coding a pin, address or register, find it there.
   - If it isn't there, find it in `resources/vendor/*.txt` or `third_party/`, add a row with its source, then use it.
   - Never guess a pin.
3. **Look at the screen.** You can read PNG files.
   - After a UI change, run `make snapshot` and view `out/<name>@4x.png`.
   - When an e2e test fails, view the `.diff.png` it names (magenta = changed pixels).
   - Run `make goldens` only once the new render is what you intended, and say so in the commit message.
4. **New behaviour gets a test.** Logic goes in a unit test. Anything visible gets a scenario in `test/e2e/` with a golden image.
5. **Don't edit `third_party/`.** Bump a submodule deliberately: check out a tag, then run `make check`.
6. **Firmware changes must still build.** Run `make fw` if ESP-IDF is installed. Never flash without the user's say-so.

## Scenario script format (`test/e2e/*.scenario`)

```
battery 87 4080 charging           # set fake battery %, mV, and charging|discharging
build 65bd27c 1a2b3c4d             # firmware version + image hash (top-right)
touch_down 0 120 110               # press touch point id (0 or 1) at (x, y) + advance 1 frame
touch_move 0 165 130               # move pressed touch point id to (x, y) + advance 1 frame
touch_up 0                         # release touch point id + advance 1 frame
tap 164 218                        # press id 0 at (x, y) for 1 frame, then release
i2c_present 44                     # mark hex 7-bit I2C address(es) present on fake bus
i2c_missing 21                     # mark hex 7-bit I2C address(es) missing on fake bus
wait 1000                          # advance virtual time (16 ms frames)
snapshot name                      # render -> name.png, compared to test/e2e/goldens/name.png
```

## Gotchas

- **Quad PSRAM, not Octal:** CoreS3 uses GPIOs 35-37 for the LCD/SD SPI bus, which overlap ESP32-S3 Octal PSRAM pins. Keep `CONFIG_SPIRAM_MODE_QUAD=y` in `firmware/sdkconfig.defaults`.
- **DinBase battery switch (`S1`):** The DinBase has a physical slide switch between `BAT+` and `BUS_BAT`. When OFF, AXP2101 reads a floating/bouncing ~0.7-2.3 V (`0%`). Flip `S1` ON to connect the 500 mAh battery.
- **Shared LCD / SD SPI bus (G35):** G35 is both Display D/C and microSD MISO. Let `M5GFX` / `M5Unified` manage bus sharing.
- **ASan on macOS:** ASan from Nix's LLVM deadlocks at startup on macOS 26. macOS host builds therefore use UBSan only, and Linux CI runs ASan + UBSan.
- **M5GFX on desktop:** it needs a platform backend to compile. Linux uses its framebuffer backend; macOS uses SDL2. Tests only draw into an `M5Canvas` and never open a window or device. M5GFX is built without sanitizers because it does intentional misaligned stores.
- **The M5GFX display class isn't in the host build.** `third_party/M5GFX/src/M5GFX.cpp` (`M5.Display`) is left out of the host build. App code draws only into the `lgfx::LGFX_Sprite&` it is given, and only `firmware/` touches the real display.
- **Golden images are byte-exact.** Our PNG writer is deterministic, so any pixel change fails the test. Renders are identical on macOS (clang) and Linux (gcc).
- **ESP-IDF's Python follows the dev shell.** `make idf-setup` builds ESP-IDF's Python environment from the dev shell's Python. If `make fw` says the Python environment is missing (for example after `nix flake update`), re-run `make idf-setup`.
- **Bazel e2e output paths.** On a failed e2e test the renders and `.diff.png` files are in `bazel-testlogs/test/e2e/<scenario>/test.outputs/`.
- **Bazel only sees declared files.** Each directory of code has a `BUILD.bazel`. `//scripts:check_boundaries` and `//scripts:check_format` cover the `.cpp`/`.hpp` files in the `cc_files` filegroups listed in `scripts/BUILD.bazel`.
- **Extra warnings.** Bazel's toolchain adds `-Wthread-safety`, `-Wself-assign` and `-Wunused-but-set-parameter` on top of `-Wall -Wextra -Werror`. Fix them; don't silence them.
- **Shell scripts under `bazel test` see symlinks.** Use `find -L` rather than `grep -r`.
- **Two places pin ESP-IDF.** `.idf-version` and the CI container tag in `.github/workflows/ci.yml` must match.
- **sdkconfig.defaults edits.** `make fw` / `make flash` delete the generated `build/firmware/sdkconfig` whenever `firmware/sdkconfig.defaults` is newer so changes are never silently ignored.
- **Recovering a device (download mode):** connect USB-C, power on, hold **RST** for ~2-3 s until the internal green LED lights up, then release.
