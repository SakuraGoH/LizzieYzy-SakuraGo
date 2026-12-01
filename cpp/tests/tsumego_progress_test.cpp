#include <QCoreApplication>
#include <QDir>
#include <QTemporaryDir>

#include <cstdio>
#include <string>

#include "app/tsumego_progress.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}
}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  QTemporaryDir dir;
  const QString path = QDir(dir.path()).filePath(QStringLiteral("progress.json"));

  lizzie::TsumegoProgress progress(path);
  check(!progress.isSolved(QStringLiteral("a.sgf")), "unknown problem is unsolved");
  progress.setSolved(QStringLiteral("a.sgf"), true);
  progress.setSolved(QStringLiteral("b.sgf"), false);
  check(progress.solvedCount() == 1, "solved count");
  check(progress.save(), "progress saved");

  lizzie::TsumegoProgress reloaded(path);
  check(reloaded.load(), "progress loaded");
  check(reloaded.isSolved(QStringLiteral("a.sgf")), "solved flag survives reload");
  check(!reloaded.isSolved(QStringLiteral("b.sgf")), "unsolved flag survives reload");
  check(reloaded.has(QStringLiteral("b.sgf")), "entry kept");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
