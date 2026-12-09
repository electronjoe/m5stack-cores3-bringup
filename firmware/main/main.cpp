// Device entry point: real M5Unified HAL implementations + the portable App.
// Everything interesting lives in src/app and is tested on the host first.
#include <M5Unified.h>

#include <cstdio>

#include "app/app.hpp"
#include "driver/gpio.h"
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
constexpr gpio_num_t kTouchIntPin = GPIO_NUM_21;  // resources/HARDWARE.md (FT6336U INT)
// M5Unified Touch_Class throttles reads within TOUCH_MIN_UPDATE_MSEC (4 ms).
constexpr uint32_t kTouchMinIntervalMs = 5;
constexpr uint32_t kActiveFrameMs = 16;

void IRAM_ATTR touch_isr_handler(void* arg) {
  BaseType_t woken = pdFALSE;
  vTaskNotifyGiveFromISR(static_cast<TaskHandle_t>(arg), &woken);
  if (woken == pdTRUE) portYIELD_FROM_ISR();
}

void setup_touch_irq(TaskHandle_t task) {
  // M5.begin() already configured GPIO21 as input with pull-up for FT6336U INT.
  // Add a falling-edge interrupt so the main loop can sleep when idle and wake
  // immediately on any quick tap.
  gpio_set_intr_type(kTouchIntPin, GPIO_INTR_NEGEDGE);
  const esp_err_t srv = gpio_install_isr_service(0);
  if (srv != ESP_OK && srv != ESP_ERR_INVALID_STATE) {
    ESP_LOGW(kTag, "gpio_install_isr_service failed: %s", esp_err_to_name(srv));
    return;
  }
  const esp_err_t add = gpio_isr_handler_add(kTouchIntPin, touch_isr_handler, task);
  if (add != ESP_OK) {
    ESP_LOGW(kTag, "gpio_isr_handler_add(G%d) failed: %s", kTouchIntPin, esp_err_to_name(add));
  }
}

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

  setup_touch_irq(xTaskGetCurrentTaskHandle());

  bool first_frame = true;
  bool was_touching = false;
  uint32_t last_drawn_sec = 0;
  uint32_t last_update_ms = 0;

  for (;;) {
    const uint32_t now_ms = clock.millis();
    const uint32_t since_update = now_ms - last_update_ms;
    if (!first_frame && since_update < kTouchMinIntervalMs) {
      vTaskDelay(pdMS_TO_TICKS(kTouchMinIntervalMs - since_update));
    }

    M5.update();
    last_update_ms = clock.millis();
    app.update();

    const bool touching = app.active_touch_count() > 0;
    const uint32_t now_sec = last_update_ms / 1000;
    const bool dirty = first_frame || touching || was_touching || (now_sec != last_drawn_sec);

    if (dirty) {
      app.render(canvas);
      canvas.pushSprite(0, 0);
      last_drawn_sec = now_sec;
      first_frame = false;
    }
    was_touching = touching;

    // While a finger is down (or INT is still low), sample at ~60 Hz for smooth
    // dragging and prompt release. While idle, sleep until GPIO21 fires on the
    // next touch or the 1-second uptime/battery tick arrives.
    uint32_t wait_ms = kActiveFrameMs;
    if (!touching && gpio_get_level(kTouchIntPin) != 0) {
      const uint32_t rem = 1000 - (clock.millis() % 1000);
      wait_ms = rem < 10 ? 10 : rem;
    }
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(wait_ms));
  }
}
