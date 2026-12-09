# M5Stack CoreS3 (K128) hardware facts

The single source of truth for pins, addresses and parts. Code that hard-codes
a hardware fact (`src/drivers/`, `firmware/main/`) should match this page.

Every row cites where it came from. **Status** means:
- **doc**: stated in official M5Stack documentation or a vendor datasheet
- **src**: stated in pinned M5 library source (`third_party/`, M5GFX / M5Unified 0.3.1)
- **hw**: confirmed on a real device (record the date and how)

Short source names used below:
- `docs`: official M5Stack CoreS3 documentation (`https://docs.m5stack.com/en/core/CoreS3`)
- `m5gfx`: `third_party/M5GFX/src/board_detect/m5/generated/esp32s3_board_data.hpp` (0.3.1)
- `m5u`: `third_party/M5Unified/src/M5Unified.inl` and `src/utility/` (0.3.1)

Run `scripts/fetch-resources.sh` to download the `resources/vendor/` PDFs and `.txt` copies.

## Core

| Fact | Value | Status | Source |
|---|---|---|---|
| Model | M5Stack CoreS3 (SKU K128, full kit with camera, IMU/mag, proximity/ALS, DinBase) | doc + hw | docs; hw 2026-12-09 (`board_M5StackCoreS3`) |
| SoC | ESP32-S3 (QFN56 rev v0.2, dual-core Xtensa LX7, 240 MHz, 2.4 GHz Wi-Fi, BLE 5.0) | doc + hw | docs, esp32-s3-datasheet; hw 2026-12-09 |
| Flash | 16 MB (80 MHz DIO) | doc + hw | docs; hw 2026-12-09 |
| PSRAM | 8 MB **Quad** SPI (`CONFIG_SPIRAM_MODE_QUAD=y`, 80 MHz; GPIOs 35-37 are used for the SPI LCD/SD bus so Octal PSRAM is not used; `8,385,860` bytes free at boot) | doc + src + hw | docs, m5gfx `cores3::touches_opi_pins = true`; hw 2026-12-09 |
| Power / PMU | AXP2101 (I2C 0x34); 500 mAh LiPo battery in DinBase gated by physical slide switch `S1` (`BAT+` -> `BUS_BAT`). With `S1` OFF, `BAT` floats and bounces ~0.7-2.3 V (`0%`); with `S1` ON over USB-C, reads ~4.1 V `CHG` (fuel-gauge `%` ramps up after reconnect). | doc + src + hw | docs, `dinbase-schematic`, m5u `Power_Class.inl`; hw 2026-12-09 |
| I/O Expander | AW9523B (I2C 0x58); controls LCD/touch/camera resets, bus/USB 5V enable | doc + src + hw | docs, m5u `Power_Class.inl`; hw 2026-12-09 |
| RTC | BM8563 (I2C 0x51) | doc + src + hw | docs, m5u; hw 2026-12-09 (I2C ACK) |
| Buttons | Power button (AXP2101) + Reset (RST) button; no GPIO user buttons | doc | docs |
| USB | ESP32-S3 built-in USB Serial/JTAG (no driver on macOS; `/dev/cu.usbmodem*`) | doc + hw | docs, esp32-s3-datasheet; hw 2026-12-09 (`/dev/cu.usbmodem101`) |
| Download mode | Connect USB-C, power on, hold **RST** ~2-3 s until the internal green LED lights up, then release | doc | docs |

## Display: ILI9342C / ILI9342E, 2.0" IPS, 320 x 240

