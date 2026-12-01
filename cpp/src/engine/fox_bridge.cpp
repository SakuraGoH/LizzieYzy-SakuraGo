#include "engine/fox_bridge.h"

#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>

namespace lizzie {

namespace {

std::optional<FoxMove> parseMoveItem(const QString& item) {
  const QStringList parts = item.split(QLatin1Char('^'));
  if (parts.size() < 4) return std::nullopt;
  bool ok = false;
  FoxMove move;
  move.number = parts.at(0).toInt(&ok);
  if (!ok) return std::nullopt;
  move.x = parts.at(1).toInt(&ok);
  if (!ok) return std::nullopt;
  move.y = parts.at(2).toInt(&ok);
  if (!ok) return std::nullopt;
  move.color = parts.at(3).startsWith(QLatin1String("B"), Qt::CaseInsensitive) ? Stone::Black
                                                                              : Stone::White;
  if (move.x < 0 || move.y < 0) {
    move.pass = true;
  }
  return move;
}

QString colorLetter(Stone color) { return color == Stone::Black ? "B" : "W"; }

}  // namespace

FoxBridge::FoxBridge(QObject* parent) : QObject(parent) {}

FoxBridge::~FoxBridge() { close(); }

bool FoxBridge::listen(quint16 port) {
  close();
  server_ = new QTcpServer(this);
  connect(server_, &QTcpServer::newConnection, this, &FoxBridge::onNewConnection);
  if (!server_->listen(QHostAddress::Any, port)) {
    server_->deleteLater();
    server_ = nullptr;
    return false;
  }
  return true;
}

void FoxBridge::close() {
  if (socket_) {
    socket_->disconnect(this);
    socket_->close();
    socket_->deleteLater();
    socket_ = nullptr;
    emit connectionChanged(false);
  }
  if (server_) {
    server_->close();
    server_->deleteLater();
    server_ = nullptr;
  }
  moves_.clear();
  lastMoveNumber_ = 0;
  waitingGenmove_ = false;
}

quint16 FoxBridge::port() const { return server_ ? server_->serverPort() : 0; }

void FoxBridge::onNewConnection() {
  if (!server_) return;
  QTcpSocket* socket = server_->nextPendingConnection();
  if (!socket) return;
  if (socket_) {
    socket_->disconnect(this);
    socket_->close();
    socket_->deleteLater();
  }
  socket_ = socket;
  buffer_.clear();
  connect(socket_, &QTcpSocket::readyRead, this, &FoxBridge::onReadyRead);
  connect(socket_, &QTcpSocket::disconnected, this, [this]() {
    socket_ = nullptr;
    buffer_.clear();
    emit connectionChanged(false);
    emit log(QStringLiteral("Fox client disconnected"));
  });
  emit connectionChanged(true);
  emit log(QStringLiteral("Fox client connected"));
}

void FoxBridge::onReadyRead() {
  if (!socket_) return;
  buffer_ += QString::fromUtf8(socket_->readAll());
  int newline = buffer_.indexOf(QLatin1Char('\n'));
  while (newline >= 0) {
    QString line = buffer_.left(newline);
    buffer_.remove(0, newline + 1);
    if (line.endsWith(QLatin1Char('\r'))) line.chop(1);
    if (!line.isEmpty()) {
      if (const auto packet = FoxProtocol::parsePacket(line)) {
        handlePacket(*packet);
      }
    }
    newline = buffer_.indexOf(QLatin1Char('\n'));
  }
}

void FoxBridge::handlePacket(const FoxPacket& packet) {
  if (packet.command == QLatin1String("FARULE")) {
    handleFarule(packet.items);
  } else if (packet.command == QLatin1String("FASTATUS")) {
    handleFastatus(packet.items);
  } else if (packet.command == QLatin1String("FAMOVE")) {
    handleFamove(packet.items);
  } else if (packet.command == QLatin1String("FASKIP")) {
    handleFaskip(packet.items);
  } else if (packet.command == QLatin1String("FATIMELEFT")) {
    // The engine plays with its own clock; nothing to do.
  } else if (packet.command == QLatin1String("FARESULT")) {
    handleFaresult();
  } else if (packet.command == QLatin1String("FASCORE")) {
    handleFascore(packet.items);
  }
}

void FoxBridge::handleFarule(const QStringList& items) {
  if (items.size() < 5) return;
  bool ok = false;
  boardSize_ = items.at(0).toInt(&ok);
  if (!ok || boardSize_ < 2) boardSize_ = 19;
  komi_ = items.at(4).toInt() / 100.0;
  QStringList handicap;
  for (int i = 5; i < items.size(); ++i) {
    const auto move = parseMoveItem(items.at(i));
    if (!move || move->pass) continue;
    handicap << foxVertexFromXy(move->x, move->y);
  }
  moves_.clear();
  lastMoveNumber_ = 0;
  waitingGenmove_ = false;
  emit ruleChanged(boardSize_, komi_, handicap);
  emit log(QStringLiteral("FARULE: board %1, komi %2, handicap %3")
               .arg(boardSize_)
               .arg(komi_)
               .arg(handicap.join(QLatin1Char(' '))));
}

void FoxBridge::handleFastatus(const QStringList& items) {
  if (items.isEmpty() || items.at(0) == QLatin1String("0")) {
    emit log(QStringLiteral("FASTATUS: not in a game"));
    return;
  }
  if (items.size() > 1) {
    aiColor_ = items.at(1).startsWith(QLatin1String("W"), Qt::CaseInsensitive) ? Stone::White
                                                                             : Stone::Black;
  }
  QList<FoxMove> replay;
  for (int i = 2; i < items.size(); ++i) {
    const auto move = parseMoveItem(items.at(i));
    if (!move) continue;
    moves_.insert(move->number, *move);
    lastMoveNumber_ = std::max(lastMoveNumber_, move->number);
    replay.append(*move);
  }
  emit replayMoves(replay);
  emit log(QStringLiteral("FASTATUS: replay to move %1").arg(lastMoveNumber_));
}

void FoxBridge::handleFamove(const QStringList& items) {
  if (items.isEmpty()) return;
  const bool isAiTurn = items.at(0) == QLatin1String("1");
  if (items.size() > 1) {
    aiColor_ = items.at(1).startsWith(QLatin1String("W"), Qt::CaseInsensitive) ? Stone::White
                                                                             : Stone::Black;
  }
  if (items.size() > 2 && items.at(2) != QLatin1String("0^0^0^N")) {
    if (const auto move = parseMoveItem(items.at(2))) {
      const bool duplicate = moves_.contains(move->number) &&
                             moves_.value(move->number).x == move->x &&
                             moves_.value(move->number).y == move->y &&
                             moves_.value(move->number).color == move->color;
      moves_.insert(move->number, *move);
      lastMoveNumber_ = std::max(lastMoveNumber_, move->number);
      if (!duplicate && !move->pass) {
        emit foxMove(move->x, move->y, move->color);
        emit log(QStringLiteral("FAMOVE: %1 %2 (move %3)")
                     .arg(colorLetter(move->color),
                          foxVertexFromXy(move->x, move->y))
                     .arg(move->number));
      }
    }
  }
  if (isAiTurn) {
    waitingGenmove_ = true;
    emit aiTurn(aiColor_);
  }
}

void FoxBridge::handleFaskip(const QStringList& items) {
  if (items.isEmpty()) return;
  if (items.size() > 1) {
    aiColor_ = items.at(1).startsWith(QLatin1String("W"), Qt::CaseInsensitive) ? Stone::White
                                                                             : Stone::Black;
  }
  if (items.at(0) == QLatin1String("1")) {
    waitingGenmove_ = true;
    emit aiTurn(aiColor_);
  }
}

void FoxBridge::handleFaresult() {
  waitingGenmove_ = false;
  moves_.clear();
  lastMoveNumber_ = 0;
  emit gameEnded();
  emit log(QStringLiteral("FARESULT: game ended"));
}

void FoxBridge::handleFascore(const QStringList& items) {
  emit scoreRequested(items.isEmpty() ? QStringLiteral("0") : items.first());
}

void FoxBridge::sendPacket(const QString& command, const QStringList& items) {
  if (!socket_ || socket_->state() != QAbstractSocket::ConnectedState) return;
  socket_->write(FoxProtocol::buildPacket(command, items));
  socket_->flush();
}

void FoxBridge::sendPlay(Stone color, const QString& vertex) {
  const auto xy = foxXyFromVertex(vertex);
  if (!xy) {
    sendSkip(color);
    return;
  }
  ++lastMoveNumber_;
  const QString moveStr = QStringLiteral("%1^%2^%3^%4")
                              .arg(lastMoveNumber_)
                              .arg(xy->x())
                              .arg(xy->y())
                              .arg(colorLetter(color));
  sendPacket(QStringLiteral("AFPLAY"), {colorLetter(color), moveStr});
  FoxMove move;
  move.number = lastMoveNumber_;
  move.x = xy->x();
  move.y = xy->y();
  move.color = color;
  moves_.insert(move.number, move);
  emit log(QStringLiteral("AFPLAY %1 %2").arg(colorLetter(color), moveStr));
}

void FoxBridge::sendSkip(Stone color) {
  ++lastMoveNumber_;
  sendPacket(QStringLiteral("AFSKIP"), {colorLetter(color)});
  emit log(QStringLiteral("AFSKIP %1").arg(colorLetter(color)));
}

void FoxBridge::sendGiveUp(Stone color) {
  sendPacket(QStringLiteral("AFGIVEUP"), {colorLetter(color)});
  emit log(QStringLiteral("AFGIVEUP %1").arg(colorLetter(color)));
}

}  // namespace lizzie
