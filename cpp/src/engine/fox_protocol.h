#pragma once

#include <QByteArray>
#include <QPoint>
#include <QString>
#include <QStringList>

#include <optional>

namespace lizzie {

/** A decoded Fox Weiqi packet: "$COMMAND,item,item*hh". */
struct FoxPacket {
  QString command;
  QStringList items;
};

/** Fox private protocol codec (port of the Java `FoxProtocol`). */
class FoxProtocol {
 public:
  static quint8 checksum(const QByteArray& raw);
  static QByteArray buildPacket(const QString& command, const QStringList& items = {});
  static std::optional<FoxPacket> parsePacket(const QString& line);
};

/** 19x19 coordinate helpers shared by the Fox bridge. */
QString foxVertexFromXy(int x, int y);
std::optional<QPoint> foxXyFromVertex(const QString& vertex);

}  // namespace lizzie
