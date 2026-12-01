// Fox Weiqi AI protocol server (port of FoxBridge + FoxClientServer).
//
// Listens on a TCP port, decodes the `$COMMAND,items*hh` packets sent by the
// Fox client (FARULE/FASTATUS/FAMOVE/FASKIP/FATIMELEFT/FARESULT/FASCORE) and
// answers with AFPLAY/AFSKIP/AFGIVEUP. Recognition of the packet format and the
// 19x19 coordinate mapping lives in fox_protocol.h.
#pragma once

#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>

#include <memory>

#include "core/stone.h"
#include "engine/fox_protocol.h"

class QTcpServer;
class QTcpSocket;

namespace lizzie {

struct FoxMove {
  int number = 0;
  int x = -1;
  int y = -1;
  Stone color = Stone::Empty;
  bool pass = false;
};

/**
 * Fox Weiqi AI protocol server (port of `FoxBridge` + `FoxClientServer`).
 *
 * The Fox client connects to this TCP port and drives the game with FARULE /
 * FASTATUS / FAMOVE / FASKIP / FATIMELEFT / FARESULT / FASCORE. The AI answers
 * with AFPLAY / AFSKIP / AFGIVEUP packets.
 */
class FoxBridge : public QObject {
  Q_OBJECT

 public:
  explicit FoxBridge(QObject* parent = nullptr);
  ~FoxBridge() override;

  bool listen(quint16 port);
  void close();
  quint16 port() const;
  bool isConnected() const { return socket_ != nullptr; }

  void sendPlay(Stone color, const QString& vertex);
  void sendSkip(Stone color);
  void sendGiveUp(Stone color);

  Stone aiColor() const { return aiColor_; }
  int boardSize() const { return boardSize_; }
  double komi() const { return komi_; }

 signals:
  void connectionChanged(bool connected);
  void ruleChanged(int size, double komi, const QStringList& handicap);
  void replayMoves(const QList<lizzie::FoxMove>& moves);
  void foxMove(int x, int y, Stone color);
  void aiTurn(Stone color);
  void gameEnded();
  void scoreRequested(const QString& opponentScore);
  void log(const QString& text);

 private:
  void onNewConnection();
  void onReadyRead();
  void handlePacket(const FoxPacket& packet);
  void handleFarule(const QStringList& items);
  void handleFastatus(const QStringList& items);
  void handleFamove(const QStringList& items);
  void handleFaskip(const QStringList& items);
  void handleFaresult();
  void handleFascore(const QStringList& items);
  void sendPacket(const QString& command, const QStringList& items);

  QTcpServer* server_ = nullptr;
  QTcpSocket* socket_ = nullptr;
  QString buffer_;
  QMap<int, FoxMove> moves_;
  Stone aiColor_ = Stone::Black;
  int boardSize_ = 19;
  double komi_ = 7.5;
  int lastMoveNumber_ = 0;
  bool waitingGenmove_ = false;
};

}  // namespace lizzie
