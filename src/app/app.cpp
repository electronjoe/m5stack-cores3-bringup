#include "app/app.hpp"

#include <cstdio>

namespace {

constexpr uint32_t kBg = 0x10141Au;
constexpr uint32_t kPanelBg = 0x171D26u;
constexpr uint32_t kBorder = 0xFF8800u;  // 1 px perimeter border for panel offset check
constexpr uint32_t kHeaderSep = 0x2C3646u;
constexpr uint32_t kGridLine = 0x222B38u;
constexpr uint32_t kTextPrimary = 0xF0F4F8u;
constexpr uint32_t kTextMuted = 0x8B98A9u;
constexpr uint32_t kAccentCyan = 0x38BDF8u;
constexpr uint32_t kAccentYellow = 0xFACC15u;
constexpr uint32_t kOkGreen = 0x22C55Eu;
constexpr uint32_t kErrRed = 0xEF4444u;
constexpr uint32_t kBtnBg = 0x243042u;
constexpr uint32_t kBtnActiveBg = 0x1D4ED8u;
constexpr uint32_t kBtnBorder = 0x475569u;

void draw_button(lgfx::LGFX_Sprite& canvas, const App::Rect& r, const char* label, bool active) {
  canvas.fillRoundRect(r.x, r.y, r.w, r.h, 4, active ? kBtnActiveBg : kBtnBg);
  canvas.drawRoundRect(r.x, r.y, r.w, r.h, 4, active ? kAccentCyan : kBtnBorder);
  canvas.setTextColor(kTextPrimary);
  canvas.setTextDatum(lgfx::middle_center);
  canvas.drawString(label, r.x + r.w / 2, r.y + r.h / 2);
  canvas.setTextDatum(lgfx::top_left);
}

std::string format_build_label(const std::string& version, const std::string& hash,
                               std::size_t max_len) {
  std::string out;
  if (!version.empty()) out = version;
  if (!hash.empty()) {
    if (!out.empty()) out += ' ';
    out += "img ";
    out += hash;
  }
  if (out.size() > max_len) {
    // Keep the tail (git short hash / -dirty / image hash).
    out = out.substr(out.size() - max_len);
  }
  return out;
}

}  // namespace

App::App(hal::Clock& clock, hal::Power& power, hal::Touch& touch, hal::I2cBus& i2c)
    : clock_(clock), power_(power), touch_(touch), i2c_(i2c) {}

void App::set_build_info(std::string version, std::string image_hash) {
  build_version_ = std::move(version);
  build_hash_ = std::move(image_hash);
}

void App::run_i2c_scan() {
  i2c_expected_.fill(false);
  i2c_extra_count_ = 0;
  for (uint8_t addr = cores3_i2c::kScanFirst; addr <= cores3_i2c::kScanLast; ++addr) {
    if (!i2c_.probe(addr)) continue;
    const int idx = cores3_i2c::index_of_expected(addr);
    if (idx >= 0) {
      i2c_expected_[static_cast<std::size_t>(idx)] = true;
    } else if (i2c_extra_count_ < kMaxExtraI2c) {
      i2c_extra_addrs_[i2c_extra_count_++] = addr;
    }
  }
  ++i2c_scan_count_;
}

int App::i2c_expected_ok() const {
  int count = 0;
  for (bool found : i2c_expected_) {
    if (found) ++count;
  }
  return count;
}

bool App::i2c_expected_present(std::size_t index) const {
  return index < i2c_expected_.size() ? i2c_expected_[index] : false;
}

void App::handle_tap(int16_t x, int16_t y) {
  if (kTabTouchRect.contains(x, y)) {
    tab_ = Tab::kTouch;
    return;
  }
  if (kTabI2cRect.contains(x, y)) {
    tab_ = Tab::kI2c;
    if (i2c_scan_count_ == 0) run_i2c_scan();
    return;
  }
  if (kActionRect.contains(x, y)) {
    if (tab_ == Tab::kTouch) {
      marker_count_ = 0;
      marker_next_ = 0;
      tap_count_ = 0;
      has_last_touch_ = false;
    } else {
      run_i2c_scan();
    }
    return;
  }
  if (tab_ == Tab::kTouch && kPadRect.contains(x, y)) {
    ++tap_count_;
    markers_[marker_next_] = {x, y};
    marker_next_ = (marker_next_ + 1) % kMaxMarkers;
    if (marker_count_ < kMaxMarkers) ++marker_count_;
    has_last_touch_ = true;
    last_x_ = x;
    last_y_ = y;
  }
}

