#pragma once

#include <map>
#include <utility>

namespace lizzie {

/** Board markup shapes (SGF TR / SQ / MA / CR). */
enum class Markup { None, Triangle, Square, Cross, Circle };

using MarkupMap = std::map<std::pair<int, int>, Markup>;

}  // namespace lizzie
