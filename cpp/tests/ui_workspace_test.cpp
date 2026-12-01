#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QThread>

#include <cstdio>
#include <string>

#include "app/app_config.h"
#include "ui/board_workspace_dialog.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}

void spin(int ms) {
  QElapsedTimer timer;
  timer.start();
  while (timer.elapsed() < ms) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(10);
  }
}
}  // namespace

int main(int argc, char** argv) {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  QApplication app(argc, argv);

  const QString fake =
      QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("fake_gtp_engine.exe"));
  check(QFileInfo::exists(fake), "fake engine available");

  lizzie::EngineEntry entry;
  entry.name = QStringLiteral("fake");
  entry.command = fake;
  QVector<lizzie::EngineEntry> engines;
  engines.append(entry);

  {
    lizzie::ui::BoardWorkspaceDialog dialog(engines);
    check(dialog.boardCount() == 1, "workspace starts with one board");
    auto* second = dialog.addBoardForTest(0);
    check(second != nullptr, "second board added");
    check(dialog.boardCount() == 2, "workspace has two boards");
    spin(1200);
  }
  check(true, "workspace destroyed with running engines");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
