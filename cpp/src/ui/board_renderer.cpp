#include "ui/board_renderer.h"

#include <QContextMenuEvent>
#include <QWheelEvent>

#include <algorithm>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QSettings>
#include <QPainterPath>
#include <cmath>

#include "ui/theme.h"
#include "ui/lang.h"
#include "util/coordinate.h"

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
  const int side = static_cast<int>(std::min(width(), height()) * zoom_);
  const int x0 = (width() - side) / 2;
  const int y0 = (height() - side) / 2;
  boardRect_ = QRect(x0, y0, side, side);

  if (!board_) return;
  columns_ = board_->width();
  rows_ = board_->height();
  const int n = std::max(board_->width(), board_->height());
  margin_ = static_cast<int>(side * marginFactor_);
  const int gridSide = side - 2 * margin_;
  cell_ = n > 1 ? static_cast<double>(gridSide) / (n - 1) : gridSide;
}

QPointF BoardRenderer::pointFromCoord(int x, int y) const {
  const int drawX = flipped_ ? columns_ - 1 - x : x;
  const int drawY = flipped_ ? rows_ - 1 - y : y;
  return QPointF(boardRect_.x() + margin_ + cell_ * drawX,
                 boardRect_.y() + margin_ + cell_ * drawY);
}

std::optional<QPoint> BoardRenderer::coordFromPoint(const QPointF& p) const {
  if (!board_ || cell_ <= 0.0) return std::nullopt;
  const double fx = (p.x() - boardRect_.x() - margin_) / cell_;
  const double fy = (p.y() - boardRect_.y() - margin_) / cell_;
  int x = static_cast<int>(std::lround(fx));
  int y = static_cast<int>(std::lround(fy));
  if (!board_->isValid(x, y)) return std::nullopt;
  if (std::abs(fx - x) > 0.55 || std::abs(fy - y) > 0.55) return std::nullopt;
  if (flipped_) {
    x = board_->width() - 1 - x;
    y = board_->height() - 1 - y;
  }
  return QPoint(x, y);
}

void BoardRenderer::paintEvent(QPaintEvent*) {
  computeMetrics();
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);
  p.setRenderHint(QPainter::SmoothPixmapTransform, true);
  p.setRenderHint(QPainter::TextAntialiasing, true);

  // White canvas around the goban (the original light look).
  p.fillRect(rect(), QColor(255, 255, 255));

  drawBoard(p);
  drawGrid(p);
  drawStarPoints(p);
  drawCoordinates(p);
  drawStones(p);
  drawOwnershipHeatmap(p);
  drawTerritory(p);
  drawLastMove(p);
  drawSuggestions(p);
  drawHint(p);
  drawPv(p);
  drawMarkups(p);
  drawHover(p);
  if (capturing_ && captureStart_ != captureEnd_) {
    const QRect region = QRect(captureStart_, captureEnd_).normalized();
    p.setPen(QPen(QColor(0, 180, 255), 1.5, Qt::DashLine));
    p.setBrush(QColor(0, 180, 255, 40));
    p.drawRect(region);
  }
  if (passMove_) {
    QFont font = p.font();
    font.setPointSizeF(std::max(10.0, cell_ * 0.55 * fontScale_));
    font.setBold(true);
    p.setFont(font);
    p.setPen(QColor(200, 40, 40, 230));
    p.drawText(rect(), Qt::AlignCenter, QStringLiteral("PASS"));
  }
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

void BoardRenderer::startPvReplay() {
  if (analysis_.moves.empty()) return;
  const MoveInfo* chosen = &analysis_.moves.front();
  if (pvIndex_ >= 0 && pvIndex_ < static_cast<int>(analysis_.moves.size())) {
    chosen = &analysis_.moves[static_cast<std::size_t>(pvIndex_)];
  } else if (hover_) {
    int hoverIndex = -1;
    for (std::size_t i = 0; i < analysis_.moves.size(); ++i) {
      const auto point = lizzie::gtpToPoint(analysis_.moves[i].move, board_->width(),
                                            board_->height());
      if (point && point->x() == hover_->x() && point->y() == hover_->y()) {
        hoverIndex = static_cast<int>(i);
        break;
      }
    }
    if (hoverIndex >= 0 && (!pvHoverFreeze_ || pvHoverIndex_ < 0)) {
      pvHoverIndex_ = hoverIndex;
    }
    const int index = pvHoverFreeze_ ? pvHoverIndex_ : hoverIndex;
    if (index >= 0 && index < static_cast<int>(analysis_.moves.size())) {
      chosen = &analysis_.moves[static_cast<std::size_t>(index)];
    }
  }
  if (chosen->pv.empty()) return;
  if (!pvReplayTimer_) {
    pvReplayTimer_ = new QTimer(this);
    pvReplayTimer_->setSingleShot(false);
    connect(pvReplayTimer_, &QTimer::timeout, this, [this]() {
      if (!pvReplaying_) return;
      ++pvReplayCount_;
      if (pvReplayCount_ > static_cast<int>(analysis_.moves.empty()
                                                ? 0
                                                : analysis_.moves.front().pv.size())) {
        stopPvReplay();
      }
      update();
    });
  }
  const int interval = QSettings().value(QStringLiteral("view/replayInterval"), 500).toInt();
  pvReplayTimer_->start(std::max(100, interval));
  pvReplayCount_ = 1;
  pvReplaying_ = true;
  update();
}

