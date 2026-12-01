#pragma once

#include <cstdio>
#include <string>

namespace lizzie {

/** Time control (main time + byo-yomi), forwarded to the engine via GTP. */
struct TimeControl {
  int mainTimeSec = 0;
  int byoTimeSec = 0;
  int byoCount = 0;
  bool countdown = false;  // byo-yomi counts down instead of resetting

  bool enabled() const { return mainTimeSec > 0 || byoTimeSec > 0; }

  /** `time_settings <main> <byo> <count>` */
  std::string toGtpSettings() const {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "time_settings %d %d %d", mainTimeSec, byoTimeSec,
                  byoCount);
    return std::string(buffer);
  }

  /** Human readable form, e.g. "30:00 + 5x30s". */
  std::string describe() const {
    if (!enabled()) return "none";
    char buffer[96];
    std::snprintf(buffer, sizeof(buffer), "%02d:%02d + %dx%ds", mainTimeSec / 60, mainTimeSec % 60,
                  byoCount, byoTimeSec);
    return std::string(buffer);
  }
};

}  // namespace lizzie
