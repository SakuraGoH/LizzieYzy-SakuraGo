#include <QString>

#include <cmath>
#include <cstdio>
#include <string>

#include "engine/analysis.h"

using namespace lizzie;

namespace {
int failures = 0;

void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}
}  // namespace

int main() {
  // ---- single candidate ----
  {
    const AnalysisInfo info = parseAnalysisLine(
        "info move D4 visits 100 utility 0.5 winrate 0.55 scoreMean 1.2 scoreStdev 3.1 "
        "pv D4 Q16 D16");
    check(info.moves.size() == 1, "one candidate parsed");
    if (!info.moves.empty()) {
      const MoveInfo& m = info.moves.front();
      check(m.move == QStringLiteral("D4"), "candidate move");
      check(m.visits == 100, "candidate visits");
      check(std::abs(m.winrate - 0.55) < 1e-9, "candidate winrate");
      check(std::abs(m.scoreMean - 1.2) < 1e-9, "candidate scoreMean");
      check(m.pv.size() == 3, "principal variation parsed");
      check(m.pv[1] == QStringLiteral("Q16"), "pv second move");
    }
  }

  // ---- multiple candidates in one line ----
  {
    const AnalysisInfo info = parseAnalysisLine(
        "info move Q16 visits 50 winrate 0.48 pv Q16 D4 "
        "move D16 visits 30 winrate 0.47 pv D16");
    check(info.moves.size() == 2, "two candidates parsed");
    check(info.moves[0].visits == 50 && info.moves[1].visits == 30, "candidate visits split");
  }

  // ---- ownership ----
  {
    const AnalysisInfo info =
        parseAnalysisLine("info move D4 visits 10 winrate 0.5 ownership 0.1 0.2 -0.3");
    check(info.hasOwnership, "ownership flag");
    check(info.ownership.size() == 3, "ownership values");
  }

  // ---- gtp response ----
  {
    check(parseGtpResponseMove("= D4") == QStringLiteral("D4"), "gtp move response");
    check(parseGtpResponseMove("= pass") == QStringLiteral("pass"), "gtp pass response");
    check(parseGtpResponseMove("= resign") == QStringLiteral("resign"), "gtp resign response");
  }

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
