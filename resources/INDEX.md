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

## Library source (pinned git submodules)

| Path | Version | Use it for |
|---|---|---|
| `third_party/M5GFX` | 0.3.1 | drawing API (`LGFXBase.hpp`), fonts, CoreS3 board/panel/camera pin data (`src/board_detect/m5/generated/esp32s3_board_data.hpp`) |
| `third_party/M5Unified` | 0.3.1 | power (AXP2101/AW9523B), touch (FT6336U), speaker, mic, IMU/mag, RTC, internal I2C (`M5.In_I2C`) |

## Online references (not mirrored)

- ESP-IDF docs, for the version in `.idf-version`: https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32s3/
- M5Stack CoreS3 docs: https://docs.m5stack.com/en/core/CoreS3
- M5Stack CoreS3 camera guide (for future GC0308 follow-up): https://docs.m5stack.com/en/core/CoreS3/camera
