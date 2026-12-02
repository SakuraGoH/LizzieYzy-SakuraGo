#include "ui/winrate_graph.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>

#include "ui/lang.h"

namespace lizzie::ui {

WinrateGraph::WinrateGraph(QWidget* parent) : QWidget(parent) {
  setMinimumSize(180, 140);
}

void WinrateGraph::setWinrate(int moveNumber, double blackWinratePercent) {
  if (moveNumber < 0) return;
  if (static_cast<int>(series_.size()) <= moveNumber) series_.resize(moveNumber + 1, 50.0);
  series_[static_cast<std::size_t>(moveNumber)] = blackWinratePercent;
  moveCount_ = std::max(moveCount_, moveNumber);
  update();
}

void WinrateGraph::clear() {
  series_.clear();
  moveCount_ = 0;
  update();
}

void WinrateGraph::paintEvent(QPaintEvent*) {
  QPainter p(this);
  p.fillRect(rect(), QColor(28, 28, 28));
  p.setRenderHint(QPainter::Antialiasing, true);

  const QRectF area = rect().adjusted(28, 8, -8, -18);
  if (area.width() <= 2 || area.height() <= 2) return;

  // Grid: 0/50/100 %.
  p.setPen(QPen(QColor(90, 90, 90), 1, Qt::DashLine));
  for (int i = 0; i <= 2; ++i) {
    const double y = area.top() + area.height() * i / 2.0;
    p.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
  }

  p.setPen(QColor(200, 200, 200));
  QFont font = p.font();
  font.setPointSize(8);
  p.setFont(font);
  p.drawText(QRectF(0, area.top() - 6, 26, 12), Qt::AlignRight, QStringLiteral("100"));
  p.drawText(QRectF(0, area.center().y() - 6, 26, 12), Qt::AlignRight, QStringLiteral("50"));
  p.drawText(QRectF(0, area.bottom() - 6, 26, 12), Qt::AlignRight, QStringLiteral("0"));

  const int count = std::max(moveCount_, 1);
  const double stepX = count > 0 ? area.width() / std::max(1, count - 1) : 0.0;

  // Winrate line (black).
  QPainterPath path;
  bool started = false;
  for (int i = 0; i < static_cast<int>(series_.size()); ++i) {
    const double value = std::clamp(series_[static_cast<std::size_t>(i)], 0.0, 100.0);
    const double x = area.left() + stepX * i;
    const double y = area.bottom() - area.height() * value / 100.0;
    if (!started) {
      path.moveTo(x, y);
      started = true;
    } else {
      path.lineTo(x, y);
    }
  }
  if (started) {
    p.setPen(QPen(QColor(80, 200, 255), 1.6));
    p.drawPath(path);
  }

  p.setPen(QColor(160, 160, 160));
  p.drawText(QRectF(area.left(), area.bottom() + 2, area.width(), 16), Qt::AlignLeft,
             Lang::instance().t(QStringLiteral("winrate (black)")));
}

}  // namespace lizzie::ui
