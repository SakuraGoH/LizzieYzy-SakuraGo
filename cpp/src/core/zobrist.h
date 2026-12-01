#pragma once

#include <array>
#include <cstdint>

namespace lizzie {

/** Zobrist hashing: one random key per (x, y, colour). */
class Zobrist {
 public:
  static Zobrist& instance();

  std::uint64_t stone(int x, int y, int colorIndex) const;
  std::uint64_t turn() const { return turnKey_; }

 private:
  Zobrist();
  static constexpr int kMax = 25;
  std::array<std::array<std::array<std::uint64_t, 3>, kMax>, kMax> keys_{};
  std::uint64_t turnKey_ = 0;
};

}  // namespace lizzie
