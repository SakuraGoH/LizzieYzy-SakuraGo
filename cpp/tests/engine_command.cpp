#include <QCoreApplication>
#include <QElapsedTimer>
#include <QThread>

#include <cstdio>

#include "engine/gtp_engine.h"

// Sends one GTP command and prints every output line for the given duration.
// Useful for analysis commands whose replies stream over time.
int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  if (argc < 3) {
    std::fprintf(stderr, "usage: engine_command \"<engine cmd>\" \"<gtp command>\" [listenMs]\n");
    return 2;
  }

  lizzie::GtpEngine engine;
  QObject::connect(&engine, &lizzie::GtpEngine::output,
                   [](const QString& line) { std::printf("%s\n", qPrintable(line)); });
  QObject::connect(&engine, &lizzie::GtpEngine::errorOutput,
                   [](const QString& line) { std::fprintf(stderr, "%s\n", qPrintable(line)); });
  if (!engine.start(QString::fromLocal8Bit(argv[1]))) {
    std::fprintf(stderr, "engine failed to start\n");
    return 3;
  }
  const int listenMs = argc > 3 ? std::atoi(argv[3]) : 3000;
  engine.send(QString::fromLocal8Bit(argv[2]));
  QElapsedTimer timer;
  timer.start();
  while (timer.elapsed() < listenMs) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    QThread::msleep(10);
  }
  engine.send(QStringLiteral("stop"));
  QCoreApplication::processEvents(QEventLoop::AllEvents, 200);
  engine.stop();
  return 0;
}
