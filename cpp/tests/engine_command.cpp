#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>

#include <cstdio>

#include "engine/gtp_engine.h"

namespace {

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
  if (argc < 3) {
    std::fprintf(stderr, "usage: engine_command \"<engine cmd>\" \"<gtp command>\" [timeoutMs]\n");
    return 2;
  }

  lizzie::GtpEngine engine;
  if (!engine.start(QString::fromLocal8Bit(argv[1]))) {
    std::fprintf(stderr, "engine failed to start\n");
    return 3;
  }
  const int timeout = argc > 3 ? std::atoi(argv[3]) : 60000;
  const QString reply = waitReply(engine, QString::fromLocal8Bit(argv[2]), timeout);
  std::printf("%s\n", qPrintable(reply));
  engine.stop();
  return reply.startsWith(QLatin1Char('=')) ? 0 : 4;
}
