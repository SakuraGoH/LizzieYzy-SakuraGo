// SGF reading and writing.
//
// `parseSgf`/`writeSgf` handle a linear record and are used by tests and simple
// exports; `parseSgfTree`/`writeSgfTree` keep variations, comments (C), markups
// (TR/SQ/MA/CR), pass moves and the root properties SZ/KM/PB/PW/DT/EV/RE for
// the full game tree used by the UI.
#pragma once

#include <string>
#include <utility>
#include <vector>

#include "core/board.h"
#include "core/markup.h"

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

/** One node of a full SGF tree (variations included). */
struct SgfTreeNode {
  Stone color = Stone::Empty;  // Empty for the root/property node
  int x = -1;
  int y = -1;
  bool pass = false;
  std::string comment;
  MarkupMap markups;
  std::vector<SgfTreeNode> children;
};

struct SgfTree {
  int size = 19;
  double komi = 7.5;
  std::string playerBlack;
  std::string playerWhite;
  std::string date;
  std::string event;
  std::string result;
  std::string comment;
  std::vector<std::pair<int, int>> setupBlack;  // AB[] stones (handicap) at the root
  std::vector<SgfTreeNode> children;  // first moves (the main line comes first)
};

/** Parse a full SGF record including variations and comments. */
SgfTree parseSgfTree(const std::string& text);

/** Serialise a full SGF tree. */
std::string writeSgfTree(const SgfTree& tree);

/** Serialise a game record. */
std::string writeSgf(const SgfGame& game);

/** Serialise the current main line of a board. */
std::string writeSgf(const Board& board, const SgfGame& info);

}  // namespace lizzie
