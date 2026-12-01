#include "ui/board_renderer.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <cmath>

#include "ui/theme.h"

namespace lizzie::ui {


BoardRenderer::BoardRenderer(QWidget* parent) : QWidget(parent) {
  setMinimumSize(420, 460);
  setFocusPolicy(Qt::StrongFocus);
  setMouseTracking(true);
}

void BoardRenderer::setBoard(Board* board) {
  board_ = board;
  update();
}

void BoardRenderer::setShowCoordinates(bool show) {
  showCoordinates_ = show;
  update();
}

void BoardRenderer::computeMetrics() {
  const int side = std::min(width(), height());
  const int x0 = (width() - side) / 2;
  const int y0 = (height() - side) / 2;
  boardRect_ = QRect(x0, y0, side, side);

  if (!board_) return;
  const int n = std::max(board_->width(), board_->height());
  margin_ = static_cast<int>(side * 0.06);
  const int gridSide = side - 2 * margin_;
  cell_ = n > 1 ? static_cast<double>(gridSide) / (n - 1) : gridSide;
}

QPointF BoardRenderer::pointFromCoord(int x, int y) const {
  return QPointF(boardRect_.x() + margin_ + cell_ * x, boardRect_.y() + margin_ + cell_ * y);
}

std::optional<QPoint> BoardRenderer::coordFromPoint(const QPointF& p) const {
  if (!board_ || cell_ <= 0.0) return std::nullopt;
  const double fx = (p.x() - boardRect_.x() - margin_) / cell_;
  const double fy = (p.y() - boardRect_.y() - margin_) / cell_;
  const int x = static_cast<int>(std::lround(fx));
  const int y = static_cast<int>(std::lround(fy));
  if (!board_->isValid(x, y)) return std::nullopt;
  if (std::abs(fx - x) > 0.55 || std::abs(fy - y) > 0.55) return std::nullopt;
  return QPoint(x, y);
}

void BoardRenderer::paintEvent(QPaintEvent*) {
  computeMetrics();
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setRenderHint(QPainter::SmoothPixmapTransform, true);
  p.setRenderHint(QPainter::TextAntialiasing, true);

  const Theme& theme = Theme::instance();
  if (!theme.backgroundImage.isNull()) {
    p.drawImage(rect(), theme.backgroundImage);
  } else {
    p.fillRect(rect(), QColor(40, 40, 40));
  }

  drawBoard(p);
  drawGrid(p);
  drawStarPoints(p);
  drawCoordinates(p);
  drawStones(p);
  drawLastMove(p);
  drawHover(p);
  drawStatus(p);
}

void BoardRenderer::drawBoard(QPainter& p) {
  const Theme& theme = Theme::instance();
  if (!theme.usePureBoard && !theme.boardImage.isNull()) {
    p.drawImage(boardRect_, theme.boardImage);
  } else {
    p.fillRect(boardRect_, theme.pureBoardColor);
  }
}

void BoardRenderer::drawGrid(QPainter& p) {
  if (!board_) return;
  const int n = board_->width();
  const int m = board_->height();
  const QPointF topLeft = pointFromCoord(0, 0);
  const QPointF bottomRight = pointFromCoord(n - 1, m - 1);

  QPen thin(QColor(30, 30, 30, 200));
  thin.setWidthF(1.0);
  QPen thick(QColor(20, 20, 20));
  thick.setWidthF(1.8);

  for (int i = 0; i < n; ++i) {
    p.setPen((i == 0 || i == n - 1) ? thick : thin);
    p.drawLine(QPointF(pointFromCoord(i, 0).x(), topLeft.y()),
               QPointF(pointFromCoord(i, 0).x(), bottomRight.y()));
  }
  for (int j = 0; j < m; ++j) {
    p.setPen((j == 0 || j == m - 1) ? thick : thin);
    p.drawLine(QPointF(topLeft.x(), pointFromCoord(0, j).y()),
               QPointF(bottomRight.x(), pointFromCoord(0, j).y()));
  }
}

void BoardRenderer::drawStarPoints(QPainter& p) {
  if (!board_) return;
  const int w = board_->width();
  const int h = board_->height();
  // Java: STARPOINT_DIAMETER = 0.015 of the board pixel size.
  const double radius = std::max(1.5, 0.0075 * std::min(width(), height()));

  int edge = -1;
  int distance = 0;
  bool center = false;
  if (w == 19 && h == 19) {
    edge = 3;
    distance = 6;
  } else if (w == 15 && h == 15) {
    edge = 3;
    distance = 8;
  } else if (w == 13 && h == 13) {
    edge = 3;
    distance = 6;
  } else if (w == 11 && h == 11) {
    edge = 3;
    distance = 5;
  } else if (w == 9 && h == 9) {
    edge = 2;
    distance = 4;
  } else if (w == 7 && h == 7) {
    edge = 2;
    distance = 2;
  } else if (w == 5 && h == 5) {
    edge = 0;
    distance = 2;
  } else {
    return;
  }
  center = (w % 2 == 1) && (h % 2 == 1);

  p.setPen(Qt::NoPen);
  p.setBrush(QColor(20, 20, 20));
  const int count = distance > 0 ? 3 : 2;
  for (int i = 0; i < count; ++i) {
    for (int j = 0; j < count; ++j) {
      const int x = edge + distance * i;
      const int y = edge + distance * j;
      if (x < w && y < h) p.drawEllipse(pointFromCoord(x, y), radius, radius);
    }
  }
  if (center) {
    p.drawEllipse(pointFromCoord(w / 2, h / 2), radius, radius);
  }
}

void BoardRenderer::drawCoordinates(QPainter& p) {
  if (!board_ || !showCoordinates_) return;
  const int n = board_->width();
  const int m = board_->height();
  QFont font = p.font();
  font.setPointSizeF(std::max(7.0, margin_ * 0.42));
  p.setFont(font);
  p.setPen(QColor(30, 30, 30, 220));

  const double band = margin_;
  const double topBandY = boardRect_.y() + band * 0.05;
  const double bottomBandY = boardRect_.y() + boardRect_.height() - band * 0.55;
  const double leftBandX = boardRect_.x() + band * 0.03;
  const double rightBandX = boardRect_.x() + boardRect_.width() - band * 0.52;

  for (int i = 0; i < n; ++i) {
    const QString letter = QString(QChar('A' + i + (i >= 8 ? 1 : 0)));
    const QPointF t = pointFromCoord(i, 0);
    p.drawText(QRectF(t.x() - cell_ / 2, topBandY, cell_, band * 0.5), Qt::AlignCenter, letter);
    p.drawText(QRectF(t.x() - cell_ / 2, bottomBandY, cell_, band * 0.5), Qt::AlignCenter, letter);
  }
  for (int j = 0; j < m; ++j) {
    const QString number = QString::number(m - j);
    const QPointF t = pointFromCoord(0, j);
    p.drawText(QRectF(leftBandX, t.y() - cell_ / 2, band * 0.5, cell_), Qt::AlignCenter, number);
    p.drawText(QRectF(rightBandX, t.y() - cell_ / 2, band * 0.5, cell_), Qt::AlignCenter, number);
  }
}

void BoardRenderer::drawStones(QPainter& p) {
  if (!board_) return;
  const Theme& theme = Theme::instance();
  const double radius = cell_ * 0.48;
  for (int y = 0; y < board_->height(); ++y) {
    for (int x = 0; x < board_->width(); ++x) {
      const Stone s = board_->at(x, y);
      if (s == Stone::Empty) continue;
      const QPointF c = pointFromCoord(x, y);

      // soft shadow
      p.setPen(Qt::NoPen);
      p.setBrush(QColor(0, 0, 0, 60));
      p.drawEllipse(c + QPointF(radius * 0.12, radius * 0.16), radius, radius);

      const QImage& img = (s == Stone::Black) ? theme.blackStoneImage : theme.whiteStoneImage;
      const QRectF target(c.x() - radius, c.y() - radius, radius * 2, radius * 2);
      if (!theme.usePureStone && !img.isNull()) {
        p.drawImage(target, img);
      } else {
        p.setBrush(s == Stone::Black ? QColor(20, 20, 20) : QColor(245, 245, 245));
        p.setPen(QPen(QColor(0, 0, 0, 120), 1));
        p.drawEllipse(c, radius, radius);
      }
    }
  }
}

void BoardRenderer::drawLastMove(QPainter& p) {
  if (!board_) return;
  const BoardData& d = board_->data();
  if (!d.hasLastMove()) return;
  const QPointF c = pointFromCoord(d.lastX, d.lastY);
  const double radius = std::max(2.0, cell_ * 0.16);
  p.setPen(Qt::NoPen);
  p.setBrush(d.lastColor == Stone::Black ? QColor(255, 255, 255, 220) : QColor(20, 20, 20, 220));
  p.drawEllipse(c, radius, radius);
}

void BoardRenderer::drawHover(QPainter& p) {
  if (!board_ || !hover_) return;
  if (board_->at(hover_->x(), hover_->y()) != Stone::Empty) return;
  const QPointF c = pointFromCoord(hover_->x(), hover_->y());
  const double radius = cell_ * 0.48;
  const bool black = board_->blacksTurn();
  p.setPen(Qt::NoPen);
  p.setBrush(black ? QColor(0, 0, 0, 70) : QColor(255, 255, 255, 90));
  p.drawEllipse(c, radius, radius);
}

void BoardRenderer::drawStatus(QPainter& p) {
  if (!board_) return;
  QFont font = p.font();
  font.setPointSizeF(std::max(8.0, cell_ * 0.28));
  p.setFont(font);
  p.setPen(QPen(QColor(20, 20, 20, 220)));

  const QString text =
      QStringLiteral("#%1  %2 to play   (P pass, U undo, R reset)")
          .arg(board_->moveNumber())
          .arg(board_->blacksTurn() ? QStringLiteral("Black") : QStringLiteral("White"));

  const double top = boardRect_.y() + boardRect_.height() + 4.0;
  if (top + 24.0 > height()) return;  // no room outside the board
  p.drawText(QRectF(0, top, width(), 24.0), Qt::AlignCenter, text);
}

void BoardRenderer::mouseMoveEvent(QMouseEvent* event) {
  const auto coord = coordFromPoint(event->position());
  if (coord != hover_) {
    hover_ = coord;
    update();
  }
  QWidget::mouseMoveEvent(event);
}

void BoardRenderer::mouseReleaseEvent(QMouseEvent* event) {
  if (event->button() != Qt::LeftButton || !board_) {
    QWidget::mouseReleaseEvent(event);
    return;
  }
  const auto coord = coordFromPoint(event->position());
  if (!coord) return;
  if (board_->at(coord->x(), coord->y()) != Stone::Empty) return;
  const Stone color = board_->blacksTurn() ? Stone::Black : Stone::White;
  if (board_->place(coord->x(), coord->y(), color)) {
    emit movePlayed(coord->x(), coord->y(), color);
    update();
  }
}

void BoardRenderer::leaveEvent(QEvent* event) {
  hover_.reset();
  update();
  QWidget::leaveEvent(event);
}

void BoardRenderer::keyPressEvent(QKeyEvent* event) {
  if (!board_) return;
  switch (event->key()) {
    case Qt::Key_P:
      board_->pass(board_->blacksTurn() ? Stone::Black : Stone::White);
      update();
      break;
    case Qt::Key_U:
      board_->undo();
      update();
      break;
    case Qt::Key_R:
      board_->clear();
      update();
      break;
    default:
      QWidget::keyPressEvent(event);
  }
}

}  // namespace lizzie::ui
