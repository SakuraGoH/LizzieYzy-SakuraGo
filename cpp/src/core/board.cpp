#include "core/board.h"

#include <algorithm>
#include <sstream>

#include "core/zobrist.h"

namespace lizzie {

// ---------------------------------------------------------------- history

void BoardHistory::reset() {
  nodes_.clear();
  BoardData initial;
  initial.stones.assign(static_cast<std::size_t>(board_->width()) * board_->height(), Stone::Empty);
  initial.hash = 0;
  initial.moveNumber = 0;
  initial.blackToPlay = true;
  nodes_.push_back(std::move(initial));
  head_ = 0;
}

void BoardHistory::replaceData(const BoardData& node) {
  nodes_.assign(1, node);
  head_ = 0;
}

void BoardHistory::push(const BoardData& node) {
  if (head_ + 1 < static_cast<int>(nodes_.size())) nodes_.erase(nodes_.begin() + head_ + 1, nodes_.end());
  nodes_.push_back(node);
  head_ = static_cast<int>(nodes_.size()) - 1;
}

bool BoardHistory::undo() {
  if (head_ <= 0) return false;
  --head_;
  return true;
}

bool BoardHistory::redo() {
  if (head_ + 1 >= static_cast<int>(nodes_.size())) return false;
  ++head_;
  return true;
}

bool BoardHistory::violatesKo(const BoardData& next) const {
  if (head_ < 1) return false;
  return next.hash == nodes_[head_ - 1].hash;
}

// ------------------------------------------------------------------ board

Board::Board(int width, int height)
    : width_(width), height_(height), history_(this) {}

Stone Board::at(int x, int y) const {
  if (!isValid(x, y)) return Stone::Empty;
  return data().stones[static_cast<std::size_t>(index(x, y))];
}

bool Board::moveTo(int moveNumber) {
  if (moveNumber < 0 || moveNumber >= history_.size()) return false;
  while (history_.head() > moveNumber) {
    if (!history_.undo()) return false;
  }
  while (history_.head() < moveNumber) {
    if (!history_.redo()) return false;
  }
  return true;
}

void Board::resetSize(int width, int height) {
  width_ = std::max(2, width);
  height_ = std::max(2, height);
  history_ = BoardHistory(this);
}

void Board::setStone(int x, int y, Stone color) {
  if (!isValid(x, y)) return;
  BoardData& data = const_cast<BoardData&>(history_.data());
  data.stones[static_cast<std::size_t>(index(x, y))] = color;
  std::uint64_t hash = 0;
  for (int yy = 0; yy < height_; ++yy) {
    for (int xx = 0; xx < width_; ++xx) {
      const Stone stone = data.stones[static_cast<std::size_t>(index(xx, yy))];
      if (stone == Stone::Empty) continue;
      hash ^= Zobrist::instance().stone(xx, yy, stone == Stone::Black ? 0 : 1);
    }
  }
  data.hash = hash;
}
void Board::clear() { history_.reset(); }

std::vector<int> Board::collectChain(int x, int y, const std::vector<Stone>& stones) const {
  std::vector<int> chain;
  const Stone color = stones[static_cast<std::size_t>(index(x, y))];
  if (color == Stone::Empty) return chain;

  std::vector<char> seen(stones.size(), 0);
  std::vector<int> stack{index(x, y)};
  seen[static_cast<std::size_t>(index(x, y))] = 1;
  while (!stack.empty()) {
    const int idx = stack.back();
    stack.pop_back();
    chain.push_back(idx);
    const int cx = idx % width_;
    const int cy = idx / width_;
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    for (int d = 0; d < 4; ++d) {
      const int nx = cx + dx[d];
      const int ny = cy + dy[d];
      if (!isValid(nx, ny)) continue;
      const int nidx = index(nx, ny);
      if (seen[static_cast<std::size_t>(nidx)]) continue;
      if (stones[static_cast<std::size_t>(nidx)] != color) continue;
      seen[static_cast<std::size_t>(nidx)] = 1;
      stack.push_back(nidx);
    }
  }
  return chain;
}

int Board::countLiberties(int x, int y, const std::vector<Stone>& stones) const {
  const auto chain = collectChain(x, y, stones);
  std::vector<char> counted(stones.size(), 0);
  int liberties = 0;
  for (int idx : chain) {
    const int cx = idx % width_;
    const int cy = idx / width_;
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    for (int d = 0; d < 4; ++d) {
      const int nx = cx + dx[d];
      const int ny = cy + dy[d];
      if (!isValid(nx, ny)) continue;
      const int nidx = index(nx, ny);
      if (stones[static_cast<std::size_t>(nidx)] == Stone::Empty &&
          !counted[static_cast<std::size_t>(nidx)]) {
        counted[static_cast<std::size_t>(nidx)] = 1;
        ++liberties;
      }
    }
  }
  return liberties;
}

int Board::removeDeadChain(int x, int y, Stone color, std::vector<Stone>& stones,
                           std::uint64_t& hash) const {
  if (!isValid(x, y) || stones[static_cast<std::size_t>(index(x, y))] != color) return 0;
  if (countLiberties(x, y, stones) > 0) return 0;
  const auto chain = collectChain(x, y, stones);
  for (int idx : chain) {
    stones[static_cast<std::size_t>(idx)] = Stone::Empty;
    hash ^= Zobrist::instance().stone(idx % width_, idx / width_,
                                      static_cast<int>(color));
  }
  return static_cast<int>(chain.size());
}

void Board::replaceData(const BoardData& data) { history_.replaceData(data); }

bool Board::place(int x, int y, Stone color) { return placeInternal(x, y, color, false); }

bool Board::placeInternal(int x, int y, Stone color, bool dummy) {
  if (!isValid(x, y) || color == Stone::Empty) return false;
  if (at(x, y) != Stone::Empty) return false;

  BoardData next = data();
  auto& stones = next.stones;
  std::uint64_t hash = next.hash;

  stones[static_cast<std::size_t>(index(x, y))] = color;
  hash ^= Zobrist::instance().stone(x, y, static_cast<int>(color));

  const int dx[4] = {1, -1, 0, 0};
  const int dy[4] = {0, 0, 1, -1};
  int captured = 0;
  for (int d = 0; d < 4 && !noCapture_; ++d) {
    const int nx = x + dx[d];
    const int ny = y + dy[d];
    if (!isValid(nx, ny)) continue;
    captured += removeDeadChain(nx, ny, opposite(color), stones, hash);
  }

  // Suicide: own chain must still have a liberty after the captures.
  if (!noCapture_ && countLiberties(x, y, stones) == 0) return false;

  if (color == Stone::Black) next.blackCaptures += captured;
  else next.whiteCaptures += captured;

  next.hash = hash;
  next.moveNumber = data().moveNumber + 1;
  next.lastX = x;
  next.lastY = y;
  next.lastColor = color;
  next.blackToPlay = (color == Stone::White);
  next.dummy = dummy;

  if (history_.violatesKo(next)) return false;

  history_.push(next);
  return true;
}

bool Board::pass(Stone color) {
  if (color == Stone::Empty) return false;
  BoardData next = data();
  next.moveNumber = data().moveNumber + 1;
  next.lastX = -1;
  next.lastY = -1;
  next.lastColor = color;
  next.blackToPlay = (color == Stone::White);
  next.dummy = true;
  history_.push(next);
  return true;
}

std::string Board::toAscii() const {
  std::ostringstream os;
  for (int y = 0; y < height_; ++y) {
    for (int x = 0; x < width_; ++x) {
      const Stone s = at(x, y);
      os << (s == Stone::Black ? 'X' : (s == Stone::White ? 'O' : '.'));
    }
    os << '\n';
  }
  return os.str();
}

}  // namespace lizzie
