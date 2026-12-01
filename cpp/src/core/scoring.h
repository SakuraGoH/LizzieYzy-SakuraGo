// Score estimation.
//
// `scoreBoard` computes area/territory scores (flood filling empty regions and
// attributing them to the only colour that borders them) and produces the
// B+/W+ result string; `territoryMap` returns the same ownership per point for
// the on-board estimate overlay.
#pragma once

#include <string>
#include <vector>

#include "core/board.h"
#include "core/rules.h"

namespace lizzie {

/** Territory/score summary (counterpart of the Java `ScoreResult`). */
struct ScoreResult {
  int blackAlive = 0;
  int blackTerritory = 0;
  int whiteAlive = 0;
  int whiteTerritory = 0;
  int neutralPoints = 0;
  int blackCaptures = 0;
  int whiteCaptures = 0;
  double komi = 7.5;
  ScoringRule rule = ScoringRule::Area;

  double blackScore() const;
  double whiteScore() const;

  /** "B+3.5", "W+0.5" or "Draw". */
  std::string resultString() const;
};

ScoreResult scoreBoard(const Board& board, double komi, ScoringRule rule);

/** Per-point ownership for the empty area (Black/White territory, Empty = neutral). */
std::vector<Stone> territoryMap(const Board& board);

}  // namespace lizzie
