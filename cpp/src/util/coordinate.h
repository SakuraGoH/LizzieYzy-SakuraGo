#pragma once

#include <QPoint>
#include <QString>

#include <optional>

namespace lizzie {

/** "Q16" -> board point; letter I is skipped like in GTP. Returns nullopt for
 *  pass/resign/out-of-range input. */
inline std::optional<QPoint> gtpToPoint(const QString& move, int width, int height) {
  const QString text = move.trimmed().toUpper();
  if (text.size() < 2) return std::nullopt;
  const QChar letter = text.at(0);
  if (letter < QLatin1Char('A') || letter > QLatin1Char('Z')) return std::nullopt;
  int x = letter.unicode() - 'A';
  if (letter > QLatin1Char('I')) --x;
  bool ok = false;
  const int number = text.mid(1).toInt(&ok);
  if (!ok) return std::nullopt;
  const int y = height - number;
  if (x < 0 || x >= width || y < 0 || y >= height) return std::nullopt;
  return QPoint(x, y);
}

/** Board point -> "Q16" (letter I skipped). */
inline QString pointToGtp(int x, int y, int height) {
  int letterIndex = x;
  if (x >= 8) ++letterIndex;
  return QString(QChar('A' + letterIndex)) + QString::number(height - y);
}

}  // namespace lizzie
