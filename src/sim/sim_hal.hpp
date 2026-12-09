// Host-side HAL fakes for unit tests and the headless scenario simulator.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "drivers/cores3_i2c.hpp"
#include "hal/hal.hpp"

namespace sim {

class VirtualClock : public hal::Clock {
 public:
  uint32_t millis() const override { return now_; }
  void advance(uint32_t ms) { now_ += ms; }
  void set(uint32_t ms) { now_ = ms; }

 private:
  uint32_t now_ = 0;
};

class FakePower : public hal::Power {
 public:
  int battery_percent() const override { return percent_; }
  int battery_mv() const override { return mv_; }
  bool is_charging() const override { return charging_; }

  void set(int pct, int mv = 4050, bool charging = false) {
    percent_ = pct;
    mv_ = mv;
    charging_ = charging;
  }

 private:
  int percent_ = 85;
  int mv_ = 4050;
  bool charging_ = false;
};

class FakeTouch : public hal::Touch {
 public:
  std::size_t read(hal::TouchPoint* out, std::size_t max) const override {
    std::size_t n = 0;
    for (const auto& pt : points_) {
      if (pt.pressed && n < max) out[n++] = pt;
    }
    return n;
  }

  bool down(uint8_t id, int16_t x, int16_t y) {
    if (id >= points_.size()) return false;
    points_[id] = {id, x, y, true};
    return true;
  }

  bool move(uint8_t id, int16_t x, int16_t y) {
    if (id >= points_.size() || !points_[id].pressed) return false;
    points_[id].x = x;
    points_[id].y = y;
    return true;
  }

  bool up(uint8_t id) {
    if (id >= points_.size()) return false;
    points_[id].pressed = false;
    return true;
  }

  void clear() {
    for (auto& pt : points_) pt.pressed = false;
  }

 private:
  std::array<hal::TouchPoint, hal::Touch::kMaxPoints> points_{};
};

class FakeI2cBus : public hal::I2cBus {
 public:
  FakeI2cBus() { reset_cores3_defaults(); }

  void reset_cores3_defaults() {
    present_.fill(false);
    for (const auto& dev : cores3_i2c::kExpectedDevices) {
      present_[dev.address] = true;
    }
  }

  void clear() { present_.fill(false); }

  void set_present(uint8_t addr, bool present) {
    if (addr < present_.size()) present_[addr] = present;
  }

  bool probe(uint8_t address) override {
    return address < present_.size() ? present_[address] : false;
  }

 private:
  std::array<bool, 128> present_{};
};

}  // namespace sim
