#include "core/presets.hpp"

namespace bc {
namespace {

constexpr Preset kPresets[] = {
    {"novice", {3, false}, 15},
    {"classic", {4, false}, 10},
    {"master", {6, true}, 12},
};

}  // namespace

int presetCount() noexcept {
  return static_cast<int>(sizeof(kPresets) / sizeof(Preset));
}

bool isValidPresetIdx(int idx) noexcept {
  return idx >= 0 && idx < presetCount();
}

const Preset& presetByIdx(int idx) { return kPresets[idx]; }

int presetForSettings(const GameConfig& cfg, int attemptLimit) noexcept {
  for (int i = 0; i < presetCount(); ++i) {
    const Preset& p = kPresets[i];
    if (p.config.length != cfg.length ||
        p.config.allowRepeat != cfg.allowRepeat) {
      continue;
    }
    if (attemptLimit >= 0 && p.attemptLimit != attemptLimit) {
      continue;
    }
    return i;
  }
  return -1;
}

}  // namespace bc
