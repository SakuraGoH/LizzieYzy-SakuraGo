#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>

#include <cstdio>

#include "core/game_tree.h"
#include "engine/batch_analysis.h"
#include "engine/leelaz.h"

namespace {

void waitForReady(lizzie::Leelaz& engine, int timeoutMs) {
  QEventLoop loop;
  QTimer timer;
  timer.setSingleShot(true);
  QObject::connect(&engine, &lizzie::Leelaz::ready, &loop, [&]() { loop.quit(); });
  QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
  timer.start(timeoutMs);
  loop.exec();
}

}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  if (argc < 2) {
    std::fprintf(stderr, "usage: batch_engine_demo \"<engine command line>\"\n");
    return 2;
  }

  lizzie::GameTree tree(9, 9);
  const std::pair<int, int> moves[] = {{2, 2}, {6, 6}, {6, 2}, {2, 6}, {4, 4}, {4, 2}};
  lizzie::Stone color = lizzie::Stone::Black;
  for (const auto& point : moves) {
    tree.play(point.first, point.second, color);
    color = color == lizzie::Stone::Black ? lizzie::Stone::White : lizzie::Stone::Black;
  }

  lizzie::Leelaz engine;
  if (!engine.start(QString::fromLocal8Bit(argv[1]))) {
    std::fprintf(stderr, "engine failed to start\n");
    return 3;
  }
  waitForReady(engine, 180000);
  if (!engine.isLoaded()) {
    std::fprintf(stderr, "engine did not become ready\n");
    return 4;
  }
  std::printf("engine ready: %s %s\n", qPrintable(engine.engineName()),
              qPrintable(engine.engineVersion()));
  engine.setBoardSize(9, 9);
  engine.setKomi(6.5);
  engine.applyRules(lizzie::RuleSet::chinese());
  engine.clearBoard();

  lizzie::BatchAnalysis batch(&engine, &tree);
  int analyzed = -1;
  QObject::connect(&batch, &lizzie::BatchAnalysis::progress,
                   [](int index, int total) {
                     std::printf("progress %d/%d\n", index, total);
                     std::fflush(stdout);
                   });
  QObject::connect(&batch, &lizzie::BatchAnalysis::finished, [&](int count) {
    analyzed = count;
    QCoreApplication::quit();
  });

  QTimer guard;
  guard.setSingleShot(true);
  QObject::connect(&guard, &QTimer::timeout, []() { QCoreApplication::quit(); });
  guard.start(300000);

  batch.start(1500, true);
  app.exec();
  batch.stop();

  int winrates = 0;
  for (const int id : tree.mainLine()) {
    if (tree.winrate(id) >= 0.0) ++winrates;
  }
  std::printf("analyzed=%d nodes-with-winrate=%d\n", analyzed, winrates);
  engine.stop();
  const bool ok = analyzed > 0 && winrates >= 3;
  std::printf(ok ? "BATCH ENGINE DEMO PASSED\n" : "BATCH ENGINE DEMO FAILED\n");
  return ok ? 0 : 5;
}
