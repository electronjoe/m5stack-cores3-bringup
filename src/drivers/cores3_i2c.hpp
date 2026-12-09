// Pure CoreS3 internal I2C bus inventory (SDA G12, SCL G11, I2C port 1).
// Addresses and chip names come from resources/HARDWARE.md.
// No I/O or platform headers; unit-tested on the host.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace cores3_i2c {

struct DeviceInfo {
  uint8_t address;
  const char* chip;
  const char* role;
};

constexpr uint8_t kScanFirst = 0x08;
constexpr uint8_t kScanLast = 0x77;

// Expected devices directly on the CoreS3 (K128) internal I2C bus.
// Note: BMM150 (0x10) sits behind the BMI270 auxiliary I2C hub, not directly
// on the ESP32-S3's internal I2C bus.
constexpr std::size_t kExpectedCount = 9;
constexpr std::array<DeviceInfo, kExpectedCount> kExpectedDevices = {{
    {0x21, "GC0308", "Camera"},
    {0x23, "LTR553", "Prox/ALS"},
    {0x34, "AXP2101", "PMU"},
    {0x36, "AW88298", "Spkr Amp"},
    {0x38, "FT6336U", "Touch"},
    {0x40, "ES7210", "Dual Mic"},
    {0x51, "BM8563", "RTC"},
    {0x58, "AW9523B", "IO Exp"},
    {0x69, "BMI270", "IMU"},
}};

constexpr bool is_valid_7bit_addr(uint8_t address) {
  return address >= kScanFirst && address <= kScanLast;
}

constexpr int index_of_expected(uint8_t address) {
  for (std::size_t i = 0; i < kExpectedDevices.size(); ++i) {
    if (kExpectedDevices[i].address == address) return static_cast<int>(i);
  }
  return -1;
}

constexpr const DeviceInfo* find_expected(uint8_t address) {
  const int idx = index_of_expected(address);
  return idx >= 0 ? &kExpectedDevices[static_cast<std::size_t>(idx)] : nullptr;
}

}  // namespace cores3_i2c
