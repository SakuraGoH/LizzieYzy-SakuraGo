#include "core/game_tree.h"

#include <algorithm>

#include "core/zobrist.h"

namespace lizzie {

namespace {

inline int idx(int x, int y, int w) { return y * w + x; }

std::vector<int> neighbours(int index, int w, int h) {
  std::vector<int> result;
  const int x = index % w;
  const int y = index / w;
  if (x > 0) result.push_back(index - 1);
  if (x + 1 < w) result.push_back(index + 1);
  if (y > 0) result.push_back(index - w);
  if (y + 1 < h) result.push_back(index + w);
  return result;
}

/** Collect the chain of `color` starting at `start` and count its liberties. */
std::vector<int> collectChain(const std::vector<Stone>& stones, int start, int w, int h,
                              int* liberties) {
  std::vector<int> chain;
  std::vector<char> seen(stones.size(), 0);
  std::vector<int> stack{start};
  seen[static_cast<std::size_t>(start)] = 1;
  const Stone color = stones[static_cast<std::size_t>(start)];
  int libs = 0;
  std::vector<char> libertySeen(stones.size(), 0);
  while (!stack.empty()) {
    const int index = stack.back();
    stack.pop_back();
    chain.push_back(index);
    for (const int n : neighbours(index, w, h)) {
      const Stone s = stones[static_cast<std::size_t>(n)];
      if (s == Stone::Empty) {
        if (!libertySeen[static_cast<std::size_t>(n)]) {
          libertySeen[static_cast<std::size_t>(n)] = 1;
          ++libs;
        }
      } else if (s == color && !seen[static_cast<std::size_t>(n)]) {
        seen[static_cast<std::size_t>(n)] = 1;
        stack.push_back(n);
      }
    }
  }
  if (liberties) *liberties = libs;
  return chain;
}

std::uint64_t computeHash(const std::vector<Stone>& stones, int w, int h) {
  std::uint64_t hash = 0;
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const Stone s = stones[static_cast<std::size_t>(idx(x, y, w))];
      if (s == Stone::Empty) continue;
      hash ^= Zobrist::instance().stone(x, y, s == Stone::Black ? 0 : 1);
    }
  }
  return hash;
}

}  // namespace

GameTree::GameTree(int width, int height) { setSize(width, height); }

void GameTree::setSize(int width, int height) {
  width_ = std::max(2, width);
  height_ = std::max(2, height);
  nodes_.clear();
  nodes_.reserve(512);
  Node root;
  root.data.stones.assign(static_cast<std::size_t>(width_ * height_), Stone::Empty);
  root.data.blackToPlay = true;
  root.data.hash = computeHash(root.data.stones, width_, height_);
  nodes_.push_back(std::move(root));
  current_ = 0;
}

void GameTree::setRootData(const BoardData& data) {
  Node root;
  root.data = data;
  nodes_.clear();
  nodes_.push_back(std::move(root));
  current_ = 0;
}
void GameTree::reset() { setSize(width_, height_); }

int GameTree::appendNode(const BoardData& data, int parent, int x, int y, Stone color, bool pass) {
  Node node;
  node.data = data;
  node.parent = parent;
  node.x = x;
  node.y = y;
  node.color = color;
  node.pass = pass;
  nodes_.push_back(std::move(node));
  const int id = static_cast<int>(nodes_.size()) - 1;
  nodes_[static_cast<std::size_t>(parent)].children.push_back(id);
  return id;
}

