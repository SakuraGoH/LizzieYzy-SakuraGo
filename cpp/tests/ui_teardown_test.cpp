#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QThread>

#include <cstdio>
#include <string>

#include "app/app_config.h"
#include "engine/leelaz.h"
#include "ui/analysis_batch_dialog.h"
#include "ui/independent_board_dialog.h"
#include "ui/main_window.h"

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

  // Main window with a running engine must shut down cleanly.
  {
    lizzie::ui::MainWindow window;
    window.show();
    check(window.startEngineForTest(fake), "main engine start");
    spin(1500);
    check(window.engineLoadedForTest(), "main engine loaded");
  }
  check(true, "main window destroyed with a running engine");

  // An independent board closed while its engine is starting must not crash.
  {
    lizzie::EngineEntry entry;
    entry.name = QStringLiteral("fake");
    entry.command = fake;
    auto* board = new lizzie::ui::IndependentBoardDialog(entry, nullptr);
    board->show();
    spin(800);
    board->close();
    delete board;
  }
  check(true, "independent board closed while starting");

  // Batch analysis dialog owns an engine wrapper; destroying it must stop cleanly.
  {
    lizzie::Leelaz engine;
    engine.start(fake);
    spin(1200);
    auto* batch = new lizzie::ui::AnalysisBatchDialog(&engine, nullptr);
    batch->show();
    spin(300);
    delete batch;
  }
  check(true, "batch analysis dialog destroyed");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
