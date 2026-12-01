#include <cassert>
#include <cmath>
#include <iostream>
#include <string>

#include "core/board.h"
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

  std::cout << (failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
