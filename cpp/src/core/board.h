// Board rules engine.
//
// `BoardData` is an immutable snapshot of a position (stones, hash, move
// number, captures, last move); `BoardHistory` keeps the linear list of
// snapshots; `Board` applies moves on top of the current snapshot (capture,
// suicide rejection, simple ko, pass) and exposes navigation helpers.
//
// Port of the Java `Board`/`BoardData`/`BoardHistoryList` classes. The game
// tree in game_tree.h stores the same snapshots and is the authoritative model
// used by the UI; `Board` is used for rendering and for the position editors.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/stone.h"

namespace lizzie {

class Board;

/** One position in the game tree: everything needed to render / undo a move. */
struct BoardData {
  std::vector<Stone> stones;
  std::uint64_t hash = 0;
  int moveNumber = 0;
  int blackCaptures = 0;
  int whiteCaptures = 0;
  int lastX = -1;
  int lastY = -1;
  Stone lastColor = Stone::Empty;
  bool blackToPlay = true;
  bool dummy = false;

  bool hasLastMove() const { return lastX >= 0 && lastY >= 0; }
};

/** A single row of the game history (the C++ counterpart of BoardHistoryList). */
class BoardHistory {
 public:
  explicit BoardHistory(Board* board) : board_(board) { reset(); }

  void reset();
  const BoardData& data() const { return nodes_[head_]; }
  const BoardData& nodeAt(int i) const { return nodes_[i]; }
  int size() const { return static_cast<int>(nodes_.size()); }
  int head() const { return head_; }
  bool canUndo() const { return head_ > 0; }
  bool canRedo() const { return head_ + 1 < static_cast<int>(nodes_.size()); }

  void push(const BoardData& node);  // truncates redo nodes
  void replaceData(const BoardData& node);
  bool undo();
  bool redo();

  int moveNumber() const { return data().moveNumber; }
  bool blacksTurn() const { return data().blackToPlay; }
  bool violatesKo(const BoardData& next) const;

 private:
  Board* board_;
  std::vector<BoardData> nodes_;
  int head_ = 0;
};

/** Board rule engine: placement, captures, suicide, simple ko, pass. */
class Board {
 public:
  explicit Board(int width = 19, int height = 19);

  int width() const { return width_; }
  int height() const { return height_; }
  int index(int x, int y) const { return y * width_ + x; }
  bool isValid(int x, int y) const { return x >= 0 && y >= 0 && x < width_ && y < height_; }

  BoardHistory& history() { return history_; }
  const BoardHistory& history() const { return history_; }
  const BoardData& data() const { return history_.data(); }
  Stone at(int x, int y) const;
  int moveNumber() const { return data().moveNumber; }
  bool blacksTurn() const { return data().blackToPlay; }
  std::uint64_t hash() const { return data().hash; }

  bool place(int x, int y, Stone color);
  /** Gomoku mode: placing never captures. */
  void setNoCapture(bool noCapture) { noCapture_ = noCapture; }
  bool noCapture() const { return noCapture_; }
  bool pass(Stone color);
  bool undo() { return history_.undo(); }
  bool redo() { return history_.redo(); }
  /** Jump to the position after `moveNumber` moves (0 = empty board). */
  bool moveTo(int moveNumber);
  /** Re-create the board in place with a new size (keeps the object address). */
  void resetSize(int width, int height);
  void clear();
  /** Replace the whole history with a single position (setup/handicap roots). */
  void replaceData(const BoardData& data);
  /** Editor helper: write a stone directly (no captures, no history push). */
  void setStone(int x, int y, Stone color);

  std::string toAscii() const;  // debugging aid

 private:
  bool placeInternal(int x, int y, Stone color, bool dummy);
  int removeDeadChain(int x, int y, Stone color, std::vector<Stone>& stones,
                      std::uint64_t& hash) const;
  int countLiberties(int x, int y, const std::vector<Stone>& stones) const;
  std::vector<int> collectChain(int x, int y, const std::vector<Stone>& stones) const;

  int width_;
  int height_;
  BoardHistory history_;
  bool noCapture_ = false;
};

}  // namespace lizzie