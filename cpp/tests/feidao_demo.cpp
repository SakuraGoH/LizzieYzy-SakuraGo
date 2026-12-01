#include <QApplication>
#include <QElapsedTimer>
#include <QThread>

#include <cstdio>

#include "core/board.h"
#include "core/feidao_mode.h"
#include "ui/main_window.h"

namespace {
void spin(int ms) {
  QElapsedTimer timer;
  timer.start();
  while (timer.elapsed() < ms) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    QThread::msleep(5);
  }
}
}  // namespace

int main(int argc, char** argv) {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  QApplication app(argc, argv);

  lizzie::ui::MainWindow window;
  window.startFeidaoForTest(0);  // dagger: chains of two
  std::printf("board=%dx%d running=%d\n", window.board()->width(), window.board()->height(),
              lizzie::FeidaoMode::isRunning() ? 1 : 0);

  int played = 0;
  int longestChain = 1;
  int chain = 1;
  lizzie::Stone previous = lizzie::Stone::Empty;
  lizzie::Stone color = lizzie::Stone::Black;
  for (int i = 0; i < 160; ++i) {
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
    chain = color == previous ? chain + 1 : 1;
    longestChain = std::max(longestChain, chain);
    previous = color;
    const lizzie::Stone pending = lizzie::FeidaoMode::takePendingChain();
    color = pending != lizzie::Stone::Empty
                ? pending
                : (color == lizzie::Stone::Black ? lizzie::Stone::White : lizzie::Stone::Black);
    spin(3);
    if (lizzie::FeidaoMode::remaining(lizzie::Stone::Black) == 0 &&
        lizzie::FeidaoMode::remaining(lizzie::Stone::White) == 0) {
      break;
    }
  }

  const int leftBlack = lizzie::FeidaoMode::remaining(lizzie::Stone::Black);
  const int leftWhite = lizzie::FeidaoMode::remaining(lizzie::Stone::White);
  std::printf("feidao demo: stones=%d longest chain=%d\n", played, longestChain);
  std::printf("items left: B %d W %d\n", leftBlack, leftWhite);
  const bool ok = played > 15 && longestChain >= 2 && (leftBlack < 3 || leftWhite < 3);
  std::printf(ok ? "FEIDAO DEMO PASSED\n" : "FEIDAO DEMO FAILED\n");
  return ok ? 0 : 1;
}
