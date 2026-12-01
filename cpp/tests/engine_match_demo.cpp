#include <QCoreApplication>
#include <QTimer>

#include <cstdio>

#include "engine/engine_match.h"

using namespace lizzie;

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  if (argc < 3) {
    std::fprintf(stderr, "usage: engine_match_demo \"<black cmd>\" \"<white cmd>\" [maxMoves]\n");
    return 2;
  }
  const int maxMoves = argc > 3 ? std::atoi(argv[3]) : 20;

  EngineMatch match;
  QObject::connect(&match, &EngineMatch::moveMade,
                   [](int number, Stone color, const QString& move) {
                     std::printf("%3d %s %s\n", number, color == Stone::Black ? "B" : "W",
                                 qPrintable(move));
                     std::fflush(stdout);
                   });
  QObject::connect(&match, &EngineMatch::finished, [&](const QString& result) {
    std::printf("finished: %s\n", qPrintable(result));
    std::printf("%s", qPrintable(QString::fromStdString(match.board().toAscii())));
    QCoreApplication::quit();
  });

  match.start(QString::fromLocal8Bit(argv[1]), QString::fromLocal8Bit(argv[2]), 9, 9, 6.5,
              maxMoves);

  QTimer guard;
  guard.setSingleShot(true);
  QObject::connect(&guard, &QTimer::timeout, []() {
    std::fprintf(stderr, "match timed out\n");
    QCoreApplication::quit();
  });
  guard.start(600000);

  const int rc = app.exec();
  match.stop();
  return rc;
}
