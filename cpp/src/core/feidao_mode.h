#pragma once

#include <vector>

#include "core/stone.h"

namespace lizzie {

/**
 * Feidao (飞刀围棋) item rules — port of the Java `FeidaoMode`.
 *
 * 11x11 board; each side owns three items. A dagger lets the owner play two
 * stones in a row, a sickle three. The trigger positions are chosen randomly in
 * a move window (per side, every 3rd stone apart) and the item fires right
 * before the owner's next move.
 */
class FeidaoMode {
 public:
  enum class Type { Dagger = 0, Sickle = 1 };

  static constexpr int kUsesPerSide = 3;
  static constexpr int kBoardSize = 11;
  static constexpr int kPlatformMoveOffset = 4;
  static constexpr int kMinStone = 11 + kPlatformMoveOffset;

  static int maxStoneFor(Type type);

  static bool isRunning();
  static Type type();
  static int chainLength();
  static int remaining(Stone color);
  static bool isArmed(Stone color);
  static bool hasForcedColor();
  static Stone forcedColor();
  static bool isForcedTurnFor(Stone color);
  /** Consume the "same side keeps playing" marker (Empty when there is none). */
  static Stone takePendingChain();
  static int stoneCount();

  /** Start a game; a zero seed uses std::random_device. */
  static void startGame(Type type, unsigned int seed = 0);
  static void stopGame();
  /** Undo/navigation interrupts a chain so the next move is not forced. */
  static void cancelChain();

  /** Record a placed stone and advance the item state machine. */
  static void onStonePlaced(Stone color);

  /** Sorted trigger ordinals (per-side move numbers) — exposed for tests. */
  static std::vector<int> triggersFor(Stone color);

 private:
  static void resetState();
  static void generateTriggers(unsigned int seed);
};

}  // namespace lizzie