| Signal | GPIO / Control | Status | Source |
|---|---|---|---|
| SCLK | G36 | doc + src + hw | docs, m5gfx `cores3::display_sclk`; hw 2026-12-09 (detected `ILI9342E`, 1 px border visible on all 4 edges) |
| MOSI | G37 | doc + src + hw | docs, m5gfx `cores3::display_mosi`; hw 2026-12-09 |
| DC (shared with SD MISO) | G35 | doc + src + hw | docs, m5gfx `cores3::display_dc`, `cores3::display_miso`; hw 2026-12-09 |
| CS | G3 | doc + src + hw | docs, m5gfx `cores3::display_cs`; hw 2026-12-09 |
| RST | via AW9523B IO expander (`display_rst = -1`) | doc + src + hw | docs, m5gfx `cores3::display_rst`; hw 2026-12-09 |
| Backlight | via AXP2101 DLDO1 | doc + src + hw | docs, m5u; hw 2026-12-09 |
| Touch controller | FT6336U capacitive touch (I2C 0x38, INT G21; falling-edge ISR on G21 wakes main task cleanly for quick taps). Single tap & drag work accurately. **Multi-touch caveat:** self-capacitance ITO routing merges side-by-side (same-Y) fingers into `T:1` at the averaged midpoint; vertically separated (above/below) fingers can barely trigger `T:2`, making 2-finger gestures (e.g. pinch-zoom) impractical — design UIs for **single-touch**. | doc + src + hw | docs, m5gfx `cores3::touch_int`; hw 2026-12-09 |

## Internal I2C bus: SDA G12, SCL G11 (I2C port 1)

| Device | Address | Role | Status | Source |
|---|---|---|---|---|
| GC0308 | 0x21 | 0.3 MP CMOS camera SCCB | doc + hw | docs; hw 2026-12-09 (I2C ACK) |
| LTR-553ALS-WA | 0x23 | Proximity & ambient light sensor | doc + hw | docs; hw 2026-12-09 (I2C ACK) |
| AXP2101 | 0x34 | Power management IC (PMU) | doc + src + hw | docs, m5u; hw 2026-12-09 (I2C ACK + battery/CHG readout) |
| AW88298 | 0x36 | 16-bit I2S 1W speaker amplifier | doc + src + hw | docs, m5u; hw 2026-12-09 (I2C ACK) |
| FT6336U | 0x38 | Capacitive touch (INT G21) | doc + src + hw | docs, m5gfx; hw 2026-12-09 (I2C ACK + touch verified) |
| ES7210 | 0x40 | Dual-microphone audio ADC/codec | doc + src + hw | docs, m5u; hw 2026-12-09 (I2C ACK) |
| BM8563 | 0x51 | Real-Time Clock (RTC) | doc + src + hw | docs, m5u; hw 2026-12-09 (I2C ACK) |
| AW9523B | 0x58 | 16-bit I2C I/O expander | doc + src + hw | docs, m5u; hw 2026-12-09 (I2C ACK) |
| BMI270 | 0x69 | 6-axis IMU (accel + gyro) | doc + src + hw | docs, m5u; hw 2026-12-09 (I2C ACK) |

**Note on BMM150 magnetometer:** The 3-axis BMM150 (address `0x10`) is wired behind the BMI270 auxiliary I2C sensor hub rather than directly on the ESP32-S3's internal I2C bus, so it does not appear in a direct scan of G12/G11. M5Unified accesses it through `BMI270` and flips Y/Z axes for CoreS3 (`IMU_Class.inl`).

## Audio: ES7210 dual mic + AW88298 1W speaker

| Signal | GPIO | Status | Source |
|---|---|---|---|
| I2C SDA / SCL | G12 / G11 | doc + src | docs, m5u |
| MCLK | G0 | doc + src | docs, m5u `Mic_Class.inl` |
| BCLK (SCK) | G34 | doc + src | docs, m5u |
| LRCK (WS) | G33 | doc + src | docs, m5u |
| DOUT (speaker, AW88298) | G13 | doc + src | docs, m5u |
| DIN (mic, ES7210) | G14 | doc + src | docs, m5u |

## Camera: GC0308 (0.3 MP, 640 x 480) — driver deferred in v1

