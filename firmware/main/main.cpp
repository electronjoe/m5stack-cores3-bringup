// Device entry point: real M5Unified HAL implementations + the portable App.
// Everything interesting lives in src/app and is tested on the host first.
#include <M5Unified.h>

#include <cstdio>

#include "app/app.hpp"
#include "drivers/cores3_i2c.hpp"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {

constexpr const char* kTag = "main";
constexpr uint32_t kI2cHz = 400000;

class EspClock : public hal::Clock {
 public:
  uint32_t millis() const override { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }
};

class M5Power : public hal::Power {
 public:
  int battery_percent() const override { return M5.Power.getBatteryLevel(); }
  int battery_mv() const override { return M5.Power.getBatteryVoltage(); }
  bool is_charging() const override { return M5.Power.isCharging(); }
};

class M5Touch : public hal::Touch {
 public:
  std::size_t read(hal::TouchPoint* out, std::size_t max) const override {
    const std::size_t raw_count = M5.Touch.getCount();
    std::size_t written = 0;
    for (std::size_t i = 0; i < raw_count && written < max; ++i) {
      const auto& d = M5.Touch.getDetail(i);
      if (!d.isPressed()) continue;
      out[written++] = {
          static_cast<uint8_t>(d.id),
          static_cast<int16_t>(d.x),
          static_cast<int16_t>(d.y),
          true,
      };
    }
    return written;
  }
};

class M5I2cBus : public hal::I2cBus {
 public:
  bool probe(uint8_t address) override { return M5.In_I2C.scanID(address, kI2cHz); }
};

void log_boot_i2c_scan(hal::I2cBus& bus) {
  int expected_ok = 0;
  for (const auto& dev : cores3_i2c::kExpectedDevices) {
    const bool found = bus.probe(dev.address);
    if (found) ++expected_ok;
    ESP_LOGI(kTag, "I2C 0x%02X %-8s (%s): %s", dev.address, dev.chip, dev.role,
             found ? "OK" : "MISSING");
  }
  for (uint8_t addr = cores3_i2c::kScanFirst; addr <= cores3_i2c::kScanLast; ++addr) {
    if (cores3_i2c::find_expected(addr) != nullptr) continue;
    if (bus.probe(addr)) {
      ESP_LOGI(kTag, "I2C 0x%02X extra device detected", addr);
    }
  }
  ESP_LOGI(kTag, "I2C summary: %d/%zu expected devices responding", expected_ok,
           cores3_i2c::kExpectedCount);
}

}  // namespace

extern "C" void app_main(void) {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setBrightness(200);

  const auto board = M5.getBoard();
  const bool is_cores3 = board == m5::board_t::board_M5StackCoreS3;
  ESP_LOGI(kTag, "board=%d (CoreS3=%s), display=%dx%d, psram_free=%u bytes",
           static_cast<int>(board), is_cores3 ? "yes" : "NO", M5.Display.width(),
           M5.Display.height(), static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));

  static EspClock clock;
  static M5Power power;
  static M5Touch touch;
  static M5I2cBus i2c;
  log_boot_i2c_scan(i2c);

  static App app(clock, power, touch, i2c);

  // What is running: the git version (`make` passes `git describe --dirty`) and
  // the first digits of the ELF's SHA-256, which `make fw` / `make flash` print too.
  char image_hash[9];
  esp_app_get_elf_sha256(image_hash, sizeof image_hash);
  const char* version = esp_app_get_description()->version;
  ESP_LOGI(kTag, "firmware %s, image %s", version, image_hash);
  app.set_build_info(version, image_hash);

  static M5Canvas canvas(&M5.Display);
  canvas.setColorDepth(16);
  canvas.setPsram(true);
  if (!canvas.createSprite(App::kWidth, App::kHeight)) {
    ESP_LOGE(kTag, "cannot allocate %dx%d canvas", App::kWidth, App::kHeight);
    return;
  }

  for (;;) {
    M5.update();
    app.update();
    app.render(canvas);
    canvas.pushSprite(0, 0);
    vTaskDelay(pdMS_TO_TICKS(16));
  }
}
