#pragma once

#include <string>
#include <vector>

#include "core/board.h"

namespace lizzie {

struct SgfMove {
  Stone color = Stone::Black;
  int x = -1;
  int y = -1;
  bool pass = false;
};

struct SgfGame {
  int size = 19;
  double komi = 7.5;
  std::string playerBlack;
  std::string playerWhite;
  std::vector<SgfMove> moves;
};

/** Parse the first branch of an SGF record (moves + basic root properties). */
SgfGame parseSgf(const std::string& text);

/** Serialise a game record. */
std::string writeSgf(const SgfGame& game);

/** Serialise the current main line of a board. */
std::string writeSgf(const Board& board, const SgfGame& info);

}  // namespace lizzie
