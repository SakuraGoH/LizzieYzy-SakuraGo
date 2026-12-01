#pragma once

#include <string>

namespace lizzie {

/** Game metadata (counterpart of the Java `GameInfo`). */
struct GameInfo {
  double komi = 7.5;
  int handicap = 0;
  std::string playerBlack;
  std::string playerWhite;
  std::string result;
  std::string date;
  std::string event;
  std::string gameName;
};

}  // namespace lizzie
