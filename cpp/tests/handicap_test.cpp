#include <cstdio>
#include <string>

#include "core/handicap.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}
}  // namespace

int main() {
  check(lizzie::handicapPoints(0, 19, 19).empty(), "no handicap points for zero");

  const auto two = lizzie::handicapPoints(2, 19, 19);
  check(two.size() == 2, "two stones");
  check(two[0] == std::make_pair(3, 15), "first stone lower-left star");
  check(two[1] == std::make_pair(15, 3), "second stone upper-right star");

  const auto five = lizzie::handicapPoints(5, 19, 19);
  check(five.size() == 5, "five stones");
  check(five[4] == std::make_pair(9, 9), "five stones include tengen");

  const auto seven = lizzie::handicapPoints(7, 19, 19);
  check(seven.size() == 7, "seven stones");
  check(seven[6] == std::make_pair(9, 9), "seven stones include tengen");

  const auto nine = lizzie::handicapPoints(9, 19, 19);
  check(nine.size() == 9, "nine stones");

  const auto small = lizzie::handicapPoints(2, 9, 9);
  check(small[0] == std::make_pair(2, 6) && small[1] == std::make_pair(6, 2),
        "9x9 star points");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
