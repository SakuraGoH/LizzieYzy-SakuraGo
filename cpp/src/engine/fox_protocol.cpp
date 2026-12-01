#include "engine/fox_protocol.h"

#include <QPoint>

namespace lizzie {

namespace {
const QString kLetters = QStringLiteral("ABCDEFGHJKLMNOPQRST");
}

quint8 FoxProtocol::checksum(const QByteArray& raw) {
  quint8 chk = 0;
  const int start = (!raw.isEmpty() && raw.at(0) == '$') ? 1 : 0;
  for (int i = start; i < raw.size(); ++i) chk ^= static_cast<quint8>(raw.at(i));
  return chk;
}

QByteArray FoxProtocol::buildPacket(const QString& command, const QStringList& items) {
  QString text = QStringLiteral("$") + command;
  for (const QString& item : items) text += QLatin1Char(',') + item;
  const QByteArray raw = text.toUtf8();
  const quint8 chk = checksum(raw);
  QByteArray packet = raw;
  packet += QByteArray("*") + QByteArray::number(chk, 16).rightJustified(2, '0').toUpper();
  packet += "\r\n";
  return packet;
}

std::optional<FoxPacket> FoxProtocol::parsePacket(const QString& line) {
  QString text = line.trimmed();
  if (!text.startsWith(QLatin1Char('$'))) return std::nullopt;
  const int star = text.indexOf(QLatin1Char('*'));
  if (star >= 0) text = text.left(star);
  text = text.mid(1);
  const QStringList parts = text.split(QLatin1Char(','));
  if (parts.isEmpty() || parts.first().isEmpty()) return std::nullopt;
  FoxPacket packet;
  packet.command = parts.first();
  for (int i = 1; i < parts.size(); ++i) packet.items << parts.at(i);
  return packet;
}

QString foxVertexFromXy(int x, int y) {
  if (x < 0 || x >= kLetters.size() || y < 0 || y >= 19) return QStringLiteral("pass");
  return QString(kLetters.at(x)) + QString::number(19 - y);
}

std::optional<QPoint> foxXyFromVertex(const QString& vertex) {
  const QString text = vertex.trimmed().toUpper();
  if (text == QLatin1String("PASS") || text.isEmpty()) return std::nullopt;
  const QChar letter = text.at(0);
  const int x = kLetters.indexOf(letter);
  if (x < 0) return std::nullopt;
  bool ok = false;
  const int number = text.mid(1).toInt(&ok);
  if (!ok) return std::nullopt;
  const int y = 19 - number;
  if (y < 0 || y >= 19) return std::nullopt;
  return QPoint(x, y);
}

}  // namespace lizzie
