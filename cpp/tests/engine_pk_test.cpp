#include <QCoreApplication>
#include <QTimer>

#include <cstdio>

#include "engine/engine_pk.h"

using namespace lizzie;

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  if (argc < 3) {
    std::fprintf(stderr, "usage: engine_pk_test \"<engine A>\" \"<engine B>\" [games] [maxMoves]\n");
    return 2;
  }
  const int games = argc > 3 ? std::atoi(argv[3]) : 2;
  const int maxMoves = argc > 4 ? std::atoi(argv[4]) : 12;

  EnginePk pk;
  QObject::connect(&pk, &EnginePk::gameStarted, [](int index, bool firstIsBlack) {
    std::printf("game %d: %s plays black\n", index + 1,
                firstIsBlack ? "engine A" : "engine B");
    std::fflush(stdout);
  });
  QObject::connect(&pk, &EnginePk::gameFinished,
                   [](int index, const QString& result, bool firstWon) {
                     std::printf("game %d finished: %s (%s wins)\n", index + 1,
                                 qPrintable(result), firstWon ? "engine A" : "engine B");
                     std::fflush(stdout);
                   });
  QObject::connect(&pk, &EnginePk::finished,
                   [&](int firstWins, int secondWins, int draws) {
                     std::printf("PK result: A %d - %d B (%d draws)\n", firstWins, secondWins,
                                 draws);
                     QCoreApplication::quit();
                   });

  EnginePk::Options options;
  options.firstCommand = QString::fromLocal8Bit(argv[1]);
  options.secondCommand = QString::fromLocal8Bit(argv[2]);
  options.width = 9;
  options.height = 9;
  options.komi = 6.5;
  options.games = games;
  options.maxMoves = maxMoves;
  pk.start(options);

  QTimer guard;
  guard.setSingleShot(true);
  QObject::connect(&guard, &QTimer::timeout, []() {
    std::fprintf(stderr, "pk timed out\n");
    QCoreApplication::quit();
  });
  guard.start(600000);

  const int rc = app.exec();
  pk.stop();
  return rc;
}
