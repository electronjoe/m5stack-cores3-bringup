// Scenario runner: drives the CoreS3 app with a script and captures screen PNGs.
//
// Script format, one command per line ('#' starts a comment):
//   wait <ms>                          advance virtual time in 16 ms frames
//   battery <pct> [mv] [charging|discharging]  set fake battery state
//   build <ver> <hash>                 set firmware version + image hash
//   touch_down <id> <x> <y>            press touch point id (0 or 1) + step frame
//   touch_move <id> <x> <y>            move pressed touch point id + step frame
//   touch_up <id>                      release touch point id + step frame
//   tap <x> <y>                        press id 0 for one frame, then release
//   i2c_present <hex...>               mark 7-bit I2C address(es) present
//   i2c_missing <hex...>               mark 7-bit I2C address(es) missing
//   snapshot <name>                    render and write <name>.png
//
// With a golden directory, each snapshot is compared byte-for-byte against
// <golden>/<name>.png. On mismatch the runner writes <name>.diff.png (changed
// pixels in magenta) next to the output and reports failure. With update=true,
// goldens are overwritten instead.
#pragma once

#include <string>

namespace sim {

struct RunOptions {
  std::string out_dir;     // where snapshots are written (must exist)
  std::string golden_dir;  // empty = no comparison
  bool update_goldens = false;
  int scale = 1;  // also write <name>@<scale>x.png when > 1
};

// Returns 0 on success, non-zero on script error or golden mismatch.
int run_scenario(const std::string& script_path, const RunOptions& opts);

}  // namespace sim