void App::update() {
  std::array<hal::TouchPoint, hal::Touch::kMaxPoints> raw{};
  const std::size_t count = touch_.read(raw.data(), raw.size());
  active_count_ = 0;
  for (std::size_t i = 0; i < count; ++i) {
    if (raw[i].pressed) active_points_[active_count_++] = raw[i];
  }

  const bool pressed_now = active_count_ > 0;
  if (pressed_now && !was_pressed_) {
    handle_tap(active_points_[0].x, active_points_[0].y);
  } else if (pressed_now && tab_ == Tab::kTouch &&
             kPadRect.contains(active_points_[0].x, active_points_[0].y)) {
    has_last_touch_ = true;
    last_x_ = active_points_[0].x;
    last_y_ = active_points_[0].y;
  }
  was_pressed_ = pressed_now;
}

void App::render_header(lgfx::LGFX_Sprite& canvas) const {
  canvas.setFont(&fonts::Font0);
  canvas.setTextSize(1);
  canvas.setTextDatum(lgfx::top_left);

  // Row 1: title left, build version + image hash right.
  canvas.setTextColor(kTextPrimary);
  canvas.drawString("M5Stack CoreS3", 8, 6);

  const std::string build = format_build_label(build_version_, build_hash_, kMaxBuildLabel);
  if (!build.empty()) {
    canvas.setTextColor(kTextMuted);
    canvas.setTextDatum(lgfx::top_right);
    canvas.drawString(build.c_str(), kWidth - 8, 6);
    canvas.setTextDatum(lgfx::top_left);
  }

  // Row 2: uptime left, battery center/right, active touch badge far right.
  const uint32_t total_sec = clock_.millis() / 1000;
  char up_buf[24];
  std::snprintf(up_buf, sizeof up_buf, "up %02u:%02u", static_cast<unsigned>(total_sec / 60),
                static_cast<unsigned>(total_sec % 60));
  canvas.setTextColor(kTextMuted);
  canvas.drawString(up_buf, 8, 22);

  const int pct = power_.battery_percent();
  const int mv = power_.battery_mv();
  const bool chg = power_.is_charging();
  char bat_buf[40];
  if (pct >= 0 && mv > 0) {
    std::snprintf(bat_buf, sizeof bat_buf, "bat %d%% %d.%02dV%s", pct, mv / 1000, (mv % 1000) / 10,
                  chg ? " CHG" : "");
  } else if (pct >= 0) {
    std::snprintf(bat_buf, sizeof bat_buf, "bat %d%%%s", pct, chg ? " CHG" : "");
  } else {
    std::snprintf(bat_buf, sizeof bat_buf, "bat --");
  }
  canvas.setTextColor(chg ? kOkGreen : kTextPrimary);
  canvas.drawString(bat_buf, 96, 22);

  char touch_buf[16];
  std::snprintf(touch_buf, sizeof touch_buf, "T:%zu", active_count_);
  canvas.setTextColor(active_count_ > 0 ? kAccentCyan : kTextMuted);
  canvas.setTextDatum(lgfx::top_right);
  canvas.drawString(touch_buf, kWidth - 8, 22);
  canvas.setTextDatum(lgfx::top_left);

  canvas.drawFastHLine(2, 36, kWidth - 4, kHeaderSep);
}

void App::render_touch_view(lgfx::LGFX_Sprite& canvas) const {
  canvas.fillRect(kPadRect.x, kPadRect.y, kPadRect.w, kPadRect.h, kPanelBg);

  // Subtle calibration grid inside the touch pad.
  for (int gx = kPadRect.x + 38; gx < kPadRect.x + kPadRect.w; gx += 38) {
    canvas.drawFastVLine(gx, kPadRect.y + 1, kPadRect.h - 2, kGridLine);
  }
  for (int gy = kPadRect.y + 39; gy < kPadRect.y + kPadRect.h; gy += 39) {
    canvas.drawFastHLine(kPadRect.x + 1, gy, kPadRect.w - 2, kGridLine);
  }
  canvas.drawRect(kPadRect.x, kPadRect.y, kPadRect.w, kPadRect.h, kBtnBorder);

  // Status bar along top inside the pad.
  canvas.setTextColor(kTextMuted);
  char info[64];
  if (has_last_touch_) {
    std::snprintf(info, sizeof info, "Touch pad  taps:%d  last:(%d,%d)", tap_count_, last_x_,
                  last_y_);
  } else {
    std::snprintf(info, sizeof info, "Touch pad  tap or drag (2-point)");
  }
  canvas.drawString(info, kPadRect.x + 6, kPadRect.y + 6);

  // Previous tap markers.
  for (std::size_t i = 0; i < marker_count_; ++i) {
    const auto& m = markers_[i];
    if (kPadRect.contains(m.x, m.y)) {
      canvas.fillCircle(m.x, m.y, 2, kTextMuted);
    }
  }

  // Live active touch crosshairs.
  const uint32_t colors[hal::Touch::kMaxPoints] = {kAccentCyan, kAccentYellow};
  for (std::size_t i = 0; i < active_count_; ++i) {
    const auto& p = active_points_[i];
    const uint32_t col = colors[i % hal::Touch::kMaxPoints];
    if (kPadRect.contains(p.x, p.y)) {
      canvas.drawFastHLine(kPadRect.x + 1, p.y, kPadRect.w - 2, col);
      canvas.drawFastVLine(p.x, kPadRect.y + 1, kPadRect.h - 2, col);
      canvas.drawCircle(p.x, p.y, 10, col);
      canvas.fillCircle(p.x, p.y, 3, col);
    }
    char lbl[24];
    std::snprintf(lbl, sizeof lbl, "P%u(%d,%d)", static_cast<unsigned>(p.id), p.x, p.y);
    canvas.setTextColor(col);
    const int ly = kPadRect.y + kPadRect.h - 14 - static_cast<int>(i) * 12;
    canvas.drawString(lbl, kPadRect.x + 6, ly);
  }
}

