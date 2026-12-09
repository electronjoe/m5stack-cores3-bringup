#include "app/app.hpp"
#include "check.hpp"
#include "sim/sim_hal.hpp"

namespace {

struct Harness {
  sim::VirtualClock clock;
  sim::FakePower power;
  sim::FakeTouch touch;
  sim::FakeI2cBus i2c;
  App app{clock, power, touch, i2c};

  void step() {
    clock.advance(16);
    app.update();
  }

  void tap(int16_t x, int16_t y) {
    touch.down(0, x, y);
    step();
    touch.up(0);
    step();
  }
};

}  // namespace

TEST(boot_defaults) {
  Harness h;
  h.step();
  CHECK(h.app.tab() == App::Tab::kTouch);
  CHECK_EQ(h.app.tap_count(), 0);
  CHECK_EQ(h.app.marker_count(), std::size_t{0});
  CHECK(!h.app.has_last_touch());
  CHECK_EQ(h.app.i2c_scan_count(), 0);
}

TEST(touch_pad_taps_and_clear) {
  Harness h;
  h.tap(100, 120);
  CHECK_EQ(h.app.tap_count(), 1);
  CHECK_EQ(h.app.marker_count(), std::size_t{1});
  CHECK(h.app.has_last_touch());
  CHECK_EQ(h.app.last_x(), 100);
  CHECK_EQ(h.app.last_y(), 120);

  // Dragging updates last_x/y without incrementing tap_count.
  h.touch.down(0, 140, 110);
  h.step();
  CHECK_EQ(h.app.tap_count(), 2);
  h.touch.move(0, 180, 130);
  h.step();
  CHECK_EQ(h.app.tap_count(), 2);
  CHECK_EQ(h.app.last_x(), 180);
  CHECK_EQ(h.app.last_y(), 130);
  h.touch.up(0);
  h.step();

  // Tap Clear button.
  h.tap(static_cast<int16_t>(App::kActionRect.x + 10),
        static_cast<int16_t>(App::kActionRect.y + 10));
  CHECK_EQ(h.app.tap_count(), 0);
  CHECK_EQ(h.app.marker_count(), std::size_t{0});
  CHECK(!h.app.has_last_touch());
}

TEST(multitouch_tracks_two_points) {
  Harness h;
  h.touch.down(0, 80, 100);
  h.touch.down(1, 220, 140);
  h.step();
  CHECK_EQ(h.app.active_touch_count(), std::size_t{2});
  h.touch.up(1);
  h.step();
  CHECK_EQ(h.app.active_touch_count(), std::size_t{1});
  h.touch.up(0);
  h.step();
  CHECK_EQ(h.app.active_touch_count(), std::size_t{0});
}

TEST(i2c_tab_scans_and_detects_missing_and_extra) {
  Harness h;
  // Switch to I2C tab: triggers initial scan automatically.
  h.tap(static_cast<int16_t>(App::kTabI2cRect.x + 20),
        static_cast<int16_t>(App::kTabI2cRect.y + 10));
  CHECK(h.app.tab() == App::Tab::kI2c);
  CHECK_EQ(h.app.i2c_scan_count(), 1);
  CHECK_EQ(h.app.i2c_expected_ok(), static_cast<int>(cores3_i2c::kExpectedCount));
  CHECK_EQ(h.app.i2c_extra_count(), std::size_t{0});

  // Remove camera (0x21) and add an external Grove device at 0x44, then Rescan.
  h.i2c.set_present(0x21, false);
  h.i2c.set_present(0x44, true);
  h.tap(static_cast<int16_t>(App::kActionRect.x + 20),
        static_cast<int16_t>(App::kActionRect.y + 10));
  CHECK_EQ(h.app.i2c_scan_count(), 2);
  CHECK_EQ(h.app.i2c_expected_ok(), static_cast<int>(cores3_i2c::kExpectedCount) - 1);
  CHECK(!h.app.i2c_expected_present(0));  // 0x21 GC0308
  CHECK_EQ(h.app.i2c_extra_count(), std::size_t{1});
  CHECK_EQ(h.app.i2c_extra_addr(0), uint8_t{0x44});
}
