#include "core/zobrist.h"

namespace lizzie {

namespace {
std::uint64_t splitmix64(std::uint64_t& state) {
  std::uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31);
}
}  // namespace

Zobrist::Zobrist() {
  std::uint64_t state = 0x1234567890ABCDEFULL;
  for (auto& row : keys_)
    for (auto& cell : row)
      for (auto& key : cell) key = splitmix64(state);
  turnKey_ = splitmix64(state);
}

Zobrist& Zobrist::instance() {
  static Zobrist z;
  return z;
}

std::uint64_t Zobrist::stone(int x, int y, int colorIndex) const {
  if (x < 0 || y < 0 || x >= kMax || y >= kMax) return 0;
  return keys_[y][x][colorIndex];
}

}  // namespace lizzie
