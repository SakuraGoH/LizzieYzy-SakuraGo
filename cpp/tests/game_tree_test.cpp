#include <chrono>
#include <cstdio>
#include <string>

#include "core/game_tree.h"

using namespace lizzie;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}
}  // namespace

int main() {
  GameTree tree(5, 5);
  check(tree.nodeCount() == 1 && tree.currentId() == 0, "tree starts at root");

  const int first = tree.play(1, 1, Stone::Black);
  check(first == 1, "first move creates node 1");
  check(tree.currentData().lastX == 1 && tree.currentData().lastY == 1, "last move stored");
  check(!tree.blacksTurn(), "white to play after black move");

  check(tree.back() && tree.currentId() == 0, "back to root");
  const int again = tree.play(1, 1, Stone::Black);
  check(again == first && tree.nodeCount() == 2, "replaying the same move reuses the node");

  check(tree.back() && tree.currentId() == 0, "back to root again");
  const int variation = tree.play(2, 2, Stone::White);
  check(variation == 2, "second root child created");
  check(tree.children(0).size() == 2, "root has two children");
  check(tree.mainLine().size() == 2 && tree.mainLine()[1] == 1, "main line follows first child");

  check(tree.promote(variation), "promote variation");
  check(tree.children(0).front() == variation, "promoted node becomes first child");
  check(tree.mainLine()[1] == variation, "main line switched");

  check(tree.goTo(first) && tree.currentId() == first, "navigate to node");

  // capture: black surrounds a white stone.
  {
    GameTree captureTree(5, 5);
    captureTree.play(1, 0, Stone::Black);
    captureTree.play(1, 1, Stone::White);
    captureTree.play(0, 1, Stone::Black);
    captureTree.play(2, 1, Stone::Black);
    captureTree.play(1, 2, Stone::Black);
    check(captureTree.currentData().stones[1 * 5 + 1] == Stone::Empty, "white stone captured");
    check(captureTree.currentData().blackCaptures == 1, "capture count");
  }

  // suicide is rejected.
  {
    GameTree suicideTree(5, 5);
    suicideTree.play(0, 1, Stone::Black);
    suicideTree.play(1, 0, Stone::Black);
    suicideTree.play(2, 1, Stone::Black);
    suicideTree.play(1, 2, Stone::Black);
    const int suicide = suicideTree.play(1, 1, Stone::White);
    check(suicide == -1, "suicide rejected");
    check(suicideTree.nodeCount() == 5, "no node created for suicide");
  }

  // path / pass
  {
    GameTree pathTree(9, 9);
    pathTree.play(2, 2, Stone::Black);
    pathTree.play(6, 6, Stone::White);
    const int passId = pathTree.pass(Stone::Black);
    check(passId > 0 && pathTree.node(passId).pass, "pass node created");
    const std::vector<int> path = pathTree.pathTo(passId);
    check(path.size() == 4 && path.front() == 0 && path.back() == passId, "path to node");
  }

  // root position replacement (setup mode)
  {
    GameTree setup(9, 9);
    BoardData data = setup.currentData();
    data.stones[0] = Stone::Black;
    data.stones[80] = Stone::White;
    setup.setRootData(data);
    check(setup.nodeCount() == 1, "setRootData keeps a single node");
    check(setup.currentData().stones[0] == Stone::Black, "root stone applied");
    check(setup.currentData().stones[80] == Stone::White, "second root stone applied");
  }
  // comments, markups and winrate storage
  {
    GameTree annotated(9, 9);
    const int move = annotated.play(2, 2, Stone::Black);
    annotated.setComment(move, "good move");
    annotated.setWinrate(move, 57.5);
    MarkupMap markups;
    markups[{2, 2}] = Markup::Triangle;
    annotated.setMarkups(move, markups);
    check(annotated.comment(move) == "good move", "comment stored");
    check(annotated.winrate(move) == 57.5, "winrate stored");
    check(annotated.markups(move).size() == 1, "markup stored");
  }

  // forward / nextSibling navigation across variations
  {
    GameTree nav(9, 9);
    const int a = nav.play(2, 2, Stone::Black);
    const int b = nav.play(6, 6, Stone::White);
    nav.goTo(a);
    const int c = nav.play(4, 4, Stone::White);
    check(nav.children(a).size() == 2, "two continuations after the first move");
    nav.goTo(a);
    check(nav.forward(0) && nav.currentId() == b, "forward follows first child");
    nav.goTo(b);
    check(nav.nextSibling() && nav.currentId() == c, "nextSibling reaches the variation");
    check(nav.back() && nav.currentId() == a, "back from variation to its parent");
  }

  // removeSubtree
  {
    GameTree prune(9, 9);
    const int a = prune.play(2, 2, Stone::Black);
    prune.play(6, 6, Stone::White);
    prune.goTo(a);
    prune.play(3, 3, Stone::White);
    const int before = prune.nodeCount();
    prune.goTo(a);
    check(prune.removeSubtree(prune.children(a).back()), "remove variation");
    check(prune.nodeCount() == before - 1, "node count shrinks");
    check(prune.children(a).size() == 1, "only main continuation remains");
  }

  // Long game: build and walk a 300-move line without variations.
  {
    const auto started = std::chrono::steady_clock::now();
    GameTree longGame(19, 19);
    Stone colour = Stone::Black;
    int placed = 0;
    for (int y = 0; y < 19 && placed < 300; ++y) {
      for (int x = 0; x < 19 && placed < 300; ++x) {
        longGame.play(x, y, colour);
        colour = colour == Stone::Black ? Stone::White : Stone::Black;
        ++placed;
      }
    }
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                             std::chrono::steady_clock::now() - started)
                             .count();
    check(placed == 300 && longGame.moveNumber() == 300, "300-move game built");
    check(longGame.pathTo(longGame.currentId()).size() == 301, "path has 301 nodes");
    longGame.goTo(0);
    check(longGame.moveNumber() == 0, "long game rewinds to the root");
    longGame.goTo(longGame.mainLine().back());
    check(longGame.moveNumber() == 300, "long game jumps to the last move");
    check(elapsed < 5000, "300-move game stays fast");
  }

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