int GameTree::play(int x, int y, Stone color) {
  if (color == Stone::Empty) return -1;
  if (x < 0 || y < 0 || x >= width_ || y >= height_) return -1;

  Node& current = nodes_[static_cast<std::size_t>(current_)];
  for (const int child : current.children) {
    const Node& existing = nodes_[static_cast<std::size_t>(child)];
    if (!existing.pass && existing.x == x && existing.y == y && existing.color == color) {
      current_ = child;
      return child;
    }
  }

  const BoardData base = current.data;
  const int point = idx(x, y, width_);
  if (base.stones[static_cast<std::size_t>(point)] != Stone::Empty) return -1;

  BoardData next = base;
  next.stones[static_cast<std::size_t>(point)] = color;

  const Stone opponent = opposite(color);
  int captured = 0;
  for (const int n : neighbours(point, width_, height_)) {
    if (next.stones[static_cast<std::size_t>(n)] != opponent) continue;
    int liberties = 0;
    const std::vector<int> chain = collectChain(next.stones, n, width_, height_, &liberties);
    if (liberties > 0) continue;
    for (const int stone : chain) {
      next.stones[static_cast<std::size_t>(stone)] = Stone::Empty;
      ++captured;
    }
  }

  int ownLiberties = 0;
  collectChain(next.stones, point, width_, height_, &ownLiberties);
  if (ownLiberties == 0) return -1;  // suicide

  next.moveNumber = base.moveNumber + 1;
  next.lastX = x;
  next.lastY = y;
  next.lastColor = color;
  next.blackToPlay = (color == Stone::White);
  next.dummy = false;
  if (color == Stone::Black) {
    next.blackCaptures = base.blackCaptures + captured;
  } else {
    next.whiteCaptures = base.whiteCaptures + captured;
  }
  next.hash = computeHash(next.stones, width_, height_);

  // Simple ko: the new position must not repeat the position before the last move.
  const int parent = current.parent;
  if (parent >= 0) {
    const int grandParent = nodes_[static_cast<std::size_t>(parent)].parent;
    if (grandParent >= 0 &&
        nodes_[static_cast<std::size_t>(grandParent)].data.hash == next.hash) {
      return -1;
    }
  }

  const int id = appendNode(next, current_, x, y, color, false);
  current_ = id;
  return id;
}

int GameTree::pass(Stone color) {
  if (color == Stone::Empty) return -1;
  Node& current = nodes_[static_cast<std::size_t>(current_)];
  for (const int child : current.children) {
    const Node& existing = nodes_[static_cast<std::size_t>(child)];
    if (existing.pass && existing.color == color) {
      current_ = child;
      return child;
    }
  }

  BoardData next = current.data;
  next.moveNumber = current.data.moveNumber + 1;
  next.lastX = -1;
  next.lastY = -1;
  next.lastColor = color;
  next.blackToPlay = (color == Stone::White);
  next.dummy = true;
  const int id = appendNode(next, current_, -1, -1, color, true);
  current_ = id;
  return id;
}

bool GameTree::goTo(int id) {
  if (id < 0 || id >= static_cast<int>(nodes_.size())) return false;
  current_ = id;
  return true;
}

bool GameTree::back() {
  const int parent = nodes_[static_cast<std::size_t>(current_)].parent;
  if (parent < 0) return false;
  current_ = parent;
  return true;
}

bool GameTree::forward(int childIndex) {
  const auto& children = nodes_[static_cast<std::size_t>(current_)].children;
  if (childIndex < 0 || childIndex >= static_cast<int>(children.size())) return false;
  current_ = children[static_cast<std::size_t>(childIndex)];
  return true;
}

bool GameTree::nextSibling() {
  const int parent = nodes_[static_cast<std::size_t>(current_)].parent;
  if (parent < 0) return false;
  const auto& siblings = nodes_[static_cast<std::size_t>(parent)].children;
  for (std::size_t i = 0; i < siblings.size(); ++i) {
    if (siblings[i] != current_) continue;
    if (i + 1 >= siblings.size()) return false;
    current_ = siblings[i + 1];
    return true;
  }
  return false;
}

