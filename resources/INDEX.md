# Reference material

Start with **[HARDWARE.md](HARDWARE.md)**. It lists every pin, address and part, and each fact cites its source.

## Downloaded documents (`resources/vendor/`, gitignored)

`scripts/fetch-resources.sh` downloads the PDFs listed in [manifest.tsv](manifest.tsv). It also writes a `.txt` copy of each PDF, so you can grep it.
- Checksums are pinned in the manifest. If upstream changes a document, the script warns you.
- After reviewing the change, re-pin with `--pin`.
- The PDFs are copyrighted, so they are not committed to the repo.

| Name | What | Use it for |
|---|---|---|
| `cores3-schematic` | M5Stack CoreS3 schematic v1.0 | anything electrical on the main CoreS3 board |
| `dinbase-schematic` | DinBase schematic v1.1 | battery / M-BUS / DC input details |
| `ili9342e-datasheet` | ILI9342E display controller datasheet | panel registers and timing |
| `esp32-s3-datasheet` | Espressif ESP32-S3 datasheet | electrical limits, strapping pins, Quad PSRAM |
| `esp32-s3-trm` | ESP32-S3 Technical Reference Manual (large) | peripheral registers (grep the `.txt`) |
| `bmi270-datasheet` | Bosch BMI270 IMU | IMU + auxiliary BMM150 sensor hub |

**Library-backed chips:** AXP2101, AW9523B, FT6336U, ES7210, AW88298 and BM8563 are driven directly by `M5GFX` and `M5Unified` in `third_party/`, which serve as the practical code reference.

## Library source & local examples (pinned git submodules)

| Path | Version | Use it for |
|---|---|---|
| `third_party/M5GFX` | 0.3.1 | drawing API (`LGFXBase.hpp`), fonts, CoreS3 board/panel/camera pin data (`src/board_detect/m5/generated/esp32s3_board_data.hpp`), `examples/` |
| `third_party/M5Unified` | 0.3.1 | power (AXP2101/AW9523B), touch (FT6336U), speaker (AW88298), mic (ES7210), IMU/mag (BMI270+BMM150), RTC (BM8563), internal I2C (`M5.In_I2C`) |
| `third_party/M5Unified/examples/Basic/` | 0.3.1 | `Axp2101`, `Button`, `Displays`, `Imu`, `Microphone`, `Rtc`, `Speaker`, `Touch` |
| `third_party/M5Unified/examples/Advanced/` | 0.3.1 | `Mic_FFT`, `Speaker_SD_wav_file`, `Bluetooth_with_ESP32A2DP`, `WebRadio_with_ESP8266Audio` |

## Upstream reference demos & docs (not mirrored)

- **Official CoreS3 hardware docs:** https://docs.m5stack.com/en/core/CoreS3
- **Official CoreS3 programming guide:** https://docs.m5stack.com/en/arduino/m5cores3/program
- **Official CoreS3 factory all-in-one demo:** https://github.com/m5stack/CoreS3-UserDemo
- **Official M5CoreS3 library & per-peripheral examples** (`button`, `camera`, `display`, `imu`, `ltr553`, `mic`, `mic_wav_record`, `power`, `rtc`, `sdcard`, `speaker`, `touch`, `wakeup`, plus `Module/` and `Unit/`): https://github.com/m5stack/M5CoreS3/tree/main/examples
- **GC0308 camera driver (ESP-IDF component, deferred in v1):** https://github.com/espressif/esp32-camera
- **ESP-IDF v6.1.1 docs & peripheral examples** (Wi-Fi, BLE, USB OTG/CDC, SD/SPI, I2C, UART, GPIO/ADC, LittleFS):
  - Docs: https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32s3/
  - Examples: https://github.com/espressif/esp-idf/tree/v6.1.1/examples
