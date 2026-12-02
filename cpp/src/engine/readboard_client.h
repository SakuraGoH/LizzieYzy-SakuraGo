#pragma once

#include <QObject>
#include <QString>

#include <vector>

class QTcpServer;
class QTcpSocket;

#include "core/stone.h"

namespace lizzie {

/**
 * Client for the external "readboard" tool used by the Java build.
 *
 * The tool recognises a board from the screen and streams a small line protocol
 * over TCP: `ready`, `version N`, `start W H`, `re=` stone rows, `end`, `clear`.
 * Recognition itself stays in the external program; this class only parses the
 * protocol and exposes the resulting position.
 */
class ReadBoardClient : public QObject {
  Q_OBJECT

 public:
  explicit ReadBoardClient(QObject* parent = nullptr);
  ~ReadBoardClient() override;

  /** Original behaviour: listen and let readboard.exe connect back to us. */
  bool listen(quint16 port = 0);
  quint16 listeningPort() const;
  void connectToTool(const QString& host, quint16 port);
  void disconnectFromTool();
  bool isConnected() const;

  void sendCommand(const QString& command);

  int boardWidth() const { return width_; }
  int boardHeight() const { return height_; }
  bool hasLastMove() const { return hasLastMove_; }
  int lastMoveX() const { return lastMoveX_; }
  int lastMoveY() const { return lastMoveY_; }
  lizzie::Stone lastMoveColor() const { return lastMoveColor_; }

 signals:
  void ready();
  void versionReceived(int version);
  void boardSizeChanged(int width, int height);
  void cleared();
  void boardSynced(const std::vector<lizzie::Stone>& stones, int width, int height);
  void logLine(const QString& line);

 private:
  void onReadyRead();
  void adoptSocket(QTcpSocket* socket);
  void handleLine(const QString& line);

  QTcpSocket* socket_ = nullptr;
  QTcpServer* server_ = nullptr;
  QString buffer_;
  int width_ = 19;
  int height_ = 19;
  std::vector<Stone> pending_;
  bool hasLastMove_ = false;
  int lastMoveX_ = -1;
  int lastMoveY_ = -1;
  Stone lastMoveColor_ = Stone::Empty;
};

}  // namespace lizzie
