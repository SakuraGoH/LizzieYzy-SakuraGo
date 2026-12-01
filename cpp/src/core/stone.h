#pragma once

#include <cstdint>

namespace lizzie {

enum class Stone : std::uint8_t {
  Empty = 0,
  Black = 1,
  White = 2,
};

inline Stone opposite(Stone s) {
  if (s == Stone::Black) return Stone::White;
  if (s == Stone::White) return Stone::Black;
  return Stone::Empty;
}

inline bool isBlack(Stone s) { return s == Stone::Black; }
inline bool isWhite(Stone s) { return s == Stone::White; }
inline bool isEmpty(Stone s) { return s == Stone::Empty; }

}  // namespace lizzie
