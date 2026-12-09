// CoreS3 bring-up app: title, build hash, uptime, AXP2101 power readout,
// interactive 2-point capacitive touch pad, and internal I2C bus scanner.
// Portable: runs unchanged on the device and in the host simulator.
#pragma once

#include <M5GFX.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

#include "drivers/cores3_i2c.hpp"
#include "hal/hal.hpp"

class App {
 public:
  static constexpr int kWidth = 320;
  static constexpr int kHeight = 240;
  static constexpr std::size_t kMaxBuildLabel = 24;
  static constexpr std::size_t kMaxMarkers = 16;
  static constexpr std::size_t kMaxExtraI2c = 8;

  struct Rect {
    int x;
    int y;
    int w;
    int h;
    constexpr bool contains(int px, int py) const {
      return px >= x && px < x + w && py >= y && py < y + h;
    }
  };

  // Screen geometry (320 x 240, 1 px orange perimeter border).
  static constexpr Rect kPadRect = {8, 42, 304, 156};
  static constexpr Rect kTabTouchRect = {8, 204, 100, 28};
  static constexpr Rect kTabI2cRect = {114, 204, 100, 28};
  static constexpr Rect kActionRect = {220, 204, 92, 28};

  enum class Tab { kTouch, kI2c };

  struct Marker {
    int16_t x = 0;
    int16_t y = 0;
  };

  App(hal::Clock& clock, hal::Power& power, hal::Touch& touch, hal::I2cBus& i2c);

  // Drain input and advance state. Call once per frame.
  void update();

  // Draw the whole screen into a kWidth x kHeight canvas.
  void render(lgfx::LGFX_Sprite& canvas) const;

  // Firmware version and image hash, drawn top-right so you can tell what is
  // running. Empty strings draw nothing.
  void set_build_info(std::string version, std::string image_hash);

  // Probe the CoreS3 internal I2C bus (0x08..0x77) immediately.
  void run_i2c_scan();

  Tab tab() const { return tab_; }
  const std::string& build_version() const { return build_version_; }
  const std::string& build_hash() const { return build_hash_; }
  std::size_t active_touch_count() const { return active_count_; }
  int tap_count() const { return tap_count_; }
  std::size_t marker_count() const { return marker_count_; }
  bool has_last_touch() const { return has_last_touch_; }
  int16_t last_x() const { return last_x_; }
  int16_t last_y() const { return last_y_; }
  int i2c_scan_count() const { return i2c_scan_count_; }
  int i2c_expected_ok() const;
  bool i2c_expected_present(std::size_t index) const;
  std::size_t i2c_extra_count() const { return i2c_extra_count_; }
  uint8_t i2c_extra_addr(std::size_t index) const { return i2c_extra_addrs_[index]; }

 private:
  void handle_tap(int16_t x, int16_t y);
  void render_header(lgfx::LGFX_Sprite& canvas) const;
  void render_touch_view(lgfx::LGFX_Sprite& canvas) const;
  void render_i2c_view(lgfx::LGFX_Sprite& canvas) const;
  void render_footer(lgfx::LGFX_Sprite& canvas) const;

  hal::Clock& clock_;
  hal::Power& power_;
  hal::Touch& touch_;
  hal::I2cBus& i2c_;

  Tab tab_ = Tab::kTouch;
  std::string build_version_;
  std::string build_hash_;

  std::array<hal::TouchPoint, hal::Touch::kMaxPoints> active_points_{};
  std::size_t active_count_ = 0;
  bool was_pressed_ = false;

  std::array<Marker, kMaxMarkers> markers_{};
  std::size_t marker_count_ = 0;
  std::size_t marker_next_ = 0;
  int tap_count_ = 0;
  bool has_last_touch_ = false;
  int16_t last_x_ = 0;
  int16_t last_y_ = 0;

  int i2c_scan_count_ = 0;
  std::array<bool, cores3_i2c::kExpectedCount> i2c_expected_{};
  std::array<uint8_t, kMaxExtraI2c> i2c_extra_addrs_{};
  std::size_t i2c_extra_count_ = 0;
};