void BoardRenderer::stopPvReplay() {
  pvReplaying_ = false;
  pvReplayCount_ = 0;
  if (pvReplayTimer_) pvReplayTimer_->stop();
  update();
}

void BoardRenderer::setShowPvVisits(bool show, int minimumVisits) {
  showPvVisits_ = show;
  pvVisitsMin_ = minimumVisits;
  update();
}

void BoardRenderer::setPvCandidateIndex(int index) {
  pvIndex_ = index;
  update();
}

void BoardRenderer::setShowSuggestions(bool show) {
  showSuggestions_ = show;
  update();
}

void BoardRenderer::setCoordinateStyle(CoordinateStyle style) {
  coordinateStyle_ = style;
  update();
}

namespace {
QString columnLabel(int column, BoardRenderer::CoordinateStyle style) {
  const bool numeric =
      style == BoardRenderer::CoordinateStyle::NumberFromTop ||
      style == BoardRenderer::CoordinateStyle::NumberFromBottom;
  if (numeric) return QString::number(column + 1);
  const bool withI = style == BoardRenderer::CoordinateStyle::WithI ||
                     style == BoardRenderer::CoordinateStyle::Fox;
  const int index = withI ? column : column + (column >= 8 ? 1 : 0);
  return QString(QChar('A' + index));
}
}  // namespace

void BoardRenderer::drawCoordinates(QPainter& p) {
  if (!board_ || !showCoordinates_) return;
  const int n = board_->width();
  const int m = board_->height();
  QFont font = p.font();
  font.setPointSizeF(std::max(6.0, cell_ * 0.12 * fontScale_));
  if (!Theme::instance().fontName.isEmpty()) font.setFamily(Theme::instance().fontName);
  p.setFont(font);
  p.setPen(QColor(30, 30, 30, 220));

  const double band = margin_;
  const double topBandY = boardRect_.y() + band * 0.02;
  const double bottomBandY = boardRect_.y() + boardRect_.height() - band * 0.52;
  const double leftBandX = boardRect_.x() - band * 0.02;
  const double rightBandX = boardRect_.x() + boardRect_.width() - band * 0.48;

  for (int i = 0; i < n; ++i) {
    const int column = flipX() ? n - 1 - i : i;
    const QString letter = columnLabel(column, coordinateStyle_);
    const QPointF t = pointFromCoord(column, 0);
    p.drawText(QRectF(t.x() - cell_ / 2, topBandY, cell_, band * 0.48), Qt::AlignCenter,
               letter);
    p.drawText(QRectF(t.x() - cell_ / 2, bottomBandY, cell_, band * 0.48), Qt::AlignCenter,
               letter);
  }
  for (int j = 0; j < m; ++j) {
    const int row = flipY() ? m - 1 - j : j;
    const bool rowFromTop = coordinateStyle_ == CoordinateStyle::Fox ||
                            coordinateStyle_ == CoordinateStyle::NumberFromTop;
    const QString number = QString::number(rowFromTop ? row + 1 : m - row);
    const QPointF t = pointFromCoord(0, row);
    p.drawText(QRectF(leftBandX, t.y() - cell_ / 2, band * 0.48, cell_), Qt::AlignRight,
               number);
    p.drawText(QRectF(rightBandX, t.y() - cell_ / 2, band * 0.48, cell_), Qt::AlignLeft,
               number);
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
      if (theme.showStoneShadow) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 60));
        p.drawEllipse(c + QPointF(radius * 0.12, radius * 0.16), radius, radius);
      }

      const QImage& img = (s == Stone::Black) ? theme.blackStoneImage : theme.whiteStoneImage;
      const QRectF target(c.x() - radius, c.y() - radius, radius * 2, radius * 2);
      if (!theme.usePureStone && !img.isNull()) {
        p.drawImage(target, img);
      } else {
        // Pure-stone fallback with a simple radial highlight.
        QRadialGradient gradient(c - QPointF(radius * 0.3, radius * 0.3), radius * 1.1);
        if (s == Stone::Black) {
          gradient.setColorAt(0.0, QColor(90, 90, 90));
          gradient.setColorAt(0.5, QColor(35, 35, 35));
          gradient.setColorAt(1.0, QColor(10, 10, 10));
        } else {
          gradient.setColorAt(0.0, QColor(255, 255, 255));
          gradient.setColorAt(0.6, QColor(238, 238, 238));
          gradient.setColorAt(1.0, QColor(200, 200, 200));
        }
        p.setBrush(gradient);
        p.setPen(QPen(QColor(0, 0, 0, 110), 1));
        p.drawEllipse(c, radius, radius);
      }

      if (showMoveRanks_) {
        const auto rank = moveRanks_.find({x, y});
        if (rank != moveRanks_.end()) {
          QFont font = p.font();
          font.setPointSizeF(std::max(6.0, cell_ * 0.24));
          font.setBold(true);
          p.setFont(font);
          const QRectF badge(c.x() + radius * 0.15, c.y() - radius * 1.55, cell_ * 0.55,
                             cell_ * 0.55);
          p.setPen(Qt::NoPen);
          p.setBrush(rank->second.second);
          p.drawRoundedRect(badge, 3, 3);
          p.setPen(Qt::white);
          p.drawText(badge, Qt::AlignCenter, rank->second.first);
        }
      }

      if (showMoveNumbers_) {
        const auto it = moveNumbers_.find({x, y});
        if (it != moveNumbers_.end()) {
          QFont font = p.font();
          font.setPointSizeF(std::max(6.0, cell_ * 0.3));
          font.setBold(true);
          p.setFont(font);
          p.setPen(s == Stone::Black ? QColor(240, 240, 240) : QColor(20, 20, 20));
          p.drawText(QRectF(c.x() - radius, c.y() - radius, radius * 2, radius * 2),
                     Qt::AlignCenter, QString::number(it->second));
        }
      }
    }
  }
}

