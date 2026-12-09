#include "scenario.hpp"

#include <M5GFX.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include "app/app.hpp"
#include "png.hpp"
#include "sim_hal.hpp"

namespace sim {
namespace {

constexpr uint32_t kFrameMs = 16;

struct Sim {
  VirtualClock clock;
  FakePower power;
  FakeTouch touch;
  FakeI2cBus i2c;
  App app{clock, power, touch, i2c};
  M5Canvas canvas;

  Sim() {
    canvas.setColorDepth(16);  // same as the device panel
    canvas.createSprite(App::kWidth, App::kHeight);
  }

  void frame() {
    clock.advance(kFrameMs);
    app.update();
  }

  png::Image capture() {
    app.render(canvas);
    png::Image img;
    img.width = App::kWidth;
    img.height = App::kHeight;
    img.rgb.resize(static_cast<std::size_t>(img.width) * img.height * 3);
    canvas.readRectRGB(0, 0, img.width, img.height, img.rgb.data());  // R,G,B byte order
    return img;
  }
};

bool parse_hex_addr(const std::string& token, uint8_t& out) {
  char* end = nullptr;
  const unsigned long val = std::strtoul(token.c_str(), &end, 16);
  if (end == token.c_str() || *end != '\0' || val > 0x7F) return false;
  out = static_cast<uint8_t>(val);
  return true;
}

png::Image diff_image(const png::Image& actual, const png::Image& golden) {
  png::Image d = actual;
  const bool same_size = actual.width == golden.width && actual.height == golden.height;
  for (std::size_t i = 0; i + 2 < d.rgb.size(); i += 3) {
    const bool differs = !same_size || actual.rgb[i] != golden.rgb[i] ||
                         actual.rgb[i + 1] != golden.rgb[i + 1] ||
                         actual.rgb[i + 2] != golden.rgb[i + 2];
    if (differs) {
      d.rgb[i] = 255, d.rgb[i + 1] = 0, d.rgb[i + 2] = 255;
    } else {
      const uint8_t g =
          static_cast<uint8_t>((actual.rgb[i] + actual.rgb[i + 1] + actual.rgb[i + 2]) / 12);
      d.rgb[i] = d.rgb[i + 1] = d.rgb[i + 2] = g;
    }
  }
  return d;
}

int snapshot(Sim& sim, const std::string& name, const RunOptions& opts) {
  const png::Image img = sim.capture();
  const std::vector<uint8_t> bytes = png::encode(img);
  const std::string out_path = opts.out_dir + "/" + name + ".png";
  if (!png::write_file(out_path, bytes)) {
    std::fprintf(stderr, "cannot write %s\n", out_path.c_str());
    return 1;
  }
  if (opts.scale > 1) {
    png::write_file(opts.out_dir + "/" + name + "@" + std::to_string(opts.scale) + "x.png",
                    png::encode(png::scale(img, opts.scale)));
  }
  if (opts.golden_dir.empty()) return 0;

  const std::string golden_path = opts.golden_dir + "/" + name + ".png";
  if (opts.update_goldens) {
    if (!png::write_file(golden_path, bytes)) return 1;
    std::printf("updated golden %s\n", golden_path.c_str());
    return 0;
  }
  std::vector<uint8_t> golden;
  if (!png::read_file(golden_path, golden)) {
    std::fprintf(stderr, "FAIL %s: missing golden %s (run `make goldens`)\n", name.c_str(),
                 golden_path.c_str());
    return 1;
  }
  if (golden == bytes) return 0;

  png::Image gimg;
  const std::string diff_path = opts.out_dir + "/" + name + ".diff.png";
  if (png::decode(golden, gimg)) png::write_file(diff_path, png::encode(diff_image(img, gimg)));
  std::fprintf(stderr, "FAIL %s: differs from golden\n  actual: %s\n  golden: %s\n  diff:   %s\n",
               name.c_str(), out_path.c_str(), golden_path.c_str(), diff_path.c_str());
  return 1;
}

}  // namespace

int run_scenario(const std::string& script_path, const RunOptions& opts) {
  std::ifstream in(script_path);
  if (!in) {
    std::fprintf(stderr, "cannot open %s\n", script_path.c_str());
    return 2;
  }
  Sim sim;
  sim.frame();  // boot frame

  int failures = 0;
  std::string line;
  int lineno = 0;
  while (std::getline(in, line)) {
    ++lineno;
    const auto hash = line.find('#');
    if (hash != std::string::npos) line.erase(hash);
    std::istringstream ss(line);
    std::string cmd;
    if (!(ss >> cmd)) continue;

    auto error = [&](const char* msg) {
      std::fprintf(stderr, "%s:%d: %s\n", script_path.c_str(), lineno, msg);
      return 2;
    };

    if (cmd == "wait") {
      uint32_t ms = 0;
      if (!(ss >> ms)) return error("wait needs milliseconds");
      for (uint32_t t = 0; t < ms; t += kFrameMs) sim.frame();
    } else if (cmd == "battery") {
      int pct = 0;
      int mv = sim.power.battery_mv();
      bool charging = sim.power.is_charging();
      if (!(ss >> pct)) return error("battery needs a percentage");
      if (ss >> mv) {
        std::string mode;
        if (ss >> mode) {
          if (mode == "charging")
            charging = true;
          else if (mode == "discharging")
            charging = false;
          else
            return error("battery state must be charging or discharging");
        }
      }
      sim.power.set(pct, mv, charging);
    } else if (cmd == "build") {
      std::string version, hash_str;
      if (!(ss >> version >> hash_str)) return error("build needs a version and a hash");
      sim.app.set_build_info(version, hash_str);
    } else if (cmd == "touch_down") {
      int id = 0, x = 0, y = 0;
      if (!(ss >> id >> x >> y) || id < 0 ||
          !sim.touch.down(static_cast<uint8_t>(id), static_cast<int16_t>(x),
                          static_cast<int16_t>(y))) {
        return error("touch_down needs <id 0|1> <x> <y>");
      }
      sim.frame();
    } else if (cmd == "touch_move") {
      int id = 0, x = 0, y = 0;
      if (!(ss >> id >> x >> y) || id < 0 ||
          !sim.touch.move(static_cast<uint8_t>(id), static_cast<int16_t>(x),
                          static_cast<int16_t>(y))) {
        return error("touch_move needs pressed <id 0|1> <x> <y>");
      }
      sim.frame();
    } else if (cmd == "touch_up") {
      int id = 0;
      if (!(ss >> id) || id < 0 || !sim.touch.up(static_cast<uint8_t>(id))) {
        return error("touch_up needs <id 0|1>");
      }
      sim.frame();
    } else if (cmd == "tap") {
      int x = 0, y = 0;
      if (!(ss >> x >> y)) return error("tap needs <x> <y>");
      sim.touch.down(0, static_cast<int16_t>(x), static_cast<int16_t>(y));
      sim.frame();
      sim.touch.up(0);
      sim.frame();
    } else if (cmd == "i2c_present" || cmd == "i2c_missing") {
      const bool present = (cmd == "i2c_present");
      std::string tok;
      int count = 0;
      while (ss >> tok) {
        uint8_t addr = 0;
        if (!parse_hex_addr(tok, addr)) return error("invalid hex I2C address");
        sim.i2c.set_present(addr, present);
        ++count;
      }
      if (count == 0) return error("expected at least one hex I2C address");
    } else if (cmd == "snapshot") {
      std::string name;
      if (!(ss >> name)) return error("snapshot needs a name");
      failures += snapshot(sim, name, opts);
    } else {
      return error("unknown command");
    }
  }
  return failures == 0 ? 0 : 1;
}

}  // namespace sim
