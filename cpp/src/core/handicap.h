#pragma once

#include <utility>
#include <vector>

namespace lizzie {

/** Standard handicap points in the order used by the Java/GIB tables.
 *  Coordinates are (x, y) with y measured from the top edge. */
inline std::vector<std::pair<int, int>> handicapPoints(int count, int width, int height) {
  std::vector<std::pair<int, int>> points;
  if (count <= 0) return points;
  const int edge = (width >= 19) ? 3 : ((width >= 13) ? 3 : 2);
  const int low = edge;
  const int highX = width - 1 - edge;
  const int highY = height - 1 - edge;
  const int midX = width / 2;
  const int midY = height / 2;
  points = {
      {low, highY},   {highX, low},   {highX, highY}, {low, low},
      {low, midY},    {highX, midY},  {midX, low},    {midX, highY},
      {midX, midY},
  };
  if (count > static_cast<int>(points.size())) count = static_cast<int>(points.size());
  points.resize(static_cast<std::size_t>(count));
  // 5 and 7 stone handicaps always include the centre point.
  if (count == 5 || count == 7) {
    points[static_cast<std::size_t>(count - 1)] = {midX, midY};
  }
  return points;
}

}  // namespace lizzie