void BoardRenderer::setAnalysis(const AnalysisInfo& info) {
  analysis_ = info;
  update();
}

void BoardRenderer::clearAnalysis() {
  analysis_ = AnalysisInfo{};
  update();
}



void BoardRenderer::startCapture() {
  capturing_ = true;
  captureStart_ = QPoint();
  captureEnd_ = QPoint();
  setCursor(Qt::CrossCursor);
  update();
}

void BoardRenderer::cancelCapture() {
  capturing_ = false;
  setCursor(Qt::ArrowCursor);
  update();
}

void BoardRenderer::mousePressEvent(QMouseEvent* event) {
  if (capturing_ && event->button() == Qt::LeftButton) {
  if (editing_ && event->button() == Qt::LeftButton && board_) {
    const auto coord = coordFromPoint(event->position());
    if (coord && board_->at(coord->x(), coord->y()) != Stone::Empty) {
      dragSource_ = coord;
      dragColor_ = board_->at(coord->x(), coord->y());
      return;
    }
  }
    captureStart_ = event->pos();
    captureEnd_ = captureStart_;
    update();
    return;
  }
  QWidget::mousePressEvent(event);
}

void BoardRenderer::setEditMode(bool enabled, Stone color) {
  editing_ = enabled;
  editColor_ = color;
  setCursor(enabled ? Qt::CrossCursor : Qt::ArrowCursor);
  update();
}

void BoardRenderer::setShowPv(bool show) {
  showPv_ = show;
  update();
}

