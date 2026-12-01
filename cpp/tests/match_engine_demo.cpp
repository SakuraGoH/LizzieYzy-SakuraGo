#include <QCoreApplication>
#include <QTimer>

#include <cstdio>

#include "engine/engine_match.h"

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  if (argc < 2) {
    std::fprintf(stderr, "usage: match_engine_demo \"<engine command line>\"\n");
    return 2;
  }
  const QString command = QString::fromLocal8Bit(argv[1]);

  lizzie::EngineMatch match;
  int moves = 0;
  QString result;
  QObject::connect(&match, &lizzie::EngineMatch::moveMade,
                   [&](int number, lizzie::Stone color, const QString& move) {
                     ++moves;
                     std::printf("move %d %s %s\n", number,
                                 color == lizzie::Stone::Black ? "B" : "W",
                                 qPrintable(move));
                     std::fflush(stdout);
                   });
  QObject::connect(&match, &lizzie::EngineMatch::finished, [&](const QString& value) {
    result = value;
    QCoreApplication::quit();
  });

  QTimer guard;
  guard.setSingleShot(true);
  QObject::connect(&guard, &QTimer::timeout, []() { QCoreApplication::quit(); });
  guard.start(300000);

  if (!match.start(command, command, 9, 9, 6.5, 4)) {
    std::fprintf(stderr, "match failed to start\n");
    return 3;
  }
  app.exec();
  match.stop();

  std::printf("moves=%d result=%s\n", moves, qPrintable(result));
  const bool ok = moves >= 3 && !result.isEmpty();
  std::printf(ok ? "MATCH ENGINE DEMO PASSED\n" : "MATCH ENGINE DEMO FAILED\n");
  return ok ? 0 : 4;
}
