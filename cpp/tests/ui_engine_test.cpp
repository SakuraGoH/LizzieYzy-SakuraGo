#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QTableWidget>
#include <QThread>

#include <cstdio>
#include <string>

#include "core/board.h"
#include "ui/main_window.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}

template <typename Predicate>
bool waitFor(Predicate predicate, int timeoutMs = 8000) {
  QElapsedTimer timer;
  timer.start();
  while (!predicate()) {
    if (timer.elapsed() > timeoutMs) return false;
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(10);
  }
  return true;
}
}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);

  const QString fake =
      QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("fake_gtp_engine.exe"));
  if (!QFileInfo::exists(fake)) {
    std::fprintf(stderr, "fake engine not found: %s\n", qPrintable(fake));
    return 2;
  }

  lizzie::ui::MainWindow window;
  check(window.startEngineForTest(fake), "engine start requested");
  check(waitFor([&]() { return window.engineLoadedForTest(); }), "engine loaded in the UI");

  window.engineMoveForTest();
  check(waitFor([&]() { return window.board()->moveNumber() == 1; }), "engine move applied");
  check(window.board()->at(3, 15) == lizzie::Stone::Black, "D4 stone on the board");
  check(window.board()->blacksTurn() == false, "white to play after the engine move");

  window.setAutoPlayForTest(true);
  check(waitFor([&]() { return window.board()->moveNumber() >= 2; }, 8000),
        "auto play advances the game");
  window.setAutoPlayForTest(false);

  window.setPlayAgainstEngineForTest(true);
  window.playForTest(9, 9, lizzie::Stone::Black);
  check(waitFor([&]() { return window.board()->moveNumber() >= 2; }, 8000),
        "engine auto-replies when playing against it");
  window.setPlayAgainstEngineForTest(false);

  window.beginAnalysisForTest();
  check(waitFor([&]() { return window.candidateRowCountForTest() > 0; }),
        "analysis fills the candidate list");
  check(window.candidateRowCountForTest() >= 1, "candidate rows present");

  const int beforeUndo = window.board()->moveNumber();
  window.undoForTest();
  check(window.board()->moveNumber() == beforeUndo - 1, "undo removes the last move");

  window.sendEngineRawForTest(QStringLiteral("crash"));
  check(waitFor([&]() { return !window.engineLoadedForTest(); }, 5000),
        "engine crash detected by the UI");
  check(window.engineStatusForTest().contains(QStringLiteral("engine exited")),
        "status reports the engine exit");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