void BoardRenderer::drawPv(QPainter& p) {
  if (!showPv_ || analysis_.moves.empty() || !board_) return;
  // A pinned candidate (1-9) or the hovered candidate shows its variation.
  const MoveInfo* chosen = &analysis_.moves.front();
  if (pvIndex_ >= 0 && pvIndex_ < static_cast<int>(analysis_.moves.size())) {
    chosen = &analysis_.moves[static_cast<std::size_t>(pvIndex_)];
  } else if (hover_) {
    int hoverIndex = -1;
    for (std::size_t i = 0; i < analysis_.moves.size(); ++i) {
      const auto point = lizzie::gtpToPoint(analysis_.moves[i].move, board_->width(),
                                            board_->height());
      if (point && point->x() == hover_->x() && point->y() == hover_->y()) {
        hoverIndex = static_cast<int>(i);
        break;
      }
    }
    if (hoverIndex >= 0 && (!pvHoverFreeze_ || pvHoverIndex_ < 0)) {
      pvHoverIndex_ = hoverIndex;
    }
    const int index = pvHoverFreeze_ ? pvHoverIndex_ : hoverIndex;
    if (index >= 0 && index < static_cast<int>(analysis_.moves.size())) {
      chosen = &analysis_.moves[static_cast<std::size_t>(index)];
    }
  }
  const std::vector<QString>& pv = chosen->pv;
  if (pv.empty()) return;

  struct Ghost {
    int x = 0;
    int y = 0;
    Stone color = Stone::Empty;
    QString label;
  };
  const bool removeDead = removeDeadInPv_ && board_;
  Board simulated;
  if (removeDead) simulated = *board_;
  std::vector<Ghost> ghosts;
  std::vector<std::pair<int, int>> placed;
  Stone color = board_->blacksTurn() ? Stone::Black : Stone::White;
  const std::size_t limit = pvReplaying_
                                ? static_cast<std::size_t>(std::max(0, pvReplayCount_))
                                : std::size_t{6};
  for (std::size_t i = 0; i < pv.size() && i < limit; ++i) {
    const auto point = lizzie::gtpToPoint(pv[i], board_->width(), board_->height());
    if (!point) break;
    bool occupied = board_->at(point->x(), point->y()) != Stone::Empty;
    for (const auto& previous : placed) {
      if (previous.first == point->x() && previous.second == point->y()) occupied = true;
    }
    if (!occupied) {
      placed.push_back({point->x(), point->y()});
      if (removeDead) simulated.place(point->x(), point->y(), color);
      QString label = QString::number(static_cast<int>(i) + 1);
      if (showPvVisits_ && i < chosen->pvVisits.size() &&
          chosen->pvVisits[i] >= pvVisitsMin_) {
        label = QString::number(chosen->pvVisits[i]);
      }
      ghosts.push_back({point->x(), point->y(), color, label});
    }
    color = color == Stone::Black ? Stone::White : Stone::Black;
  }

  const double radius = cell_ * 0.42;
  QFont font = p.font();
  font.setPointSizeF(std::max(6.0, cell_ * 0.26));
  p.setFont(font);
  for (const Ghost& ghost : ghosts) {
    if (removeDead && simulated.at(ghost.x, ghost.y) != ghost.color) continue;
    const QPointF c = pointFromCoord(ghost.x, ghost.y);
    p.setPen(Qt::NoPen);
    p.setBrush(ghost.color == Stone::Black ? QColor(20, 20, 20, 120)
                                           : QColor(250, 250, 250, 140));
    p.drawEllipse(c, radius, radius);
    p.setPen(ghost.color == Stone::Black ? QColor(255, 255, 255) : QColor(20, 20, 20));
    p.drawText(QRectF(c.x() - radius, c.y() - radius, radius * 2, radius * 2),
               Qt::AlignCenter, ghost.label);
  }
}
void BoardRenderer::setShowPlayerNames(bool show) {
  showPlayerNames_ = show;
  update();
}

void BoardRenderer::setPlayerNames(const QString& black, const QString& white) {
  playerBlack_ = black;
  playerWhite_ = white;
  update();
}

void BoardRenderer::drawPlayerNames(QPainter& p) {
  if (!showPlayerNames_ || !board_) return;
  QFont font = p.font();
  font.setPointSizeF(std::max(7.0, cell_ * 0.28 * fontScale_));
  p.setFont(font);
  p.setPen(QColor(30, 30, 30, 220));
  const double y = boardRect_.y() + boardRect_.height() - margin_ * 0.55;
  const QString black = playerBlack_.isEmpty() ? QStringLiteral("Black") : playerBlack_;
  const QString white = playerWhite_.isEmpty() ? QStringLiteral("White") : playerWhite_;
  p.drawText(QRectF(boardRect_.x(), y, boardRect_.width() / 2, margin_ * 0.5),
             Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("B: ") + black);
  p.drawText(QRectF(boardRect_.x() + boardRect_.width() / 2, y, boardRect_.width() / 2,
                    margin_ * 0.5),
             Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("W: ") + white);
}

void BoardRenderer::setPassMove(bool pass) {
  passMove_ = pass;
  update();
}

void BoardRenderer::drawGhostStone(QPainter& p) {
  if (!board_ || !hover_ || editing_ || drawing_ || capturing_) return;
  if (board_->at(hover_->x(), hover_->y()) != Stone::Empty) {
    // Focus ring around the stone under the pointer.
    const QPointF c = pointFromCoord(hover_->x(), hover_->y());
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(255, 210, 60, 220), std::max(2.0, cell_ * 0.06)));
    p.drawEllipse(c, cell_ * 0.47, cell_ * 0.47);
    return;
  }
  const QPointF c = pointFromCoord(hover_->x(), hover_->y());
  const double radius = cell_ * 0.47;
  QColor color = board_->blacksTurn() ? QColor(20, 20, 20, 90) : QColor(250, 250, 250, 130);
  p.setPen(Qt::NoPen);
  p.setBrush(color);
  p.drawEllipse(c, radius, radius);
}

