#include "core/scoring.h"

#include <algorithm>
#include <cstdio>
#include <vector>

namespace lizzie {

namespace {

const int kDx[4] = {1, -1, 0, 0};
const int kDy[4] = {0, 0, 1, -1};

}  // namespace

double ScoreResult::blackScore() const {
  if (rule == ScoringRule::Area) return static_cast<double>(blackAlive + blackTerritory);
  return static_cast<double>(blackTerritory + blackCaptures);
}

double ScoreResult::whiteScore() const {
  if (rule == ScoringRule::Area) return static_cast<double>(whiteAlive + whiteTerritory) + komi;
  return static_cast<double>(whiteTerritory + whiteCaptures) + komi;
}

std::string ScoreResult::resultString() const {
  const double diff = blackScore() - whiteScore();
  if (diff == 0.0) return "Draw";
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%c+%.1f", diff > 0 ? 'B' : 'W', diff > 0 ? diff : -diff);
  return std::string(buffer);
}

ScoreResult scoreBoard(const Board& board, double komi, ScoringRule rule) {
  ScoreResult result;
  result.komi = komi;
  result.rule = rule;
  result.blackCaptures = board.data().blackCaptures;
  result.whiteCaptures = board.data().whiteCaptures;

  const int w = board.width();
  const int h = board.height();
  std::vector<char> visited(static_cast<std::size_t>(w) * h, 0);

  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const Stone s = board.at(x, y);
      if (s == Stone::Black) {
        ++result.blackAlive;
        continue;
      }
      if (s == Stone::White) {
        ++result.whiteAlive;
        continue;
      }
      const int start = board.index(x, y);
      if (visited[static_cast<std::size_t>(start)]) continue;

      // Flood fill this empty region and collect the colours around it.
      std::vector<int> region;
      std::vector<int> stack{start};
      visited[static_cast<std::size_t>(start)] = 1;
      bool touchesBlack = false;
      bool touchesWhite = false;
      while (!stack.empty()) {
        const int idx = stack.back();
        stack.pop_back();
        region.push_back(idx);
        const int cx = idx % w;
        const int cy = idx / w;
        for (int d = 0; d < 4; ++d) {
          const int nx = cx + kDx[d];
          const int ny = cy + kDy[d];
          if (!board.isValid(nx, ny)) continue;
          const int nidx = board.index(nx, ny);
          const Stone ns = board.at(nx, ny);
          if (ns == Stone::Black) {
            touchesBlack = true;
          } else if (ns == Stone::White) {
            touchesWhite = true;
          } else if (!visited[static_cast<std::size_t>(nidx)]) {
            visited[static_cast<std::size_t>(nidx)] = 1;
            stack.push_back(nidx);
          }
        }
      }

      if (touchesBlack && !touchesWhite) {
        result.blackTerritory += static_cast<int>(region.size());
      } else if (touchesWhite && !touchesBlack) {
        result.whiteTerritory += static_cast<int>(region.size());
      } else {
        result.neutralPoints += static_cast<int>(region.size());
      }
    }
  }
  return result;
}

std::vector<Stone> territoryMap(const Board& board) {
  const int w = board.width();
  const int h = board.height();
  std::vector<Stone> result(static_cast<std::size_t>(w * h), Stone::Empty);
  std::vector<char> visited(static_cast<std::size_t>(w * h), 0);

  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      if (board.at(x, y) != Stone::Empty) continue;
      const int start = board.index(x, y);
      if (visited[static_cast<std::size_t>(start)]) continue;

      std::vector<int> region;
      std::vector<int> stack{start};
      visited[static_cast<std::size_t>(start)] = 1;
      bool touchesBlack = false;
      bool touchesWhite = false;
      while (!stack.empty()) {
        const int idx = stack.back();
        stack.pop_back();
        region.push_back(idx);
        const int cx = idx % w;
        const int cy = idx / w;
        for (int d = 0; d < 4; ++d) {
          const int nx = cx + kDx[d];
          const int ny = cy + kDy[d];
          if (!board.isValid(nx, ny)) continue;
          const int nidx = board.index(nx, ny);
          const Stone ns = board.at(nx, ny);
          if (ns == Stone::Black) {
            touchesBlack = true;
          } else if (ns == Stone::White) {
            touchesWhite = true;
          } else if (!visited[static_cast<std::size_t>(nidx)]) {
            visited[static_cast<std::size_t>(nidx)] = 1;
            stack.push_back(nidx);
          }
        }
      }
      if (touchesBlack && !touchesWhite) {
        for (const int idx : region) result[static_cast<std::size_t>(idx)] = Stone::Black;
      } else if (touchesWhite && !touchesBlack) {
        for (const int idx : region) result[static_cast<std::size_t>(idx)] = Stone::White;
      }
    }
  }
  return result;
}
}  // namespace lizzie
