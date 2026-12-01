#pragma once

#include <string>
#include <vector>

#include "core/sgf.h"

namespace lizzie {

/** Tygem GIB record (counterpart of the Java `GIBParser`). */
struct GibGame {
  int size = 19;
  double komi = 7.5;
  std::string blackPlayer;
  std::string whitePlayer;
  int handicap = 0;
  std::vector<SgfMove> moves;  // handicap stones first, then the game
};

GibGame parseGib(const std::string& text);

}  // namespace lizzie