bool GameTree::removeSubtree(int id) {
  if (id <= 0 || id >= static_cast<int>(nodes_.size())) return false;
  std::vector<char> removed(nodes_.size(), 0);
  std::vector<int> stack{id};
  while (!stack.empty()) {
    const int current = stack.back();
    stack.pop_back();
    if (removed[static_cast<std::size_t>(current)]) continue;
    removed[static_cast<std::size_t>(current)] = 1;
    for (const int child : nodes_[static_cast<std::size_t>(current)].children) {
      stack.push_back(child);
    }
  }

  const int parent = nodes_[static_cast<std::size_t>(id)].parent;
  if (parent >= 0) {
    auto& siblings = nodes_[static_cast<std::size_t>(parent)].children;
    siblings.erase(std::remove(siblings.begin(), siblings.end(), id), siblings.end());
  }

  std::vector<int> remap(nodes_.size(), -1);
  int next = 0;
  for (std::size_t i = 0; i < nodes_.size(); ++i) {
    if (!removed[i]) remap[i] = next++;
  }
  std::vector<Node> rebuilt;
  rebuilt.reserve(static_cast<std::size_t>(next));
  for (std::size_t i = 0; i < nodes_.size(); ++i) {
    if (removed[i]) continue;
    Node node = std::move(nodes_[i]);
    node.parent = (node.parent >= 0 && remap[static_cast<std::size_t>(node.parent)] >= 0)
                      ? remap[static_cast<std::size_t>(node.parent)]
                      : -1;
    std::vector<int> children;
    for (const int child : node.children) {
      if (remap[static_cast<std::size_t>(child)] >= 0) {
        children.push_back(remap[static_cast<std::size_t>(child)]);
      }
    }
    node.children = std::move(children);
    rebuilt.push_back(std::move(node));
  }
  const int oldCurrent = current_;
  const int newCurrent = remap[static_cast<std::size_t>(oldCurrent)];
  nodes_ = std::move(rebuilt);
  current_ = (newCurrent >= 0) ? newCurrent : (remap[static_cast<std::size_t>(parent)] >= 0
                                                   ? remap[static_cast<std::size_t>(parent)]
                                                   : 0);
  if (current_ < 0) current_ = 0;
  return true;
}

void GameTree::setScore(int id, double blackScoreLead) {
  if (id < 0 || id >= nodeCount()) return;
  nodes_[static_cast<std::size_t>(id)].score = blackScoreLead;
}

double GameTree::score(int id) const {
  if (id < 0 || id >= nodeCount()) return -1.0;
  return nodes_[static_cast<std::size_t>(id)].score;
}

void GameTree::setWinrate(int id, double blackWinratePercent) {
  if (id < 0 || id >= static_cast<int>(nodes_.size())) return;
  nodes_[static_cast<std::size_t>(id)].winrate = blackWinratePercent;
}

double GameTree::winrate(int id) const {
  if (id < 0 || id >= static_cast<int>(nodes_.size())) return -1.0;
  return nodes_[static_cast<std::size_t>(id)].winrate;
}
void GameTree::setMarkups(int id, const MarkupMap& markups) {
  if (id < 0 || id >= static_cast<int>(nodes_.size())) return;
  nodes_[static_cast<std::size_t>(id)].markups = markups;
}

const MarkupMap& GameTree::markups(int id) const {
  static const MarkupMap empty;
  if (id < 0 || id >= static_cast<int>(nodes_.size())) return empty;
  return nodes_[static_cast<std::size_t>(id)].markups;
}

void GameTree::setComment(int id, const std::string& comment) {
  if (id < 0 || id >= static_cast<int>(nodes_.size())) return;
  nodes_[static_cast<std::size_t>(id)].comment = comment;
}

const std::string& GameTree::comment(int id) const {
  static const std::string empty;
  if (id < 0 || id >= static_cast<int>(nodes_.size())) return empty;
  return nodes_[static_cast<std::size_t>(id)].comment;
}
bool GameTree::promote(int id) {
  if (id <= 0 || id >= static_cast<int>(nodes_.size())) return false;
  int child = id;
  int parent = nodes_[static_cast<std::size_t>(child)].parent;
  while (parent >= 0) {
    auto& siblings = nodes_[static_cast<std::size_t>(parent)].children;
    const auto it = std::find(siblings.begin(), siblings.end(), child);
    if (it == siblings.end()) return false;
    if (it != siblings.begin()) {
      std::rotate(siblings.begin(), it, it + 1);
    }
    child = parent;
    parent = nodes_[static_cast<std::size_t>(parent)].parent;
  }
  return true;
}

std::vector<int> GameTree::mainLine() const {
  std::vector<int> line;
  int id = 0;
  line.push_back(id);
  while (!nodes_[static_cast<std::size_t>(id)].children.empty()) {
    id = nodes_[static_cast<std::size_t>(id)].children.front();
    line.push_back(id);
  }
  return line;
}

std::vector<int> GameTree::pathTo(int id) const {
  std::vector<int> path;
  int cursor = id;
  while (cursor >= 0) {
    path.push_back(cursor);
    cursor = nodes_[static_cast<std::size_t>(cursor)].parent;
  }
  std::reverse(path.begin(), path.end());
  return path;
}

}  // namespace lizzie
