#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QThread>

#include <cmath>
#include <cstdio>
#include <string>

#include "engine/leelaz.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}

template <typename Predicate>
bool waitFor(Predicate predicate, int timeoutMs = 5000) {
  QElapsedTimer timer;
  timer.start();
  while (!predicate()) {
    if (timer.elapsed() > timeoutMs) return false;
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(5);
  }
  return true;
}
}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  const QString fake =
      QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("fake_gtp_engine.exe"));
  if (!QFileInfo::exists(fake)) {
    std::fprintf(stderr, "fake engine not found: %s\n", qPrintable(fake));
    return 2;
  }

  lizzie::Leelaz engine;
  QString genmove;
  lizzie::AnalysisInfo analysis;
  bool hasAnalysis = false;
  QObject::connect(&engine, &lizzie::Leelaz::genmoveReady,
                   [&](const QString& move) { genmove = move; });
  QObject::connect(&engine, &lizzie::Leelaz::analysis, [&](const lizzie::AnalysisInfo& info) {
    analysis = info;
    hasAnalysis = true;
  });

  check(engine.start(fake), "engine started");
  check(waitFor([&]() { return engine.isLoaded(); }), "engine loaded");
  check(engine.engineName().contains(QStringLiteral("FakeEngine")), "engine name");

  engine.genmove(lizzie::Stone::Black);
  check(waitFor([&]() { return !genmove.isEmpty(); }), "genmove replied");
  check(genmove == QStringLiteral("D4"), "genmove move parsed");

  genmove.clear();
  engine.genmove(lizzie::Stone::White);
  check(waitFor([&]() { return !genmove.isEmpty(); }), "second genmove replied");
  check(genmove == QStringLiteral("pass"), "pass parsed");

  engine.beginAnalyze(lizzie::Stone::Black, 100);
  check(waitFor([&]() { return hasAnalysis; }), "analysis received");
  if (hasAnalysis) {
    check(!analysis.moves.empty(), "analysis has candidates");
    if (!analysis.moves.empty()) {
      check(analysis.moves.front().move == QStringLiteral("D4"), "analysis move parsed");
      check(std::abs(analysis.moves.front().winrate - 0.55) < 0.001, "analysis winrate");
    }
  }

  engine.stop();
  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
