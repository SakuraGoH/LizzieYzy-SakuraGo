#pragma once

#include <QString>

#include <vector>

namespace lizzie {

/** One analysed candidate move (KataGo / Leela Zero `info` output). */
struct MoveInfo {
  QString move;
  int visits = 0;
  double winrate = 0.0;  // 0..1, from the side to move
  double scoreMean = 0.0;
  double scoreStdev = 0.0;
  double utility = 0.0;
  double lcb = 0.0;
  double prior = 0.0;
  std::vector<QString> pv;
  std::vector<int> pvVisits;
};

struct AnalysisInfo {
  std::vector<MoveInfo> moves;
  std::vector<float> ownership;  // width*height, empty when absent
  bool hasOwnership = false;
};

/** Parse one `info ...` line from kata-analyze / lz-analyze / genmove_analyze. */
AnalysisInfo parseAnalysisLine(const QString& line);

/** Extract the move from a GTP response: "= D4", "= pass", "= resign". */
QString parseGtpResponseMove(const QString& response);

}  // namespace lizzie
