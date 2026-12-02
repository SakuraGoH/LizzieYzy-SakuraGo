// Game tree with variations (port of BoardHistoryNode/BoardHistoryList).
//
// Every node owns a `BoardData` snapshot plus move metadata, a parent id and a
// list of children. `play`/`pass` append (or reuse) children on the current
// node and apply the Go rules; `goTo`/`back`/`forward`/`nextSibling` navigate,
// `promote` switches the main line, `removeSubtree` deletes a branch and the
// comment/markup/winrate fields carry the annotation data used by the UI.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/board.h"
#include "core/markup.h"
#include "core/stone.h"

namespace lizzie {

/** Real game tree (counterpart of `BoardHistoryNode` + `BoardHistoryList`). */
class GameTree {
 public:
  struct Node {
    BoardData data;
    int parent = -1;
    std::vector<int> children;
    int x = -1;
    int y = -1;
    Stone color = Stone::Empty;
    bool pass = false;
    std::string comment;
    MarkupMap markups;
    double winrate = -1.0;  // black winrate percent, -1 when unknown
  double score = -1.0;    // black score lead, -1 when unknown
  };

  explicit GameTree(int width = 19, int height = 19);

  int width() const { return width_; }
  int height() const { return height_; }
  void setSize(int width, int height);

  int rootId() const { return 0; }
  int currentId() const { return current_; }
  int nodeCount() const { return static_cast<int>(nodes_.size()); }
  const Node& node(int id) const { return nodes_[static_cast<std::size_t>(id)]; }
  const BoardData& currentData() const { return nodes_[static_cast<std::size_t>(current_)].data; }
  const std::vector<int>& children(int id) const {
    return nodes_[static_cast<std::size_t>(id)].children;
  }
  int parentOf(int id) const { return nodes_[static_cast<std::size_t>(id)].parent; }
  int moveNumber() const { return currentData().moveNumber; }
  bool blacksTurn() const { return currentData().blackToPlay; }

  /** Play on the current node (re-uses an existing child with the same move). */
  int play(int x, int y, Stone color);
  int pass(Stone color);

  bool goTo(int id);
  bool back();
  bool forward(int childIndex = 0);
  bool nextSibling();
  /** Move id (and its ancestors) to the front of every sibling list. */
  bool promote(int id);
  /** Remove a branch (the node and all its descendants). */
  bool removeSubtree(int id);
  void setComment(int id, const std::string& comment);
  void setMarkups(int id, const MarkupMap& markups);
  void setWinrate(int id, double blackWinratePercent);
  void setScore(int id, double blackScoreLead);
  double score(int id) const;
  double winrate(int id) const;
  const MarkupMap& markups(int id) const;
  const std::string& comment(int id) const;

  /** Node ids from the root following first children. */
  std::vector<int> mainLine() const;
  /** Node ids from the root down to `id`. */
  std::vector<int> pathTo(int id) const;

  void reset();
  /** Replace the root position (setup mode) and discard the tree below it. */
  void setRootData(const BoardData& data);

 private:
  int appendNode(const BoardData& data, int parent, int x, int y, Stone color, bool pass);

  int width_;
  int height_;
  std::vector<Node> nodes_;
  int current_ = 0;
};

}  // namespace lizzie
