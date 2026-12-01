#include <cstdio>
#include <string>

#include "core/gib.h"

using namespace lizzie;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}
}  // namespace

int main() {
  const std::string gib =
      "\\[GAMEINFOMAIN=GONGJE:65,0,0]\r\n"
      "\\[GAMEBLACKNAME=Lee Sedol]\r\n"
      "\\[GAMEWHITENAME=AlphaGo]\r\n"
      "INI 19 0 2\r\n"
      "STO 0 0 1 3 3\r\n"
      "STO 0 0 2 15 15\r\n"
      "SKI\r\n";

  const GibGame game = parseGib(gib);
  check(game.komi == 6.5, "komi from GONGJE");
  check(game.blackPlayer == "Lee Sedol", "black player");
  check(game.whitePlayer == "AlphaGo", "white player");
  check(game.handicap == 2, "handicap parsed");
  check(game.moves.size() == 5, "handicap + moves + pass");
  if (game.moves.size() == 5) {
    check(game.moves[0].color == Stone::Black && game.moves[0].x == 3 && game.moves[0].y == 15,
          "first handicap stone");
    check(game.moves[1].color == Stone::Black && game.moves[1].x == 15 && game.moves[1].y == 3,
          "second handicap stone");
    check(game.moves[2].color == Stone::Black && game.moves[2].x == 3 && game.moves[2].y == 3,
          "first real move");
    check(game.moves[3].color == Stone::White && game.moves[3].x == 15, "second real move");
    check(game.moves[4].pass, "pass parsed");
  }

  const GibGame plain = parseGib("STO 0 0 1 0 0\r\n");
  check(plain.moves.size() == 1 && plain.moves[0].x == 0, "minimal record");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
