#include "ui/winrate_graph.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>

#include "ui/lang.h"

namespace lizzie::ui {

WinrateGraph::WinrateGraph(QWidget* parent) : QWidget(parent) {
  setMinimumSize(180, 140);
  setMouseTracking(true);
}

void WinrateGraph::mouseMoveEvent(QMouseEvent* event) {
  const QRectF area = rect().adjusted(28, 8, -8, -18);
  const int count = std::max(moveCount_, 1);
  const double stepX = count > 0 ? area.width() / std::max(1, count - 1) : 0.0;
  int index = -1;
  if (stepX > 0.0 && event->position().x() >= area.left() - stepX / 2 &&
      event->position().x() <= area.right() + stepX / 2) {
    index = static_cast<int>(std::lround((event->position().x() - area.left()) / stepX));
    index = std::clamp(index, 0, std::max(0, static_cast<int>(series_.size()) - 1));
  }
  if (index != hoverIndex_) {
    hoverIndex_ = index;
    update();
  }
}

void WinrateGraph::leaveEvent(QEvent* event) {
  if (hoverIndex_ >= 0) {
    hoverIndex_ = -1;
    update();
  }
  QWidget::leaveEvent(event);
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

void WinrateGraph::setScore(int moveNumber, double blackScoreLead) {
  if (moveNumber < 0) return;
  if (static_cast<int>(scores_.size()) <= moveNumber) scores_.resize(moveNumber + 1, 0.0);
  scores_[static_cast<std::size_t>(moveNumber)] = blackScoreLead;
  moveCount_ = std::max(moveCount_, moveNumber);
  update();
}

void WinrateGraph::paintEvent(QPaintEvent*) {
  QPainter p(this);
  p.fillRect(rect(), QColor(28, 28, 28));
  p.setRenderHint(QPainter::Antialiasing, true);

  const QRectF area = rect().adjusted(28, 8, -8, -18);
  if (area.width() <= 2 || area.height() <= 2) return;

  p.setPen(QPen(QColor(90, 90, 90), 1, Qt::DashLine));
  for (int i = 0; i <= 2; ++i) {
    const double y = area.top() + area.height() * i / 2.0;
    p.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
  }

  p.setPen(QColor(200, 200, 200));
  QFont font = p.font();
  font.setPointSize(8);
  p.setFont(font);
  if (mode_ == Mode::Score) {
    p.drawText(QRectF(0, area.top() - 6, 26, 12), Qt::AlignRight, QStringLiteral("30"));
    p.drawText(QRectF(0, area.center().y() - 6, 26, 12), Qt::AlignRight, QStringLiteral("0"));
    p.drawText(QRectF(0, area.bottom() - 6, 26, 12), Qt::AlignRight, QStringLiteral("-30"));
  } else {
    p.drawText(QRectF(0, area.top() - 6, 26, 12), Qt::AlignRight, QStringLiteral("100"));
    p.drawText(QRectF(0, area.center().y() - 6, 26, 12), Qt::AlignRight, QStringLiteral("50"));
    p.drawText(QRectF(0, area.bottom() - 6, 26, 12), Qt::AlignRight, QStringLiteral("0"));
  }

  const int count = std::max(moveCount_, 1);
  const double stepX = count > 0 ? area.width() / std::max(1, count - 1) : 0.0;

  const auto drawSeries = [&](const std::vector<double>& values, double from, double to,
                              const QColor& colour) {
    QPainterPath path;
    bool started = false;
    for (int i = 0; i < static_cast<int>(values.size()); ++i) {
      const double value = std::clamp(values[static_cast<std::size_t>(i)], from, to);
      const double x = area.left() + stepX * i;
      const double y = area.bottom() - area.height() * (value - from) / (to - from);
      if (!started) {
        path.moveTo(x, y);
        started = true;
      } else {
        path.lineTo(x, y);
      }
    }
    if (started) {
      p.setPen(QPen(colour, 1.6));
      p.drawPath(path);
    }
  };

  if (mode_ == Mode::Winrate || mode_ == Mode::Both) {
    drawSeries(series_, 0.0, 100.0, QColor(80, 200, 255));
  }
  if (mode_ == Mode::Score || mode_ == Mode::Both) {
    drawSeries(scores_, -30.0, 30.0, QColor(255, 170, 70));
  }

  if (showHoverInfo_ && hoverIndex_ >= 0 &&
      hoverIndex_ < static_cast<int>(series_.size())) {
    const double x = area.left() + stepX * hoverIndex_;
    p.setPen(QPen(QColor(220, 220, 220, 160), 1, Qt::DashLine));
    p.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
    QString info = QStringLiteral("#%1  %2%")
                       .arg(hoverIndex_)
                       .arg(series_[static_cast<std::size_t>(hoverIndex_)], 0, 'f', 1);
    if (mode_ != Mode::Winrate && hoverIndex_ < static_cast<int>(scores_.size())) {
      info += QStringLiteral("   %1").arg(scores_[static_cast<std::size_t>(hoverIndex_)], 0, 'f',
                                          1);
    }
    p.setPen(QColor(240, 240, 240));
    p.drawText(QRectF(area.left(), area.top(), area.width(), 14), Qt::AlignLeft, info);
  }

  p.setPen(QColor(160, 160, 160));
  const char* label = mode_ == Mode::Score ? "score lead (black)"
                      : mode_ == Mode::Both ? "winrate / score (black)"
                                            : "winrate (black)";
  p.drawText(QRectF(area.left(), area.bottom() + 2, area.width(), 16), Qt::AlignLeft,
             Lang::instance().t(QString::fromLatin1(label)));
}

}  // namespace lizzie::ui