#include <QApplication>
#include <QElapsedTimer>
#include <QThread>

#include <cstdio>

#include "core/board.h"
#include "engine/leelaz.h"
#include "ui/main_window.h"

namespace {

template <typename Predicate>
bool waitFor(Predicate predicate, int timeoutMs) {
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
  if (argc < 2) {
    std::fprintf(stderr, "usage: ui_real_engine_demo \"<engine command line>\"\n");
    return 2;
  }

  lizzie::ui::MainWindow window;
  if (!window.startEngineForTest(QString::fromLocal8Bit(argv[1]))) {
    std::fprintf(stderr, "engine failed to start\n");
    return 3;
  }
  if (!waitFor([&]() { return window.engineLoadedForTest(); }, 180000)) {
    std::fprintf(stderr, "engine did not become ready\n");
    return 4;
  }
  std::printf("engine ready\n");
  std::fflush(stdout);

  window.beginAnalysisForTest();
  const bool analyzed = waitFor([&]() { return window.candidateRowCountForTest() > 0; }, 30000);
  std::printf("analysis candidates: %d\n", window.candidateRowCountForTest());
  std::fflush(stdout);
  if (!analyzed) return 5;

  window.stopAnalysisForTest();
  if (auto* leelaz = window.findChild<lizzie::Leelaz*>()) {
    QObject::connect(leelaz, &lizzie::Leelaz::logLine,
                     [](const QString& line) { std::printf("LOG %s\n", qPrintable(line)); });
    QObject::connect(leelaz, &lizzie::Leelaz::genmoveReady,
                     [](const QString& move) { std::printf("GENMOVE %s\n", qPrintable(move)); });
  }
  window.setPlayAgainstEngineForTest(true);
  window.playForTest(3, 3, lizzie::Stone::Black);
  const bool replied = waitFor([&]() { return window.board()->moveNumber() >= 2; }, 60000);
  std::printf("moves after engine reply: %d\n", window.board()->moveNumber());
  std::printf("engine reply: %s\n", replied ? "yes" : "no");
  std::fflush(stdout);
  return replied ? 0 : 6;
}
