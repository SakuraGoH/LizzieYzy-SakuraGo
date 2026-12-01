#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QThread>

#include <cstdio>

#include "core/board.h"
#include "core/feidao_mode.h"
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
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  QApplication app(argc, argv);
  if (argc < 2) {
    std::fprintf(stderr, "usage: feidao_engine_demo \"<engine command line>\"\n");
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

  window.startFeidaoForTest(0);
  std::printf("board=%dx%d feidao running=%d\n", window.board()->width(),
              window.board()->height(), lizzie::FeidaoMode::isRunning() ? 1 : 0);

  lizzie::Stone color = lizzie::Stone::Black;
  int played = 0;
  for (int i = 0; i < 18; ++i) {
    if (lizzie::FeidaoMode::hasForcedColor()) color = lizzie::FeidaoMode::forcedColor();
    bool placed = false;
    for (int y = 0; y < window.board()->height() && !placed; ++y) {
      for (int x = 0; x < window.board()->width() && !placed; ++x) {
        if (window.board()->at(x, y) != lizzie::Stone::Empty) continue;
        window.playForTest(x, y, color);
        placed = true;
      }
    }
    if (!placed) break;
    ++played;
    const lizzie::Stone pending = lizzie::FeidaoMode::takePendingChain();
    color = pending != lizzie::Stone::Empty
                ? pending
                : (color == lizzie::Stone::Black ? lizzie::Stone::White
                                                 : lizzie::Stone::Black);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(15);
  }
  std::printf("feidao moves played: %d, items left B %d / W %d\n", played,
              lizzie::FeidaoMode::remaining(lizzie::Stone::Black),
              lizzie::FeidaoMode::remaining(lizzie::Stone::White));

  const int before = window.board()->moveNumber();
  window.engineMoveForTest();
  const bool replied = waitFor([&]() { return window.board()->moveNumber() > before; }, 30000);
  std::printf("engine genmove after feidao sync: %s\n", replied ? "yes" : "no");
  std::printf(replied ? "FEIDAO ENGINE DEMO PASSED\n" : "FEIDAO ENGINE DEMO FAILED\n");
  return replied ? 0 : 5;
}
