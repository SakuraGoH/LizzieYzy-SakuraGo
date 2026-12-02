#include <QCoreApplication>
#include <QElapsedTimer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QThread>

#include <cstdio>
#include <string>

#include "engine/readboard_client.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}

bool waitFor(const std::function<bool()>& predicate, int timeoutMs = 3000) {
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

  QTcpServer server;
  check(server.listen(QHostAddress::LocalHost, 0), "fake readboard server listening");

  lizzie::ReadBoardClient client;
  bool ready = false;
  int version = 0;
  int width = 0;
  int height = 0;
  bool cleared = false;
  int syncedStones = -1;
  lizzie::Stone firstStone = lizzie::Stone::Empty;
  lizzie::Stone lastStone = lizzie::Stone::Empty;

  QObject::connect(&client, &lizzie::ReadBoardClient::ready, [&]() { ready = true; });
  QObject::connect(&client, &lizzie::ReadBoardClient::versionReceived,
                   [&](int value) { version = value; });
  QObject::connect(&client, &lizzie::ReadBoardClient::boardSizeChanged,
                   [&](int w, int h) {
                     width = w;
                     height = h;
                   });
  QObject::connect(&client, &lizzie::ReadBoardClient::cleared, [&]() { cleared = true; });
  QObject::connect(&client, &lizzie::ReadBoardClient::boardSynced,
                   [&](const std::vector<lizzie::Stone>& stones, int, int) {
                     syncedStones = static_cast<int>(stones.size());
                     if (!stones.empty()) firstStone = stones.front();
                     if (!stones.empty()) lastStone = stones.back();
                   });

  client.connectToTool(QStringLiteral("127.0.0.1"), server.serverPort());
  check(waitFor([&]() { return server.hasPendingConnections(); }), "client connected");

  QTcpSocket* tool = server.nextPendingConnection();
  check(tool != nullptr, "server accepted socket");
  if (!tool) return 1;

  tool->write("ready\n");
  tool->write("version 220430\n");
  tool->write("start 9 9\n");
  check(waitFor([&]() { return ready && version == 220430 && width == 9 && height == 9; }),
        "handshake parsed");

  tool->write("clear\n");
  check(waitFor([&]() { return cleared; }), "clear parsed");

  for (int row = 0; row < 9; ++row) {
    QString line = QStringLiteral("re=");
    for (int column = 0; column < 9; ++column) {
      if (column > 0) line += QLatin1Char(',');
      const bool first = (row == 0 && column == 0);
      const bool last = (row == 8 && column == 8);
      line += first ? QStringLiteral("1") : (last ? QStringLiteral("3") : QString());
    }
    tool->write((line + QLatin1Char('\n')).toUtf8());
  }
  tool->write("end\n");
  check(waitFor([&]() { return syncedStones == 81; }), "81 stones synced");
  check(firstStone == lizzie::Stone::Black, "first stone recognised as black");
  check(lastStone == lizzie::Stone::Black, "last stone kept after trailing empties");
  check(client.hasLastMove(), "last move marker parsed");
  check(client.lastMoveX() == 8 && client.lastMoveY() == 8, "last move coordinates parsed");
  check(client.lastMoveColor() == lizzie::Stone::Black, "last move colour parsed");

  tool->disconnectFromHost();
  client.disconnectFromTool();
  server.close();

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
