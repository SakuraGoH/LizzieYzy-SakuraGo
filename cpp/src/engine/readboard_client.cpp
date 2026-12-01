#include "engine/readboard_client.h"

#include <QTcpSocket>
#include <QStringList>

namespace lizzie {

ReadBoardClient::ReadBoardClient(QObject* parent) : QObject(parent) {}

ReadBoardClient::~ReadBoardClient() { disconnectFromTool(); }

void ReadBoardClient::connectToTool(const QString& host, quint16 port) {
  disconnectFromTool();
  socket_ = new QTcpSocket(this);
  connect(socket_, &QTcpSocket::readyRead, this, &ReadBoardClient::onReadyRead);
  connect(socket_, &QTcpSocket::disconnected, this, [this]() {
    buffer_.clear();
    emit logLine(QStringLiteral("readboard disconnected"));
  });
  socket_->connectToHost(host, port);
}

void ReadBoardClient::disconnectFromTool() {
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
    const QStringList cells = line.mid(3).split(QLatin1Char(','), Qt::SkipEmptyParts);
    for (const QString& cell : cells) {
      if (cell.isEmpty()) {
        pending_.push_back(Stone::Empty);
        continue;
      }
      switch (cell.at(0).unicode()) {
        case '1':
          pending_.push_back(Stone::Black);
          break;
        case '2':
          pending_.push_back(Stone::White);
          break;
        default:
          pending_.push_back(Stone::Empty);
          break;
      }
    }
  } else if (line.startsWith(QLatin1String("end"))) {
    if (!pending_.empty()) {
      const std::size_t expected = static_cast<std::size_t>(width_ * height_);
      if (pending_.size() >= expected) pending_.resize(expected);
      emit boardSynced(pending_, width_, height_);
    }
    pending_.clear();
  }
}

}  // namespace lizzie
