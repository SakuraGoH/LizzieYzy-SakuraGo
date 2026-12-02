#include "engine/readboard_client.h"

#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>
#include <QStringList>

namespace lizzie {

ReadBoardClient::ReadBoardClient(QObject* parent) : QObject(parent) {}

ReadBoardClient::~ReadBoardClient() { disconnectFromTool(); }

bool ReadBoardClient::listen(quint16 port) {
  disconnectFromTool();
  if (!server_) server_ = new QTcpServer(this);
  if (!server_->listen(QHostAddress::LocalHost, port)) {
    emit logLine(QStringLiteral("cannot listen: %1").arg(server_->errorString()));
    return false;
  }
  connect(server_, &QTcpServer::newConnection, this, [this]() {
    while (server_ && server_->hasPendingConnections()) {
      QTcpSocket* socket = server_->nextPendingConnection();
      adoptSocket(socket);
    }
  });
  return true;
}

quint16 ReadBoardClient::listeningPort() const {
  return server_ ? server_->serverPort() : 0;
}

void ReadBoardClient::adoptSocket(QTcpSocket* socket) {
  if (!socket) return;
  if (socket_) {
    socket_->disconnect(this);
    socket_->deleteLater();
  }
  socket_ = socket;
  connect(socket_, &QTcpSocket::readyRead, this, &ReadBoardClient::onReadyRead);
  connect(socket_, &QTcpSocket::disconnected, this, [this]() {
    buffer_.clear();
    emit logLine(QStringLiteral("readboard disconnected"));
  });
  emit logLine(QStringLiteral("readboard connected"));
}

void ReadBoardClient::connectToTool(const QString& host, quint16 port) {
  disconnectFromTool();
  auto* socket = new QTcpSocket(this);
  adoptSocket(socket);
  socket->connectToHost(host, port);
}

void ReadBoardClient::disconnectFromTool() {
  if (server_) {
    server_->close();
    server_->deleteLater();
    server_ = nullptr;
  }
  if (!socket_) return;
  socket_->disconnect(this);
  socket_->close();
  socket_->deleteLater();
  socket_ = nullptr;
  buffer_.clear();
}

bool ReadBoardClient::isConnected() const {
  return socket_ && socket_->state() == QAbstractSocket::ConnectedState;
}

void ReadBoardClient::sendCommand(const QString& command) {
  if (!isConnected()) return;
  socket_->write((command + QLatin1Char('\n')).toUtf8());
  socket_->flush();
}

void ReadBoardClient::onReadyRead() {
  if (!socket_) return;
  buffer_ += QString::fromUtf8(socket_->readAll());
  int newline = buffer_.indexOf(QLatin1Char('\n'));
  while (newline >= 0) {
    QString line = buffer_.left(newline);
    buffer_.remove(0, newline + 1);
    if (line.endsWith(QLatin1Char('\r'))) line.chop(1);
    if (!line.isEmpty()) handleLine(line);
    newline = buffer_.indexOf(QLatin1Char('\n'));
  }
}

void ReadBoardClient::handleLine(const QString& line) {
  emit logLine(line);

  if (line == QLatin1String("ready")) {
    emit ready();
  } else if (line.startsWith(QLatin1String("version"))) {
    const QStringList params = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (params.size() >= 2) emit versionReceived(params.at(1).toInt());
  } else if (line.startsWith(QLatin1String("start"))) {
    const QStringList params = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (params.size() >= 3) {
      width_ = params.at(1).toInt();
      height_ = params.at(2).toInt();
      emit boardSizeChanged(width_, height_);
    }
  } else if (line.startsWith(QLatin1String("clear"))) {
    pending_.clear();
    emit cleared();
  } else if (line.startsWith(QLatin1String("re="))) {
    // Keep empty cells: the tool may omit trailing empties, which used to drop the
    // last stone of a row (and therefore the newest move) from the position.
    const QStringList cells = line.mid(3).split(QLatin1Char(','));
    const std::size_t rowStart = pending_.size();
    for (const QString& cell : cells) {
      const QChar ch = cell.isEmpty() ? QChar('0') : cell.at(0);
      switch (ch.unicode()) {
        case '1':
          pending_.push_back(Stone::Black);
          break;
        case '2':
          pending_.push_back(Stone::White);
          break;
        case '3':
        case '4': {
          // 3/4 mark the latest move (black/white); the stone itself is on the board.
          const Stone colour = (ch == QLatin1Char('3')) ? Stone::Black : Stone::White;
          pending_.push_back(colour);
          const std::size_t index = pending_.size() - 1;
          if (width_ > 0) {
            lastMoveX_ = static_cast<int>(index % static_cast<std::size_t>(width_));
            lastMoveY_ = static_cast<int>(index / static_cast<std::size_t>(width_));
            lastMoveColor_ = colour;
            hasLastMove_ = true;
          }
          break;
        }
        default:
          pending_.push_back(Stone::Empty);
          break;
      }
    }
    if (width_ > 0) {
      while (pending_.size() - rowStart < static_cast<std::size_t>(width_)) {
        pending_.push_back(Stone::Empty);
      }
    }
  } else if (line.startsWith(QLatin1String("end"))) {
    if (!pending_.empty()) {
      const std::size_t expected = static_cast<std::size_t>(width_ * height_);
      if (pending_.size() < expected) pending_.resize(expected, Stone::Empty);
      if (pending_.size() > expected) pending_.resize(expected);
      emit boardSynced(pending_, width_, height_);
    }
    pending_.clear();
  }
}

}  // namespace lizzie