void App::render_i2c_view(lgfx::LGFX_Sprite& canvas) const {
  canvas.fillRect(kPadRect.x, kPadRect.y, kPadRect.w, kPadRect.h, kPanelBg);
  canvas.drawRect(kPadRect.x, kPadRect.y, kPadRect.w, kPadRect.h, kBtnBorder);

  // Summary row.
  const int ok = i2c_expected_ok();
  const int total = static_cast<int>(cores3_i2c::kExpectedCount);
  char summary[64];
  std::snprintf(summary, sizeof summary, "Internal I2C (G12/G11)  %d/%d OK  scan #%d", ok, total,
                i2c_scan_count_);
  canvas.setTextColor(ok == total ? kOkGreen : kAccentYellow);
  canvas.drawString(summary, kPadRect.x + 6, kPadRect.y + 6);

  // 2-column table of the 9 expected CoreS3 chips.
  constexpr int kColWidth = 148;
  constexpr int kRowH = 22;
  constexpr int kStartY = kPadRect.y + 24;
  for (std::size_t i = 0; i < cores3_i2c::kExpectedCount; ++i) {
    const auto& dev = cores3_i2c::kExpectedDevices[i];
    const bool present = i2c_expected_[i];
    const int col = static_cast<int>(i / 5);
    const int row = static_cast<int>(i % 5);
    const int x = kPadRect.x + 6 + col * kColWidth;
    const int y = kStartY + row * kRowH;

    // Status pill.
    canvas.fillRoundRect(x, y, 28, 14, 3, present ? kOkGreen : kErrRed);
    canvas.setTextColor(0x000000u);
    canvas.setTextDatum(lgfx::middle_center);
    canvas.drawString(present ? "OK" : "NO", x + 14, y + 7);
    canvas.setTextDatum(lgfx::top_left);

    char line[32];
    std::snprintf(line, sizeof line, "0x%02X %s", dev.address, dev.chip);
    canvas.setTextColor(present ? kTextPrimary : kTextMuted);
    canvas.drawString(line, x + 33, y + 3);
  }

  // Extra addresses footer if any unknown devices responded.
  char extra[64];
  if (i2c_extra_count_ == 0) {
    std::snprintf(extra, sizeof extra, "Extra devices: none (BMM150 is on BMI270 aux)");
    canvas.setTextColor(kTextMuted);
  } else {
    int pos = std::snprintf(extra, sizeof extra, "Extra:");
    for (std::size_t i = 0; i < i2c_extra_count_ && pos < static_cast<int>(sizeof extra) - 6; ++i) {
      pos += std::snprintf(extra + pos, sizeof extra - static_cast<std::size_t>(pos), " 0x%02X",
                           i2c_extra_addrs_[i]);
    }
    canvas.setTextColor(kAccentCyan);
  }
  canvas.drawString(extra, kPadRect.x + 6, kPadRect.y + kPadRect.h - 14);
}

void App::render_footer(lgfx::LGFX_Sprite& canvas) const {
  draw_button(canvas, kTabTouchRect, "Touch", tab_ == Tab::kTouch);
  draw_button(canvas, kTabI2cRect, "I2C Scan", tab_ == Tab::kI2c);
  draw_button(canvas, kActionRect, tab_ == Tab::kTouch ? "Clear" : "Rescan", false);
}

void App::render(lgfx::LGFX_Sprite& canvas) const {
  canvas.fillScreen(kBg);
  render_header(canvas);
  if (tab_ == Tab::kTouch) {
    render_touch_view(canvas);
  } else {
    render_i2c_view(canvas);
  }
  render_footer(canvas);
  // 1 px perimeter border: verifies display offset and rotation on hardware.
  canvas.drawRect(0, 0, kWidth, kHeight, kBorder);
}
