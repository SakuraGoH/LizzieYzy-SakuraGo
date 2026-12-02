#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QTimer>

#include <cstdio>

#include "engine/leelaz.h"

namespace {

QString genmoveBlocking(lizzie::Leelaz& engine, lizzie::Stone color, int timeoutMs, bool& ok) {
  QEventLoop loop;
  QTimer timer;
  timer.setSingleShot(true);
  QString move;
  ok = false;
  const auto connection = QObject::connect(&engine, &lizzie::Leelaz::genmoveReady, &loop,
                                           [&](const QString& text) {
                                             move = text;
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
    std::fprintf(stderr, "usage: engine_options \"<engine command line>\"\n");
    return 2;
  }

  lizzie::Leelaz engine;
  if (!engine.start(QString::fromLocal8Bit(argv[1]))) {
    std::fprintf(stderr, "failed to start engine\n");
    return 3;
  }
  {
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(&engine, &lizzie::Leelaz::ready, &loop, [&]() { loop.quit(); });
    QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    timer.start(120000);
    loop.exec();
  }
  if (!engine.isLoaded()) {
    std::fprintf(stderr, "engine did not become ready\n");
    return 4;
  }
  std::printf("engine: %s %s\n", qPrintable(engine.engineName()),
              qPrintable(engine.engineVersion()));

  engine.setBoardSize(19, 19);
  engine.setKomi(0.5);
  engine.clearBoard();
  engine.applyRules(lizzie::RuleSet::japanese());
  engine.setFreeHandicap({QStringLiteral("D4"), QStringLiteral("Q16")});
  lizzie::TimeControl optionsTime;
  optionsTime.system = lizzie::TimeControl::System::ByoYomi;
  optionsTime.mainTimeSec = 60;
  optionsTime.byoTimeSec = 10;
  optionsTime.byoCount = 3;
  engine.setTimeSettings(optionsTime);
  engine.setTimeLeft(lizzie::Stone::White, 60, 3);
  engine.sendRaw(QStringLiteral("kata-set-param maxVisits 200"));

  bool ok = false;
  QElapsedTimer clock;
  clock.start();
  const QString move = genmoveBlocking(engine, lizzie::Stone::White, 120000, ok);
  std::printf("handicap game white genmove: '%s' ok=%d elapsed=%lldms\n", qPrintable(move),
              ok ? 1 : 0, static_cast<long long>(clock.elapsed()));
  // Board-editor style setup: arbitrary stones replayed as ordinary plays.
  engine.clearBoard();
  engine.play(lizzie::Stone::Black, QStringLiteral("D4"));
  engine.play(lizzie::Stone::White, QStringLiteral("Q16"));
  const QString setupMove = genmoveBlocking(engine, lizzie::Stone::Black, 120000, ok);
  std::printf("setup position black genmove: '%s' ok=%d\n", qPrintable(setupMove), ok ? 1 : 0);

  engine.stop();
  return ok && !move.isEmpty() && !setupMove.isEmpty() ? 0 : 6;
}
