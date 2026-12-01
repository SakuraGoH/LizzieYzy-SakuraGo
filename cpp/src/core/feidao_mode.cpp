#include "core/feidao_mode.h"

#include <algorithm>
#include <cstdlib>
#include <random>

namespace lizzie {
namespace {

struct State {
  bool running = false;
  FeidaoMode::Type type = FeidaoMode::Type::Dagger;
  int remaining[2] = {FeidaoMode::kUsesPerSide, FeidaoMode::kUsesPerSide};
  int extra[2] = {0, 0};
  int plays[2] = {0, 0};
  int stoneCount = 0;
  std::vector<int> triggers[2];
  int triggerPos[2] = {0, 0};
  Stone forcedColor = Stone::Empty;
  Stone pendingChain = Stone::Empty;
};

State& state() {
  static State value;
  return value;
}

int indexOf(Stone color) { return color == Stone::Black ? 0 : 1; }

}  // namespace

int FeidaoMode::maxStoneFor(Type type) {
  return type == Type::Sickle ? 48 + 12 + kPlatformMoveOffset : 48 + 6 + kPlatformMoveOffset;
}

bool FeidaoMode::isRunning() { return state().running; }

FeidaoMode::Type FeidaoMode::type() { return state().type; }

int FeidaoMode::chainLength() { return state().type == Type::Sickle ? 3 : 2; }

int FeidaoMode::remaining(Stone color) { return state().remaining[indexOf(color)]; }

bool FeidaoMode::isArmed(Stone color) {
  return state().running && state().extra[indexOf(color)] > 0;
}

bool FeidaoMode::hasForcedColor() {
  return state().running && state().forcedColor != Stone::Empty;
}

Stone FeidaoMode::forcedColor() { return state().forcedColor; }

bool FeidaoMode::isForcedTurnFor(Stone color) {
  return hasForcedColor() && state().forcedColor == color;
}

Stone FeidaoMode::takePendingChain() {
  const Stone result = state().pendingChain;
  state().pendingChain = Stone::Empty;
  return result;
}

int FeidaoMode::stoneCount() { return state().stoneCount; }

void FeidaoMode::resetState() {
  State& s = state();
  s = State{};
  s.triggers[0].clear();
  s.triggers[1].clear();
}

void FeidaoMode::generateTriggers(unsigned int seed) {
  State& s = state();
  const int minOrdinal = kMinStone / 2;
  const int maxOrdinal = (maxStoneFor(s.type) + 1) / 2;
  std::mt19937 generator(seed != 0 ? seed : std::random_device{}());
  std::uniform_int_distribution<int> distribution(minOrdinal, maxOrdinal);
  for (int side = 0; side < 2; ++side) {
    std::vector<int>& list = s.triggers[side];
    list.clear();
    int guard = 0;
    while (static_cast<int>(list.size()) < kUsesPerSide && guard++ < 2000) {
      const int candidate = distribution(generator);
      bool ok = true;
      for (const int existing : list) {
        if (std::abs(existing - candidate) < 3) {
          ok = false;
          break;
        }
      }
      if (ok) list.push_back(candidate);
    }
    std::sort(list.begin(), list.end());
  }
}

void FeidaoMode::startGame(Type type, unsigned int seed) {
  resetState();
  State& s = state();
  s.type = type;
  generateTriggers(seed);
  s.running = true;
}

void FeidaoMode::stopGame() { resetState(); }

void FeidaoMode::cancelChain() {
  State& s = state();
  s.forcedColor = Stone::Empty;
  s.pendingChain = Stone::Empty;
  s.extra[0] = 0;
  s.extra[1] = 0;
}

void FeidaoMode::onStonePlaced(Stone color) {
  State& s = state();
  if (!s.running) return;
  s.pendingChain = Stone::Empty;
  ++s.stoneCount;
  const int idx = indexOf(color);
  ++s.plays[idx];
  if (s.extra[idx] > 0) {
    --s.extra[idx];
    s.forcedColor = color;
    s.pendingChain = color;
    return;
  }
  s.forcedColor = Stone::Empty;
  // Arm the opponent's next move.
  const Stone next = color == Stone::Black ? Stone::White : Stone::Black;
  const int nextIdx = indexOf(next);
  const int nextStoneNumber = s.stoneCount + 1;
  if (nextStoneNumber < kMinStone) return;
  if (s.remaining[nextIdx] <= 0) return;
  std::vector<int>& list = s.triggers[nextIdx];
  int& pos = s.triggerPos[nextIdx];
  if (pos >= static_cast<int>(list.size())) return;
  if (s.plays[nextIdx] + 1 < list[static_cast<std::size_t>(pos)]) return;
  ++pos;
  --s.remaining[nextIdx];
  s.extra[nextIdx] = chainLength() - 1;
}

std::vector<int> FeidaoMode::triggersFor(Stone color) { return state().triggers[indexOf(color)]; }

}  // namespace lizzie
