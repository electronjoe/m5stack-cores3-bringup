// Hardware abstraction layer: the only way app code reaches the outside world.
//
// Rules (enforced by scripts/check-boundaries.sh):
//  - src/app and src/drivers may include this header and <M5GFX.h> (for drawing
//    into a canvas), and nothing platform-specific: no esp_*, freertos,
//    driver/, Arduino, M5Unified or SDL.
//  - Time and input come only through these interfaces, never from millis(),
//    esp_timer or rand(). That keeps the host simulator deterministic.
#pragma once

#include <cstddef>
#include <cstdint>

namespace hal {

class Clock {
 public:
  virtual ~Clock() = default;
  // Milliseconds since boot. Virtual time in the simulator.
  virtual uint32_t millis() const = 0;
};

class Power {
 public:
  virtual ~Power() = default;
  // 0..100, or -1 if unknown.
  virtual int battery_percent() const = 0;
  // Battery voltage in millivolts, or -1 if unknown.
  virtual int battery_mv() const = 0;
  // True when the PMU reports active battery charging.
  virtual bool is_charging() const = 0;
};

// One capacitive touch contact in display coordinates (0..319, 0..239).
struct TouchPoint {
  uint8_t id = 0;
  int16_t x = 0;
  int16_t y = 0;
  bool pressed = false;
};

class Touch {
 public:
  // FT6336U on the CoreS3 tracks up to 2 simultaneous touch points.
  static constexpr std::size_t kMaxPoints = 2;

  virtual ~Touch() = default;
  // Fill `out` with currently pressed touch points (up to `max`).
  // Returns the number of active points written.
  virtual std::size_t read(TouchPoint* out, std::size_t max) const = 0;
};

class I2cBus {
 public:
  virtual ~I2cBus() = default;
  // Returns true if a device ACKs the 7-bit address on the internal I2C bus.
  virtual bool probe(uint8_t address) = 0;
};

}  // namespace hal
