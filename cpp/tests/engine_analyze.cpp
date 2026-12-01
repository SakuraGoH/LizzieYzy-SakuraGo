#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QTimer>

#include <cstdio>
#include <vector>

#include "engine/leelaz.h"

using namespace lizzie;

namespace {

QString genmoveBlocking(Leelaz& engine, Stone color, int timeoutMs, bool& ok) {
  QEventLoop loop;
  QTimer timer;
  timer.setSingleShot(true);
  QString move;
  ok = false;
  auto connection = QObject::connect(&engine, &Leelaz::genmoveReady, &loop,
                                     [&](const QString& m) {
                                       move = m;
                                       ok = true;
                                       loop.quit();
                                     });
  timer.start(timeoutMs);
  engine.genmove(color);
  loop.exec();
  QObject::disconnect(connection);
  return move;
}

}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  if (argc < 2) {
    std::fprintf(stderr, "usage: engine_analyze \"<engine command line>\"\n");
    return 2;
  }

  Leelaz engine;
  if (!engine.start(QString::fromLocal8Bit(argv[1]))) {
    std::fprintf(stderr, "failed to start engine\n");
    return 3;
  }

  {
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(&engine, &Leelaz::ready, &loop, [&]() { loop.quit(); });
    QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    timer.start(120000);
    loop.exec();
  }
  if (!engine.isLoaded()) {
    std::fprintf(stderr, "engine did not become ready\n");
    return 4;
  }
  std::printf("engine: %s %s\n", qPrintable(engine.engineName()), qPrintable(engine.engineVersion()));
  std::fflush(stdout);

  engine.setBoardSize(9, 9);
  engine.setKomi(6.5);
  engine.applyRules(RuleSet::chinese());
  engine.clearBoard();

  QElapsedTimer clock;
  clock.start();
  bool ok = false;
  const QString b1 = genmoveBlocking(engine, Stone::Black, 90000, ok);
  std::printf("black genmove: '%s' ok=%d elapsed=%lldms\n", qPrintable(b1), ok ? 1 : 0,
              static_cast<long long>(clock.elapsed()));
  std::fflush(stdout);
  if (!ok) return 6;
  engine.play(Stone::Black, b1);

  const QString w1 = genmoveBlocking(engine, Stone::White, 90000, ok);
  std::printf("white genmove: '%s' ok=%d\n", qPrintable(w1), ok ? 1 : 0);
  std::fflush(stdout);
  if (!ok) return 6;
  engine.play(Stone::White, w1);

  // Continuous analysis for ~3 seconds.
  std::vector<AnalysisInfo> samples;
  {
    QEventLoop loop;
    QTimer stop;
    stop.setSingleShot(true);
    auto connection = QObject::connect(&engine, &Leelaz::analysis, &loop,
                                       [&](const AnalysisInfo& info) {
                                         if (!info.moves.empty()) samples.push_back(info);
                                       });
    QObject::connect(&stop, &QTimer::timeout, &loop, &QEventLoop::quit);
    QElapsedTimer timer;
    timer.start();
    engine.beginAnalyze(Stone::Black, 100);
    stop.start(3000);
    loop.exec();
    QObject::disconnect(connection);
    std::printf("analysis window: %lldms, samples=%zu\n",
                static_cast<long long>(timer.elapsed()), samples.size());
    std::fflush(stdout);
  }
  engine.stopAnalyze();

  if (samples.empty()) {
    std::fprintf(stderr, "no analysis received\n");
    engine.stop();
    return 5;
  }

  const AnalysisInfo& best = samples.back();
  std::printf("candidates: %zu\n", best.moves.size());
  if (best.hasOwnership && !best.ownership.empty()) {
    std::printf("ownership: %zu values (first=%+.2f)\n", best.ownership.size(),
                best.ownership.front());
  } else {
    std::printf("ownership: none\n");
  }
  for (size_t i = 0; i < best.moves.size() && i < 3; ++i) {
    const MoveInfo& m = best.moves[i];
    std::printf("  #%zu %-4s visits=%-6d winrate=%.3f scoreMean=%+.2f pv=", i + 1,
                qPrintable(m.move), m.visits, m.winrate, m.scoreMean);
    for (size_t k = 0; k < m.pv.size() && k < 5; ++k) {
      std::printf("%s ", qPrintable(m.pv[k]));
    }
    std::printf("\n");
  }
  std::fflush(stdout);
  engine.stop();
  return 0;
}