void BoardRenderer::setDrawMode(bool enabled) {
  drawing_ = enabled;
  strokeActive_ = false;
  setCursor(enabled ? Qt::CrossCursor : (editing_ ? Qt::CrossCursor : Qt::ArrowCursor));
  update();
}

void BoardRenderer::clearDrawings() {
  strokes_.clear();
  currentStroke_.clear();
  strokeActive_ = false;
  update();
}

void BoardRenderer::drawStrokes(QPainter& p) {
  if (strokes_.isEmpty() && currentStroke_.isEmpty()) return;
  QPen pen(QColor(220, 60, 60, 220));
  pen.setWidthF(std::max(2.0, cell_ * 0.09));
  pen.setCapStyle(Qt::RoundCap);
  p.setPen(pen);
  p.setBrush(Qt::NoBrush);
  for (const QPolygonF& stroke : strokes_) p.drawPolyline(stroke);
  if (!currentStroke_.isEmpty()) p.drawPolyline(currentStroke_);
}

void BoardRenderer::setMirrorX(bool mirror) {
  mirrorX_ = mirror;
  update();
}

void BoardRenderer::setMirrorY(bool mirror) {
  mirrorY_ = mirror;
  update();
}

void BoardRenderer::setFlipped(bool flipped) {
  flipped_ = flipped;
  update();
}

void BoardRenderer::setShowMoveRanks(bool show) {
  showMoveRanks_ = show;
  update();
}

void BoardRenderer::setMoveRanks(
    const std::map<std::pair<int, int>, std::pair<QString, QColor>>& ranks) {
  moveRanks_ = ranks;
  update();
}

void BoardRenderer::setShowMoveNumbers(bool show) {
  showMoveNumbers_ = show;
  update();
}

void BoardRenderer::setMoveNumbers(const std::map<std::pair<int, int>, int>& numbers) {
  moveNumbers_ = numbers;
  update();
}

void BoardRenderer::setHintMode(HintMode mode) {
  hintMode_ = mode;
  update();
}

void BoardRenderer::setHint(const std::optional<QPoint>& point) {
  hint_ = point;
  update();
}

void BoardRenderer::drawHint(QPainter& p) {
  if (hintMode_ == HintMode::Off) return;
  if (!hint_ || !board_) return;
  if (!board_->isValid(hint_->x(), hint_->y())) return;
  const QPointF c = pointFromCoord(hint_->x(), hint_->y());
  const double radius = cell_ * 0.5;
  QPen pen(QColor(40, 120, 255, 235));
  pen.setWidthF(std::max(2.0, cell_ * 0.08));
  p.setPen(pen);
  p.setBrush(Qt::NoBrush);
  p.drawEllipse(c, radius, radius);
  QFont font = p.font();
  font.setPointSizeF(std::max(8.0, cell_ * 0.3));
  font.setBold(true);
  p.setFont(font);
  p.setPen(QColor(40, 120, 255));
  p.drawText(QRectF(c.x() - radius, c.y() - radius, radius * 2, radius * 2), Qt::AlignCenter,
             QStringLiteral("H"));
}

void BoardRenderer::setShowOwnershipHeatmap(bool show) {
  showOwnershipHeatmap_ = show;
  update();
}

void BoardRenderer::drawOwnershipHeatmap(QPainter& p) {
  if (!showOwnershipHeatmap_ || analysis_.ownership.empty() || !board_) return;
  const double side = cell_ * 0.92;
  p.setPen(Qt::NoPen);
  for (int y = 0; y < board_->height(); ++y) {
    for (int x = 0; x < board_->width(); ++x) {
      const std::size_t index = static_cast<std::size_t>(board_->index(x, y));
      if (index >= analysis_.ownership.size()) continue;
      const double value = analysis_.ownership[index];
      const int alpha = static_cast<int>(std::min(120.0, std::abs(value) * 120.0));
      if (alpha <= 2) continue;
      const QColor colour = value >= 0.0 ? QColor(20, 20, 20, alpha) : QColor(255, 255, 255, alpha);
      const QPointF c = pointFromCoord(x, y);
      p.setBrush(colour);
      p.drawRect(QRectF(c.x() - side / 2, c.y() - side / 2, side, side));
    }
  }
}