| Signal | GPIO | Status | Source |
|---|---|---|---|
| SIOD / SIOC (I2C) | G12 / G11 (0x21) | doc + src | docs, m5gfx `cores3::internal_i2c_*` |
| VSYNC | G46 | doc + src | docs, m5gfx `cores3::camera_vsync` |
| HREF | G38 | doc + src | docs, m5gfx `cores3::camera_href` |
| PCLK | G45 | doc + src | docs, m5gfx `cores3::camera_pclk` |
| D0 / D1 / D2 / D3 | G39 / G40 / G41 / G42 | doc + src | docs, m5gfx `cores3::camera_d0..d3` |
| D4 / D5 / D6 / D7 | G15 / G16 / G48 / G47 | doc + src | docs, m5gfx `cores3::camera_d4..d7` |
| PWDN / RESET / XCLK | -1 / AW9523B / internal | doc | docs |

## Storage & external ports

| Peripheral | Pins | Status | Source |
|---|---|---|---|
| microSD (shared SPI with LCD) | CS G4, SCLK G36, MOSI G37, MISO G35 (note G35 is also Display D/C) | doc + src | docs, m5gfx `cores3::shared_sd_*`, m5u `_pin_table_sd` |
| Grove Port A (Red, I2C) | SCL G1, SDA G2, 5V, GND | doc + src | docs, m5u `_pin_table_i2c_ex_in` |
| Grove Port B (Black, GPIO/ADC) | G8, G9, 5V, GND | doc + src | docs, m5u |
| Grove Port C (Blue, UART) | RX G18, TX G17, 5V, GND | doc + src | docs, m5u |
| M-BUS (30-pin bottom header) | Exposes SPI, Int I2C (G11/G12), Port A/B/C, UART0 (G43/G44), G5/G6/G7/G10, I2S_IN (G14), 3V3, 5V, BAT, RST, GND | doc | docs |

## Hardware verification checklist (resolve on a real CoreS3, then update status to **hw**)

- [x] Firmware flashes cleanly over USB-C and boots into `board_M5StackCoreS3`. **hw 2026-12-09** (`/dev/cu.usbmodem101`, ESP32-S3 QFN56 rev v0.2, 16 MB DIO flash).
- [x] On-screen `img <hash>` matches `make fw` / `make flash` output. **hw 2026-12-09** (`de3481d`, `img a55dacd4`).
- [x] 8 MB Quad PSRAM is detected and `psram_free` is reported at boot. **hw 2026-12-09** (`SPI SRAM memory test OK`, `psram_free=8385860 bytes`, 320x240 `M5Canvas` allocated in PSRAM).
- [x] 1 px orange perimeter border is visible on all four edges of the 320 x 240 display. **hw 2026-12-09** (`ILI9342E` detected).
- [x] AXP2101 battery %, voltage (mV), and charging state read plausibly (with DinBase battery switch `S1` ON). **hw 2026-12-09** (with `S1` OFF, voltage floats 0.7-2.3 V at `0%`; with `S1` ON over USB-C, settles to ~4.1 V `CHG` and fuel-gauge `%` begins ramping up).
- [x] FT6336U capacitive touch tracks single taps and drags accurately across the screen. **hw 2026-12-09** (multi-touch caveat: side-by-side fingers merge to `T:1` at the midpoint; vertically separated fingers barely trigger `T:2` — treat as single-touch for practical UIs).
- [x] Internal I2C scan on G12/G11 finds all 9 expected devices (`0x21`, `0x23`, `0x34`, `0x36`, `0x38`, `0x40`, `0x51`, `0x58`, `0x69`). **hw 2026-12-09** (`9/9 OK`, 0 extra devices, both in boot serial log and on-screen I2C Scan tab).
- [ ] Download mode procedure (hold RST ~2-3 s until green LED lights) confirmed (not needed yet; normal USB-Serial/JTAG reset flashed directly).
- [ ] Functional tests of audio (ES7210 + AW88298), IMU/mag (BMI270 + BMM150), LTR-553ALS, BM8563 RTC, microSD, Wi-Fi, and GC0308 camera.
