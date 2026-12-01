#include <QApplication>
#include <QElapsedTimer>
#include <QTcpSocket>
#include <QThread>

#include <cstdio>
#include <string>

#include "core/board.h"
#include "engine/fox_protocol.h"
#include "ui/main_window.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}

template <typename Predicate>
bool waitFor(Predicate predicate, int timeoutMs = 4000) {
  QElapsedTimer timer;
  timer.start();
  while (!predicate()) {
    if (timer.elapsed() > timeoutMs) return false;
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(10);
  }
  return true;
}
}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);

  lizzie::ui::MainWindow window;
  check(window.startFoxForTest(), "fox server started from the main window");
  const quint16 port = window.foxPortForTest();
  check(port != 0, "fox port available");

  QTcpSocket client;
  client.connectToHost(QStringLiteral("127.0.0.1"), port);
  check(client.waitForConnected(3000), "fake fox client connected");

  client.write(lizzie::FoxProtocol::buildPacket("FARULE", {"19", "600", "30", "5", "650"}));
  client.flush();
  check(waitFor([&]() { return window.board()->width() == 19; }), "FARULE applied");

  client.write(lizzie::FoxProtocol::buildPacket("FAMOVE", {"1", "B", "1^3^3^B"}));
  client.flush();
  check(waitFor([&]() { return window.board()->moveNumber() == 1; }), "FAMOVE applied");
  check(window.board()->at(3, 3) == lizzie::Stone::Black, "fox move on the board");
  check(window.board()->blacksTurn() == false, "white to play after fox move");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
