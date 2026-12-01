#include <cstdio>
#include <string>

#include "core/sgf.h"

using namespace lizzie;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}
}  // namespace

int main() {
  const std::string sgf =
      "(;GM[1]FF[4]SZ[19]KM[6.5]PB[Black]PW[White]"
      ";B[pd];W[dp](;B[qp])(;B[dd]C[var]))";

  const SgfTree tree = parseSgfTree(sgf);
  check(tree.size == 19, "board size parsed");
  check(tree.komi == 6.5, "komi parsed");
  check(tree.playerBlack == "Black" && tree.playerWhite == "White", "players parsed");
  check(tree.children.size() == 1, "single root child");

  if (!tree.children.empty()) {
    const SgfTreeNode* cursor = &tree.children.front();
    if (cursor->color == Stone::Empty && !cursor->children.empty()) {
      cursor = &cursor->children.front();
    }
    const SgfTreeNode& first = *cursor;
    check(first.color == Stone::Black && first.x == 15 && first.y == 3, "B[pd] parsed");
    check(first.children.size() == 1, "white reply is the only child");
    if (!first.children.empty()) {
      const SgfTreeNode& second = first.children.front();
      check(second.color == Stone::White && second.x == 3 && second.y == 15, "W[dp] parsed");
      check(second.children.size() == 2, "two variations under W[dp]");
      if (second.children.size() == 2) {
        check(second.children[0].x == 16 && second.children[0].y == 15, "B[qp] variation");
        check(second.children[1].x == 3 && second.children[1].y == 3, "B[dd] variation");
        check(second.children[1].comment == "var", "comment parsed");
      }
    }
  }

  // Round trip.
  const std::string text = writeSgfTree(tree);
  const SgfTree reparsed = parseSgfTree(text);
  check(reparsed.size == 19 && reparsed.komi == 6.5, "round trip keeps root props");
  check(reparsed.children.size() == 1, "round trip keeps root child");
  if (!reparsed.children.empty()) {
    const SgfTreeNode* cursor = &reparsed.children.front();
    if (cursor->color == Stone::Empty && !cursor->children.empty()) {
      cursor = &cursor->children.front();
    }
    if (!cursor->children.empty()) {
      const SgfTreeNode& second = cursor->children.front();
      check(second.children.size() == 2, "round trip keeps variations");
      check(second.children.size() == 2 && second.children[1].comment == "var",
            "round trip keeps comment");
    } else {
      check(false, "round trip structure");
    }
  } else {
    check(false, "round trip structure");
  }

  // Pass moves.
  {
    const SgfTree passTree = parseSgfTree("(;SZ[9];B[];W[tt])");
    check(passTree.size == 9, "pass game size");
    const SgfTreeNode* cursor =
        passTree.children.empty() ? nullptr : &passTree.children.front();
    if (cursor && cursor->color == Stone::Empty && !cursor->children.empty()) {
      cursor = &cursor->children.front();
    }
    if (cursor && !cursor->children.empty()) {
      const SgfTreeNode& white = cursor->children.front();
      check(white.pass && white.color == Stone::White, "W[tt] parsed as pass");
    } else {
      check(false, "pass game structure");
    }
  }

  // Markup properties.
  {
    const SgfTree marked = parseSgfTree("(;SZ[19];B[pd]TR[dd][pp]SQ[qq])");
    const SgfTreeNode* cursor =
        marked.children.empty() ? nullptr : &marked.children.front();
    if (cursor && cursor->color == Stone::Empty && !cursor->children.empty()) {
      cursor = &cursor->children.front();
    }
    check(cursor && cursor->markups.size() == 3, "markups parsed");
    if (cursor && cursor->markups.size() == 3) {
      check(cursor->markups.at({3, 3}) == Markup::Triangle, "triangle markup");
      check(cursor->markups.at({15, 15}) == Markup::Triangle, "second triangle markup");
      check(cursor->markups.at({16, 16}) == Markup::Square, "square markup");
    }
    const std::string text = writeSgfTree(marked);
    check(text.find("TR[dd][pp]") != std::string::npos, "triangles written back");
    check(text.find("SQ[qq]") != std::string::npos, "square written back");
  }

  // Root metadata.
  {
    const SgfTree meta = parseSgfTree("(;SZ[19]KM[6.5]PB[Lee]PW[Cho]DT[2024-05-01]EV[Test Cup]RE[W+R])");
    check(meta.playerBlack == "Lee" && meta.playerWhite == "Cho", "players parsed");
    check(meta.date == "2024-05-01", "date parsed");
    check(meta.event == "Test Cup", "event parsed");
    check(meta.result == "W+R", "result parsed");
    const std::string text = writeSgfTree(meta);
    check(text.find("DT[2024-05-01]") != std::string::npos, "date written");
    check(text.find("EV[Test Cup]") != std::string::npos, "event written");
    check(text.find("RE[W+R]") != std::string::npos, "result written");
  }

  const lizzie::SgfTree handicap = lizzie::parseSgfTree("(;GM[1]SZ[19]HA[2]AB[dd][pp];W[pd])");
  check(handicap.setupBlack.size() == 2, "AB parsed");
  check(handicap.setupBlack[0] == std::make_pair(3, 3), "AB first point");
  const std::string again = lizzie::writeSgfTree(handicap);
  check(again.find("HA[2]") != std::string::npos, "HA written");
  check(again.find("AB[dd][pp]") != std::string::npos, "AB written");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
