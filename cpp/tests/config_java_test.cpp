#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>

#include <cstdio>
#include <string>

#include "app/app_config.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}
}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  // Prefer an explicit path, then the deployed Java installation if present.
  QStringList candidates;
  if (argc > 1) candidates << QString::fromLocal8Bit(argv[1]);
  candidates << QStringLiteral("C:/Users/10632/Desktop/LizzieYzy-FoxDist/config.txt");
  QString path;
  for (const QString& candidate : candidates) {
    if (QFileInfo::exists(candidate)) {
      path = candidate;
      break;
    }
  }
  if (path.isEmpty()) {
    std::printf("SKIPPED: no Java config.txt available\n");
    return 0;
  }

  bool ok = false;
  const lizzie::AppConfig config = lizzie::AppConfig::load(path, &ok);
  check(ok, "Java config.txt parsed");
  check(!config.engines.isEmpty(), "engines listed");
  bool namesOk = !config.engines.isEmpty();
  for (const lizzie::EngineEntry& engine : config.engines) {
    if (engine.command.trimmed().isEmpty()) namesOk = false;
  }
  check(namesOk, "every engine has a command");
  check(config.boardWidth >= 2 && config.boardHeight >= 2, "board size sane");
  check(QFileInfo(path).size() > 0, "config file not empty");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
