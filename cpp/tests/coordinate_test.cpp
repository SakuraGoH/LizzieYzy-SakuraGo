#include <QString>

#include <cstdio>
#include <string>

#include "util/coordinate.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}
}  // namespace

int main() {
  using namespace lizzie;

  const auto q16 = gtpToPoint(QStringLiteral("Q16"), 19, 19);
  check(q16 && q16->x() == 15 && q16->y() == 3, "Q16 -> (15,3)");
  const auto d4 = gtpToPoint(QStringLiteral("D4"), 19, 19);
  check(d4 && d4->x() == 3 && d4->y() == 15, "D4 -> (3,15)");
  check(!gtpToPoint(QStringLiteral("pass"), 19, 19), "pass rejected");
  check(!gtpToPoint(QStringLiteral("T20"), 19, 19), "out of board rejected");
  check(pointToGtp(15, 3, 19) == QStringLiteral("Q16"), "point -> Q16");
  check(pointToGtp(8, 18, 19) == QStringLiteral("J1"), "point -> J1 (I skipped)");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