void BoardRenderer::setTerritory(const std::vector<Stone>& territory) {
  territory_ = territory;
  update();
}

void BoardRenderer::clearTerritory() {
  territory_.clear();
  update();
}

void BoardRenderer::drawTerritory(QPainter& p) {
  if (territory_.empty() || !board_) return;
  const double side = cell_ * 0.24;
  p.setPen(Qt::NoPen);
  for (int y = 0; y < board_->height(); ++y) {
    for (int x = 0; x < board_->width(); ++x) {
      const std::size_t index = static_cast<std::size_t>(board_->index(x, y));
      if (index >= territory_.size()) continue;
      const Stone owner = territory_[index];
      if (owner == Stone::Empty) continue;
      const QPointF c = pointFromCoord(x, y);
      p.setBrush(owner == Stone::Black ? QColor(20, 20, 20, 170) : QColor(250, 250, 250, 190));
      p.drawRect(QRectF(c.x() - side / 2, c.y() - side / 2, side, side));
    }
  }
}

void BoardRenderer::setShowSuggestionsFor(Stone color, bool show) {
  if (color == Stone::Black) {
    showBlackSuggestions_ = show;
  } else if (color == Stone::White) {
    showWhiteSuggestions_ = show;
  }
  update();
}

void BoardRenderer::drawSuggestions(QPainter& p) {
  if (!showSuggestions_) return;
  if (!board_ || analysis_.moves.empty()) return;
  if (board_->blacksTurn() && !showBlackSuggestions_) return;
  if (!board_->blacksTurn() && !showWhiteSuggestions_) return;

  QFont font = p.font();
  font.setPointSizeF(std::max(6.5, cell_ * 0.17 * fontScale_));
  font.setBold(true);
  if (!Theme::instance().fontName.isEmpty()) font.setFamily(Theme::instance().fontName);

  const int shown = std::min<int>(suggestionLimit_, static_cast<int>(analysis_.moves.size()));
  for (int i = shown - 1; i >= 0; --i) {
    const MoveInfo& m = analysis_.moves[static_cast<std::size_t>(i)];
    const auto coord = lizzie::gtpToPoint(m.move, board_->width(), board_->height());
    if (!coord) continue;
    if (board_->at(coord->x(), coord->y()) != Stone::Empty) continue;

    const QPointF c = pointFromCoord(coord->x(), coord->y());
    const double radius = cell_ * (i == 0 ? 0.48 : 0.40);
    // Original look: the best move is a strong blue disc, alternatives fade out.
    const QColor fill = (i == 0) ? QColor(0, 110, 220, 240)
                                 : QColor(90, 170, 230, std::max(80, 200 - i * 24));
    p.setPen(QPen(QColor(255, 255, 255, 200), std::max(1.0, cell_ * 0.02)));
    p.setBrush(fill);
    p.drawEllipse(c, radius, radius);
    p.setPen(Qt::NoPen);

    // Winrate / visits / score lead, stacked inside the circle.
    p.setFont(font);
    p.setPen(QColor(255, 255, 255, 245));
    const QString winrate = QStringLiteral("%1%").arg(m.winrate * 100.0, 0, 'f', 2);
    const QString visits = QString::number(m.visits);
    const QString score = QStringLiteral("%1").arg(m.scoreMean, 0, 'f', 2);
    const double lineHeight = radius * 2.0 / 3.2;
    const double top = c.y() - radius;
    p.drawText(QRectF(c.x() - radius, top + lineHeight * 0.15, radius * 2, lineHeight),
               Qt::AlignCenter, winrate);
    p.drawText(QRectF(c.x() - radius, top + lineHeight * 1.15, radius * 2, lineHeight),
               Qt::AlignCenter, visits);
    p.drawText(QRectF(c.x() - radius, top + lineHeight * 2.15, radius * 2, lineHeight),
               Qt::AlignCenter, score);

    // Candidate number at the top-right corner of the circle.
    const double badgeRadius = std::max(6.0, cell_ * 0.13);
    const QPointF badge(c.x() + radius * 0.78, c.y() - radius * 0.78);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(240, 140, 0, 240));
    p.drawEllipse(badge, badgeRadius, badgeRadius);
    QFont badgeFont = font;
    badgeFont.setPointSizeF(std::max(6.0, cell_ * 0.15 * fontScale_));
    p.setFont(badgeFont);
    p.setPen(QColor(255, 255, 255));
    p.drawText(QRectF(badge.x() - badgeRadius, badge.y() - badgeRadius, badgeRadius * 2,
                      badgeRadius * 2),
               Qt::AlignCenter, QString::number(i + 1));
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

void BoardRenderer::setMarkupTool(MarkupTool tool) {
  markupTool_ = tool;
  update();
}

void BoardRenderer::addMarkupForTest(int x, int y, MarkupTool tool) {
  markups_[{x, y}] = tool;
  update();
}

void BoardRenderer::setMarkups(const MarkupMap& markups) {
  markups_ = markups;
  update();
}

void BoardRenderer::clearMarkups() {
  markups_.clear();
  update();
}

void BoardRenderer::drawMarkups(QPainter& p) {
  if (markups_.empty() || !board_) return;
  const double radius = cell_ * 0.34;
  QPen pen(QColor(230, 40, 40, 235));
  pen.setWidthF(std::max(1.5, cell_ * 0.06));
  p.setPen(pen);
  p.setBrush(Qt::NoBrush);
  for (const auto& [point, tool] : markups_) {
    if (!board_->isValid(point.first, point.second)) continue;
    const QPointF c = pointFromCoord(point.first, point.second);
    switch (tool) {
      case MarkupTool::Triangle: {
        QPainterPath path;
        path.moveTo(c + QPointF(0, -radius));
        path.lineTo(c + QPointF(radius * 0.92, radius * 0.72));
        path.lineTo(c + QPointF(-radius * 0.92, radius * 0.72));
        path.closeSubpath();
        p.drawPath(path);
        break;
      }
      case MarkupTool::Square:
        p.drawRect(QRectF(c.x() - radius, c.y() - radius, radius * 2, radius * 2));
        break;
      case MarkupTool::Cross:
        p.drawLine(c + QPointF(-radius, -radius), c + QPointF(radius, radius));
        p.drawLine(c + QPointF(-radius, radius), c + QPointF(radius, -radius));
        break;
      case MarkupTool::Circle:
        p.drawEllipse(c, radius, radius);
        break;
      case MarkupTool::None:
        break;
    }
  }
}

void BoardRenderer::setHoverForTest(int x, int y) {
  hover_ = QPoint(x, y);
  update();
}

void BoardRenderer::drawHover(QPainter& p) {
  if (!board_ || !hover_) return;
  const bool empty = board_->at(hover_->x(), hover_->y()) == Stone::Empty;
  const QPointF c = pointFromCoord(hover_->x(), hover_->y());
  if (empty) {
    const double radius = cell_ * 0.48;
    const bool black = board_->blacksTurn();
    p.setPen(Qt::NoPen);
    p.setBrush(black ? QColor(0, 0, 0, 70) : QColor(255, 255, 255, 90));
    p.drawEllipse(c, radius, radius);
  }

  // Predicted ownership of the hovered point (KataGo ownership, black positive).
  if (!analysis_.ownership.empty()) {
    const std::size_t index = static_cast<std::size_t>(board_->index(hover_->x(), hover_->y()));
    if (index < analysis_.ownership.size()) {
      const double value = analysis_.ownership[index];
      const double percent = (value + 1.0) * 50.0;
      const QString text = QStringLiteral("%1 %2%")
                               .arg(value >= 0.0 ? QStringLiteral("B") : QStringLiteral("W"))
                               .arg(percent, 0, 'f', 0);
      QFont font = p.font();
      font.setPointSizeF(std::max(7.0, cell_ * 0.26));
      p.setFont(font);
      const QRectF badge(c.x() - cell_ * 0.9, c.y() - cell_ * 1.7, cell_ * 1.8, cell_ * 0.55);
      p.setPen(Qt::NoPen);
      p.setBrush(QColor(0, 0, 0, 160));
      p.drawRoundedRect(badge, 3, 3);
      p.setPen(QColor(255, 255, 255));
      p.drawText(badge, Qt::AlignCenter, text);
    }
  }
}

void BoardRenderer::drawStatus(QPainter& p) {
  if (!board_) return;
  QFont font = p.font();
  font.setPointSizeF(std::max(8.0, cell_ * 0.28 * fontScale_));
  if (!Theme::instance().fontName.isEmpty()) font.setFamily(Theme::instance().fontName);
  p.setFont(font);
  p.setPen(QPen(QColor(20, 20, 20, 220)));

  const QString side = Lang::instance().t(board_->blacksTurn() ? QStringLiteral("Black side")
                                                              : QStringLiteral("White side"));
  QString text = Lang::instance().t(
                     QStringLiteral("#%1  %2 to play   (P pass, U undo, R reset)"))
                     .arg(board_->moveNumber())
                     .arg(side);
  if (!analysis_.moves.empty()) {
    const MoveInfo& best = analysis_.moves.front();
    text = Lang::instance().t(
               QStringLiteral("#%1  %2 to play   %3 %4  winrate %5%  visits %6"))
               .arg(board_->moveNumber())
               .arg(side)
               .arg(best.move)
               .arg(board_->blacksTurn() ? QStringLiteral("B") : QStringLiteral("W"))
               .arg(best.winrate * 100.0, 0, 'f', 2)
               .arg(best.visits);
  }

  const double top = boardRect_.y() + boardRect_.height() + 4.0;
  if (top + 24.0 > height()) return;  // no room outside the board
  p.drawText(QRectF(0, top, width(), 24.0), Qt::AlignCenter, text);
}

void BoardRenderer::mouseMoveEvent(QMouseEvent* event) {
  if (capturing_) {
    captureEnd_ = event->pos();
    update();
    return;
  }
  const auto coord = coordFromPoint(event->position());
  if (strokeActive_) {
    currentStroke_ << event->position();
    update();
    return;
  }

  // In edit mode dragging paints stones (left) or erases them (right).
  if (editing_ && board_ && coord && !dragSource_ &&
      (event->buttons() & (Qt::LeftButton | Qt::RightButton))) {
    const Stone stone = (event->buttons() & Qt::RightButton) ? Stone::Empty : editColor_;
    board_->setStone(coord->x(), coord->y(), stone);
    update();
  }
  if (coord != hover_) {
    hover_ = coord;
    emit hoverChanged(coord.value_or(QPoint(-1, -1)));
    update();
  }
  QWidget::mouseMoveEvent(event);
}

void BoardRenderer::mouseReleaseEvent(QMouseEvent* event) {
  if (capturing_ && event->button() == Qt::LeftButton) {
    captureEnd_ = event->pos();
    const QRect region = QRect(captureStart_, captureEnd_).normalized();
    capturing_ = false;
    setCursor(Qt::ArrowCursor);
    update();
    if (region.width() > 8 && region.height() > 8) emit capturedRegion(region);
    return;
  }
  if (event->button() != Qt::LeftButton || !board_) {
    QWidget::mouseReleaseEvent(event);
    return;
  }
  const auto coord = coordFromPoint(event->position());
  if (!coord) return;
  if (editing_) {
    if (dragSource_) {
      const QPoint source = *dragSource_;
      dragSource_.reset();
      if (!(coord->x() == source.x() && coord->y() == source.y()) &&
          board_->at(coord->x(), coord->y()) == Stone::Empty) {
        board_->setStone(source.x(), source.y(), Stone::Empty);
        board_->setStone(coord->x(), coord->y(), dragColor_);
        update();
        return;
      }
    }
    board_->setStone(coord->x(), coord->y(), editColor_);
    update();
    return;
  }
  if (markupTool_ != MarkupTool::None) {
    markups_[{coord->x(), coord->y()}] = markupTool_;
    emit markupAdded(coord->x(), coord->y(), markupTool_);
    update();
    return;
  }
  if (board_->at(coord->x(), coord->y()) != Stone::Empty) return;
  const Stone color = board_->blacksTurn() ? Stone::Black : Stone::White;
  if (board_->place(coord->x(), coord->y(), color)) {
    emit movePlayed(coord->x(), coord->y(), color);
    update();
  }
}

void BoardRenderer::leaveEvent(QEvent* event) {
  hover_.reset();
  pvHoverIndex_ = -1;
  emit hoverChanged(QPoint(-1, -1));
  update();
  QWidget::leaveEvent(event);
}

void BoardRenderer::setMarginFactor(double factor) {
  marginFactor_ = std::clamp(factor, 0.03, 0.15);
  update();
}

void BoardRenderer::setFontScale(double scale) {
  fontScale_ = std::clamp(scale, 0.6, 2.0);
  update();
}

void BoardRenderer::setSuggestionLimit(int limit) {
  suggestionLimit_ = std::clamp(limit, 1, 20);
  update();
}

void BoardRenderer::setZoom(double zoom) {
  zoom_ = std::clamp(zoom, 0.4, 1.0);
  update();
}

void BoardRenderer::wheelEvent(QWheelEvent* event) {
  // Like the Java board: the wheel walks the moves, it does not zoom.
  emit wheelMoved(event->angleDelta().y() > 0 ? -1 : 1);
  event->accept();
}

void BoardRenderer::contextMenuEvent(QContextMenuEvent* event) {
  if (!board_) {
    QWidget::contextMenuEvent(event);
    return;
  }
  const auto coord = coordFromPoint(event->pos());
  if (!coord) {
    QWidget::contextMenuEvent(event);
    return;
  }
  emit contextMenuRequested(coord->x(), coord->y());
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