#include <cstdio>
#include <string>
#include <vector>

#include "core/feidao_mode.h"

using lizzie::FeidaoMode;
using lizzie::Stone;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}

Stone otherColor(Stone color) { return color == Stone::Black ? Stone::White : Stone::Black; }
}  // namespace

int main() {
  FeidaoMode::startGame(FeidaoMode::Type::Dagger, 42);
  check(FeidaoMode::isRunning(), "feidao running");
  check(FeidaoMode::chainLength() == 2, "dagger chains two stones");
  check(FeidaoMode::remaining(Stone::Black) == 3 && FeidaoMode::remaining(Stone::White) == 3,
        "three items per side");

  const auto black = FeidaoMode::triggersFor(Stone::Black);
  const auto white = FeidaoMode::triggersFor(Stone::White);
  check(black.size() == 3 && white.size() == 3, "three triggers generated");
  bool sortedAndSpaced = true;
  for (const auto* list : {&black, &white}) {
    for (std::size_t i = 0; i < list->size(); ++i) {
      if (i > 0 && ((*list)[i] - (*list)[i - 1]) < 3) sortedAndSpaced = false;
      if ((*list)[i] < FeidaoMode::kMinStone / 2) sortedAndSpaced = false;
      if ((*list)[i] > (FeidaoMode::maxStoneFor(FeidaoMode::Type::Dagger) + 1) / 2) {
        sortedAndSpaced = false;
      }
    }
  }
  check(sortedAndSpaced, "triggers sorted, spaced and inside the window");

  // Simulate a game honouring the forced colours.
  Stone color = Stone::Black;
  int longestChain = 1;
  int currentChain = 1;
  Stone previous = Stone::Empty;
  for (int move = 0; move < 120; ++move) {
    FeidaoMode::onStonePlaced(color);
    if (color == previous) {
      ++currentChain;
    } else {
      currentChain = 1;
    }
    longestChain = std::max(longestChain, currentChain);
    previous = color;
    const Stone chain = FeidaoMode::takePendingChain();
    color = chain != Stone::Empty ? chain : otherColor(color);
  }
  check(longestChain >= 2, "a chain of two was played");
  check(FeidaoMode::remaining(Stone::Black) < 3 && FeidaoMode::remaining(Stone::White) < 3,
        "items were consumed");

  FeidaoMode::startGame(FeidaoMode::Type::Sickle, 7);
  check(FeidaoMode::chainLength() == 3, "sickle chains three stones");
  const auto sickle = FeidaoMode::triggersFor(Stone::Black);
  bool insideSickleWindow = !sickle.empty();
  for (const int value : sickle) {
    if (value > (FeidaoMode::maxStoneFor(FeidaoMode::Type::Sickle) + 1) / 2) {
      insideSickleWindow = false;
    }
  }
  check(insideSickleWindow, "sickle triggers inside the window");

  // Forced colour handling and cancellation.
  FeidaoMode::startGame(FeidaoMode::Type::Sickle, 3);
  Stone forced = Stone::Empty;
  int guard = 0;
  while (forced == Stone::Empty && guard++ < 200) {
    FeidaoMode::onStonePlaced(Stone::Black);
    FeidaoMode::onStonePlaced(Stone::White);
    FeidaoMode::takePendingChain();
    if (FeidaoMode::hasForcedColor()) forced = FeidaoMode::forcedColor();
  }
  check(forced != Stone::Empty, "a forced colour appeared");
  check(FeidaoMode::isForcedTurnFor(forced), "forced turn query");
  FeidaoMode::cancelChain();
  check(!FeidaoMode::hasForcedColor(), "cancel clears the forced colour");

  FeidaoMode::stopGame();
  check(!FeidaoMode::isRunning(), "stop resets the mode");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
