#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QThread>

#include <cstdio>
#include <string>

#include "engine/gtp_engine.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}

QString replyOf(lizzie::GtpEngine& engine, const QString& command, int timeoutMs = 4000) {
  QString reply;
  QElapsedTimer timer;
  timer.start();
  bool done = false;
  engine.command(command, [&](const QString& text) {
    reply = text;
    done = true;
  });
  while (!done && timer.elapsed() < timeoutMs) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(5);
  }
  return reply;
}
}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  const QString dir = QCoreApplication::applicationDirPath();
  const QString fake = QDir(dir).filePath(QStringLiteral("fake_gtp_engine.exe"));
  if (!QFileInfo::exists(fake)) {
    std::fprintf(stderr, "fake engine not found: %s\n", qPrintable(fake));
    return 2;
  }

  lizzie::GtpEngine engine;
  check(engine.start(fake), "fake engine started");
  check(replyOf(engine, QStringLiteral("protocol_version")).startsWith(QLatin1Char('=')),
        "protocol_version answered");
  check(replyOf(engine, QStringLiteral("name")).contains(QStringLiteral("FakeEngine")),
        "name answered");

  // Two commands queued back to back must be answered in FIFO order.
  QString first;
  QString second;
  engine.command(QStringLiteral("version"), [&](const QString& text) { first = text; });
  engine.command(QStringLiteral("genmove b"), [&](const QString& text) { second = text; });
  QElapsedTimer timer;
  timer.start();
  while ((first.isEmpty() || second.isEmpty()) && timer.elapsed() < 4000) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(5);
  }
  check(first.contains(QStringLiteral("1.0")), "first queued reply matched");
  check(second.contains(QStringLiteral("D4")), "second queued reply matched");
  check(engine.isRunning(), "engine still running");

  engine.stop();
  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
