#pragma once

#include <cstdio>
#include <string>

namespace lizzie {

/** Time control (main time + byo-yomi), forwarded to the engine via GTP. */
struct TimeControl {
  enum class System { None, ByoYomi, Fischer, Absolute };

  System system = System::None;
  int mainTimeSec = 0;
  int incrementSec = 0;  // Fischer increment per move
  int byoTimeSec = 0;
  int byoCount = 0;
  bool countdown = false;  // byo-yomi counts down instead of resetting

  System effectiveSystem() const {
    if (system != System::None) return system;
    if (mainTimeSec > 0 || byoTimeSec > 0) return System::ByoYomi;
    return System::None;
  }

  bool enabled() const { return effectiveSystem() != System::None; }

  /** GTP time settings; Fischer uses the KataGo extension. */
  std::string toGtpSettings() const {
    char buffer[96];
    switch (effectiveSystem()) {
      case System::None:
        return "kata-time_settings none";
      case System::Absolute:
        std::snprintf(buffer, sizeof(buffer), "time_settings %d 0 0", mainTimeSec);
        return std::string(buffer);
      case System::Fischer:
        std::snprintf(buffer, sizeof(buffer), "kata-time_settings fischer %d %d", mainTimeSec,
                      incrementSec);
        return std::string(buffer);
      case System::ByoYomi:
        break;
    }
    std::snprintf(buffer, sizeof(buffer), "time_settings %d %d %d", mainTimeSec, byoTimeSec,
                  byoCount);
    return std::string(buffer);
  }

  /** Human readable form, e.g. "30:00 + 5x30s". */
  std::string describe() const {
    if (!enabled()) return "none";
    char buffer[96];
    switch (effectiveSystem()) {
      case System::Absolute:
        std::snprintf(buffer, sizeof(buffer), "%02d:%02d", mainTimeSec / 60, mainTimeSec % 60);
        return std::string(buffer);
      case System::Fischer:
        std::snprintf(buffer, sizeof(buffer), "%02d:%02d + %ds/move", mainTimeSec / 60,
                      mainTimeSec % 60, incrementSec);
        return std::string(buffer);
      default:
        break;
    }
    std::snprintf(buffer, sizeof(buffer), "%02d:%02d + %dx%ds", mainTimeSec / 60, mainTimeSec % 60,
                  byoCount, byoTimeSec);
    return std::string(buffer);
  }
};

}  // namespace lizzie
