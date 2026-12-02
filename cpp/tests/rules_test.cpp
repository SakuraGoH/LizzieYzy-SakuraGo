#include <cassert>
#include <cmath>
#include <iostream>
#include <string>

#include "core/board.h"
#include "core/scoring.h"
#include "core/time_control.h"
#include "core/sgf.h"

using namespace lizzie;

namespace {
int failures = 0;

void check(bool ok, const std::string& what) {
  if (ok) {
    std::cout << "[ OK ] " << what << "\n";
  } else {
    std::cout << "[FAIL] " << what << "\n";
    ++failures;
  }
}
}  // namespace

int main() {
  // ---- capture ----
  {
    Board b(5, 5);
    b.place(2, 1, Stone::Black);
    b.place(1, 2, Stone::Black);
    b.place(3, 2, Stone::Black);
    b.place(2, 2, Stone::White);
    check(b.at(2, 2) == Stone::White, "white stone placed");
    const bool ok = b.place(2, 3, Stone::Black);
    check(ok, "capturing move accepted");
    check(b.at(2, 2) == Stone::Empty, "captured white stone removed");
    check(b.data().blackCaptures == 1, "capture counted for black");
    check(b.moveNumber() == 5, "move number increased");
    check(!b.blacksTurn(), "turn passed to white");
  }

  // ---- suicide ----
  {
    Board b(5, 5);
    b.place(1, 2, Stone::Black);
    b.place(3, 2, Stone::Black);
    b.place(2, 1, Stone::Black);
    b.place(2, 3, Stone::Black);
    const bool ok = b.place(2, 2, Stone::White);
    check(!ok, "suicide rejected");
    check(b.at(2, 2) == Stone::Empty, "board unchanged after suicide");
  }

  // ---- pass / undo ----
  {
    Board b(9, 9);
    b.place(0, 0, Stone::Black);
    b.pass(Stone::White);
    check(b.moveNumber() == 2, "pass counts as a move");
    check(b.blacksTurn(), "turn after white pass");
    check(b.undo(), "undo works");
    check(b.moveNumber() == 1, "undo restores move number");
    check(b.at(0, 0) == Stone::Black, "undo keeps first stone");
  }

  // ---- simple ko predicate ----
  {
    Board b(9, 9);
    b.place(0, 0, Stone::Black);
    b.place(1, 0, Stone::White);
    BoardData fake = b.data();
    fake.hash = b.history().nodeAt(1).hash;  // position right before the last move
    check(b.history().violatesKo(fake), "ko recreate detected");
    fake.hash = 0;
    check(!b.history().violatesKo(fake), "normal position not ko");
  }

  // ---- sgf round trip ----
  {
    const std::string sgf = "(;GM[1]FF[4]SZ[19]KM[6.5]PB[Black]PW[White];B[pd];W[dd];B[pp])";
    const SgfGame game = parseSgf(sgf);
    check(game.size == 19, "sgf size");
    check(std::abs(game.komi - 6.5) < 1e-9, "sgf komi");
    check(game.moves.size() == 3, "sgf move count");
    check(game.moves[0].color == Stone::Black && game.moves[0].x == 15 && game.moves[0].y == 3,
          "sgf first move pd");
    const std::string out = writeSgf(game);
    check(out.find(";B[pd]") != std::string::npos, "sgf write keeps move");
    check(out.find("KM[6.5]") != std::string::npos, "sgf write keeps komi");
  }

  // ---- sgf from board ----
  {
    Board b(19, 19);
    b.place(15, 3, Stone::Black);
    b.place(3, 3, Stone::White);
    SgfGame info;
    const std::string out = writeSgf(b, info);
    check(out.find(";B[pd]") != std::string::npos, "board serialised to sgf");
  }

  // ---- scoring ----
  {
    Board b(9, 9);
    const ScoreResult empty = scoreBoard(b, 7.5, ScoringRule::Area);
    check(empty.neutralPoints == 81 && empty.blackTerritory == 0 && empty.whiteTerritory == 0,
          "empty board is all neutral");
  }
  {
    Board b(9, 9);
    for (int y = 0; y < 9; ++y) b.place(2, y, Stone::Black);
    for (int y = 0; y < 9; ++y) b.place(6, y, Stone::White);
    const ScoreResult area = scoreBoard(b, 7.5, ScoringRule::Area);
    check(area.blackAlive == 9 && area.whiteAlive == 9, "alive stones counted");
    check(area.blackTerritory == 18, "black territory left of the black wall");
    check(area.whiteTerritory == 18, "white territory right of the white wall");
    check(area.neutralPoints == 27, "middle region is neutral");
    check(area.resultString() == "W+7.5", "area score result W+7.5");
    const ScoreResult terr = scoreBoard(b, 7.5, ScoringRule::Territory);
    check(terr.resultString() == "W+7.5", "territory score result W+7.5");
  }

  // ---- rules json ----
  {
    const RuleSet chinese = RuleSet::chinese();
    const std::string json = chinese.toKataRulesJson();
    check(json.find("\"scoring\":\"AREA\"") != std::string::npos, "chinese rules use AREA scoring");
    check(json.find("\"ko\":\"SIMPLE\"") != std::string::npos, "chinese rules use SIMPLE ko");
    const RuleSet japanese = RuleSet::japanese();
    check(japanese.toKataRulesJson().find("\"scoring\":\"TERRITORY\"") != std::string::npos,
          "japanese rules use TERRITORY scoring");
  }
  // ---- time control ----
  {
    TimeControl tc;
    tc.mainTimeSec = 1800;
    tc.byoTimeSec = 30;
    tc.byoCount = 5;
    check(tc.enabled(), "time control enabled");
    check(tc.toGtpSettings() == "time_settings 1800 30 5", "time_settings command");
    check(tc.describe() == "30:00 + 5x30s", "time control description");
    const TimeControl none;
    check(!none.enabled() && none.describe() == "none", "disabled time control");

  Board gomoku(9, 9);
  gomoku.setNoCapture(true);
  gomoku.place(4, 4, Stone::White);
  gomoku.place(3, 4, Stone::Black);
  gomoku.place(5, 4, Stone::Black);
  gomoku.place(4, 3, Stone::Black);
  gomoku.place(4, 5, Stone::Black);
  check(gomoku.at(4, 4) == Stone::White, "gomoku mode keeps captured stones");
  check(gomoku.data().blackCaptures == 0, "gomoku mode records no captures");

  TimeControl absolute;
  absolute.system = TimeControl::System::Absolute;
  absolute.mainTimeSec = 600;
  check(absolute.toGtpSettings() == "time_settings 600 0 0", "absolute time command");

  TimeControl fischer;
  fischer.system = TimeControl::System::Fischer;
  fischer.mainTimeSec = 300;
  fischer.incrementSec = 10;
  check(fischer.toGtpSettings() == "kata-time_settings fischer 300 10",
        "fischer time command");
  check(fischer.describe() == "05:00 + 10s/move", "fischer description");
  }

  // ---- territory map ----
  {
    Board b(9, 9);
    for (int y = 0; y < 9; ++y) b.place(2, y, Stone::Black);
    for (int y = 0; y < 9; ++y) b.place(6, y, Stone::White);
    const std::vector<Stone> map = territoryMap(b);
    check(map.size() == 81, "territory map size");
    check(map[0] == Stone::Black, "left side belongs to black");
    check(map[static_cast<std::size_t>(b.index(8, 4))] == Stone::White,
          "right side belongs to white");
    check(map[static_cast<std::size_t>(b.index(4, 4))] == Stone::Empty, "middle is neutral");
  }
  // direct stone editing (setup dialog)
  {
    Board b(9, 9);
    b.setStone(0, 0, Stone::Black);
    check(b.at(0, 0) == Stone::Black, "setStone places a stone");
    b.setStone(0, 0, Stone::Empty);
    check(b.at(0, 0) == Stone::Empty, "setStone erases a stone");
  }
  std::cout << (failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}

