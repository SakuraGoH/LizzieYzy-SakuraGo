#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>

#include <cstdio>

#include "engine/gtp_engine.h"

namespace {

/** Blocking helper: send a GTP command and wait for its response. */
QString waitReply(lizzie::GtpEngine& engine, const QString& cmd, int timeoutMs) {
  QEventLoop loop;
  QString reply;
  QTimer timer;
  timer.setSingleShot(true);
  QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
  engine.command(cmd, [&](const QString& r) {
    reply = r;
    loop.quit();
  });
  timer.start(timeoutMs);
  loop.exec();
  return reply;
}

}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  if (argc < 2) {
    std::fprintf(stderr, "usage: engine_smoke \"<engine command line>\"\n");
    return 2;
  }

  lizzie::GtpEngine engine;
  QObject::connect(&engine, &lizzie::GtpEngine::errorOutput, [](const QString& line) {
    std::fprintf(stderr, "[engine] %s\n", qPrintable(line));
  });

  const QString commandLine = QString::fromLocal8Bit(argv[1]);
  std::printf("starting: %s\n", qPrintable(commandLine));
  if (!engine.start(commandLine) || !engine.isRunning()) {
    std::fprintf(stderr, "engine failed to start\n");
    return 3;
  }

  std::printf("name    -> %s\n", qPrintable(waitReply(engine, "name", 120000)));
  std::printf("version -> %s\n", qPrintable(waitReply(engine, "version", 120000)));
  waitReply(engine, "boardsize 19", 30000);
  waitReply(engine, "komi 7.5", 30000);
  waitReply(engine, "time_settings 0 5 1", 30000);
  waitReply(engine, "clear_board", 30000);

  const QString move = waitReply(engine, "genmove B", 300000);
  std::printf("genmove -> %s\n", qPrintable(move));

  const bool ok = move.startsWith(QLatin1Char('='));
  engine.stop();
  return ok ? 0 : 4;
}
