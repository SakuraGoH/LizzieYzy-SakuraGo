#include <QCoreApplication>
#include <QEventLoop>
#include <QElapsedTimer>
#include <QTcpSocket>
#include <QThread>

#include <cstdio>

#include "engine/fox_bridge.h"
#include "engine/fox_protocol.h"

using namespace lizzie;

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

QByteArray readPacket(QTcpSocket& socket, int timeoutMs = 3000) {
  QElapsedTimer timer;
  timer.start();
  QByteArray buffer;
  while (timer.elapsed() < timeoutMs) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    if (socket.waitForReadyRead(20)) buffer += socket.readAll();
    if (buffer.contains('\n')) break;
  }
  return buffer;
}

}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  // ---- codec ----
  {
    const QByteArray packet = FoxProtocol::buildPacket("FARULE", {"19", "600", "30", "5", "650"});
    const QString text = QString::fromUtf8(packet).trimmed();
    const auto parsed = FoxProtocol::parsePacket(text);
    check(parsed.has_value(), "packet parsed");
    check(parsed && parsed->command == QStringLiteral("FARULE"), "command decoded");
    check(parsed && parsed->items.size() == 5 && parsed->items[0] == QStringLiteral("19"),
          "items decoded");
    const int star = packet.indexOf('*');
    check(star > 0 && packet.mid(star + 3, 2) == QByteArray("\r\n"), "packet terminator");
    check(FoxProtocol::checksum(packet.left(star)) ==
              static_cast<quint8>(std::strtol(packet.mid(star + 1, 2).constData(), nullptr, 16)),
          "checksum round trip");
  }

  // ---- coordinates ----
  check(foxVertexFromXy(0, 18) == QStringLiteral("A1"), "xy -> A1");
  check(foxVertexFromXy(15, 3) == QStringLiteral("Q16"), "xy -> Q16 (I skipped)");
  const auto xy = foxXyFromVertex(QStringLiteral("Q16"));
  check(xy && xy->x() == 15 && xy->y() == 3, "Q16 -> xy");

  // ---- bridge ----
  FoxBridge bridge;
  int ruleSize = 0;
  double ruleKomi = 0;
  QStringList handicap;
  bool gotFoxMove = false;
  int moveX = -1;
  int moveY = -1;
  Stone moveColor = Stone::Empty;
  int aiTurns = 0;
  Stone aiColor = Stone::Empty;
  bool gameEnded = false;

  QObject::connect(&bridge, &FoxBridge::ruleChanged,
                   [&](int size, double komi, const QStringList& stones) {
                     ruleSize = size;
                     ruleKomi = komi;
                     handicap = stones;
                   });
  QObject::connect(&bridge, &FoxBridge::foxMove, [&](int x, int y, Stone color) {
    gotFoxMove = true;
    moveX = x;
    moveY = y;
    moveColor = color;
  });
  QObject::connect(&bridge, &FoxBridge::aiTurn, [&](Stone color) {
    ++aiTurns;
    aiColor = color;
  });
  QObject::connect(&bridge, &FoxBridge::gameEnded, [&]() { gameEnded = true; });

  check(bridge.listen(0), "fox server listening");
  const quint16 port = bridge.port();

  QTcpSocket client;
  client.connectToHost(QStringLiteral("127.0.0.1"), port);
  check(client.waitForConnected(3000), "fox client connected");
  check(waitFor([&]() { return bridge.isConnected(); }), "bridge reports connection");

  client.write(FoxProtocol::buildPacket("FARULE", {"19", "600", "30", "5", "650"}));
  client.flush();
  check(waitFor([&]() { return ruleSize == 19; }), "FARULE received");
  check(ruleKomi == 6.5, "komi parsed as 6.5");
  check(handicap.isEmpty(), "no handicap stones");

  client.write(FoxProtocol::buildPacket("FAMOVE", {"1", "B", "1^3^3^B"}));
  client.flush();
  check(waitFor([&]() { return gotFoxMove; }), "FAMOVE received");
  check(moveX == 3 && moveY == 3 && moveColor == Stone::Black, "FAMOVE coordinates");
  check(aiTurns == 1 && aiColor == Stone::Black, "AI turn signalled");

  // duplicate move must not be emitted twice
  gotFoxMove = false;
  client.write(FoxProtocol::buildPacket("FAMOVE", {"0", "B", "1^3^3^B"}));
  client.flush();
  QThread::msleep(120);
  check(!gotFoxMove, "duplicate FAMOVE ignored");

  bridge.sendPlay(Stone::Black, QStringLiteral("Q16"));
  const QByteArray reply = readPacket(client);
  check(reply.startsWith("$AFPLAY,"), "AFPLAY packet sent");
  const auto parsed = FoxProtocol::parsePacket(QString::fromUtf8(reply).trimmed());
  check(parsed && parsed->items.size() == 2 && parsed->items[0] == QStringLiteral("B"),
        "AFPLAY payload");

  client.write(FoxProtocol::buildPacket("FARESULT", {"B+R"}));
  client.flush();
  check(waitFor([&]() { return gameEnded; }), "FARESULT -> game ended");

  client.disconnectFromHost();
  bridge.close();

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
