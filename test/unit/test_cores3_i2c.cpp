#include <cstring>

#include "check.hpp"
#include "drivers/cores3_i2c.hpp"

TEST(expected_devices_are_sorted_unique_and_valid) {
  CHECK_EQ(cores3_i2c::kExpectedDevices.size(), cores3_i2c::kExpectedCount);
  for (std::size_t i = 0; i < cores3_i2c::kExpectedDevices.size(); ++i) {
    const auto& dev = cores3_i2c::kExpectedDevices[i];
    CHECK(cores3_i2c::is_valid_7bit_addr(dev.address));
    CHECK(dev.chip != nullptr && std::strlen(dev.chip) > 0);
    CHECK(dev.role != nullptr && std::strlen(dev.role) > 0);
    if (i > 0) {
      CHECK(cores3_i2c::kExpectedDevices[i - 1].address < dev.address);
    }
    CHECK_EQ(cores3_i2c::index_of_expected(dev.address), static_cast<int>(i));
    CHECK(cores3_i2c::find_expected(dev.address) == &dev);
  }
}

TEST(known_cores3_addresses_lookup) {
  const auto* pmu = cores3_i2c::find_expected(0x34);
  CHECK(pmu != nullptr);
  CHECK(std::strcmp(pmu->chip, "AXP2101") == 0);

  const auto* touch = cores3_i2c::find_expected(0x38);
  CHECK(touch != nullptr);
  CHECK(std::strcmp(touch->chip, "FT6336U") == 0);

  const auto* cam = cores3_i2c::find_expected(0x21);
  CHECK(cam != nullptr);
  CHECK(std::strcmp(cam->chip, "GC0308") == 0);

  CHECK(cores3_i2c::find_expected(0x10) == nullptr);  // BMM150 sits on BMI270 aux bus
  CHECK_EQ(cores3_i2c::index_of_expected(0x7F), -1);
}

TEST(valid_7bit_address_bounds) {
  CHECK(!cores3_i2c::is_valid_7bit_addr(0x00));
  CHECK(!cores3_i2c::is_valid_7bit_addr(0x07));
  CHECK(cores3_i2c::is_valid_7bit_addr(0x08));
  CHECK(cores3_i2c::is_valid_7bit_addr(0x77));
  CHECK(!cores3_i2c::is_valid_7bit_addr(0x78));
  CHECK(!cores3_i2c::is_valid_7bit_addr(0xFF));
}
