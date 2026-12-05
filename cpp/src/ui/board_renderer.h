#pragma once

#include <QPoint>
#include <QRect>
#include <QWidget>
#include <optional>
#include <vector>

#include "core/board.h"
#include "core/markup.h"
#include "engine/analysis.h"

namespace lizzie::ui {

/** Qt port of `BoardRenderer`: draws the board, stones, coordinates and markers. */
class BoardRenderer : public QWidget {
  Q_OBJECT

 public:
  using MarkupTool = lizzie::Markup;

  explicit BoardRenderer(QWidget* parent = nullptr);

  void setBoard(Board* board);
  Board* board() const { return board_; }
  enum class CoordinateStyle { Default = 0, WithI = 1, Fox = 2, NumberFromTop = 3, NumberFromBottom = 4 };
  void setCoordinateStyle(CoordinateStyle style);
  void setShowCoordinates(bool show);
  void setShowSuggestions(bool show);
  void setShowSuggestionsFor(Stone color, bool show);
  bool showSuggestions() const { return showSuggestions_; }
  /** Analysed candidates to draw on top of the stones. */
  void setAnalysis(const lizzie::AnalysisInfo& info);
  void clearAnalysis();

  void setMarkupTool(MarkupTool tool);
  MarkupTool markupTool() const { return markupTool_; }
  void clearMarkups();
  void addMarkupForTest(int x, int y, MarkupTool tool);
  void setHoverForTest(int x, int y);
  void setMarkups(const MarkupMap& markups);
  MarkupMap markups() const { return markups_; }
  void setEditMode(bool enabled, Stone color);
  void setDrawMode(bool enabled);
  void setPassMove(bool pass);
  void clearDrawings();
  void startCapture();
  void cancelCapture();
  bool isCapturing() const { return capturing_; }
  void setShowOwnershipHeatmap(bool show);
  void setBackgroundBlur(int blur) {
    backgroundBlur_ = std::max(0, blur);
    update();
  }
  void setShowLastMove(bool show) {
    showLastMove_ = show;
    update();
  }
  void setShowPlayerNames(bool show);
  void setPlayerNames(const QString& black, const QString& white);
  void setShowPv(bool show);
  void setShowPvVisits(bool show, int minimumVisits = 0);
  void setPvHoverFreeze(bool freeze) {
    pvHoverFreeze_ = freeze;
    update();
  }
  void resetPvHover() {
    pvHoverIndex_ = -1;
    update();
  }
  void setRemoveDeadStonesInPv(bool remove) {
    removeDeadInPv_ = remove;
    update();
  }
  void setPvCandidateIndex(int index);
  void startPvReplay();
  void stopPvReplay();
  bool isPvReplaying() const { return pvReplaying_; }
  int pvCandidateIndex() const { return pvIndex_; }
  void setFlipped(bool flipped);
  void setMirrorX(bool mirror);
  void setMirrorY(bool mirror);
  bool flipX() const { return flipped_ || mirrorX_; }
  bool flipY() const { return flipped_ || mirrorY_; }
  bool isFlipped() const { return flipped_; }
  void setShowMoveRanks(bool show);
  void setMoveRanks(const std::map<std::pair<int, int>, std::pair<QString, QColor>>& ranks);
  void setShowMoveNumbers(bool show);
  void setMoveNumbers(const std::map<std::pair<int, int>, int>& numbers);
  enum class HintMode { Off = 0, Circle = 1, Full = 2 };
  void setHintMode(HintMode mode);
  HintMode hintMode() const { return hintMode_; }
  void setHint(const std::optional<QPoint>& point);
  void setTerritory(const std::vector<Stone>& territory);
  void clearTerritory();
  bool showCoordinates() const { return showCoordinates_; }
  void setZoom(double zoom);
  void setMarginFactor(double factor);
  double marginFactor() const { return marginFactor_; }
  void setFontScale(double scale);
  double fontScale() const { return fontScale_; }
  void setSuggestionLimit(int limit);
  int suggestionLimit() const { return suggestionLimit_; }
  double zoom() const { return zoom_; }

  QPointF pointFromCoord(int x, int y) const;
  std::optional<QPoint> coordFromPoint(const QPointF& p) const;

 signals:
  void wheelMoved(int direction);
  void hoverChanged(const QPoint& point);
  void movePlayed(int x, int y, Stone color);
  void contextMenuRequested(int x, int y);
  void markupAdded(int x, int y, lizzie::Markup markup);
  void capturedRegion(const QRect& region);

 protected:
  void paintEvent(QPaintEvent* event) override;
  void mouseMoveEvent(QMouseEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void mouseReleaseEvent(QMouseEvent* event) override;
  void leaveEvent(QEvent* event) override;
  void contextMenuEvent(QContextMenuEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;
  void wheelEvent(QWheelEvent* event) override;

 private:
  void computeMetrics();
  void drawBoard(QPainter& p);
  void drawGrid(QPainter& p);
  void drawStarPoints(QPainter& p);
  void drawCoordinates(QPainter& p);
  void drawStones(QPainter& p);
  void drawLastMove(QPainter& p);
  void drawHover(QPainter& p);
  void drawStatus(QPainter& p);
  void drawSuggestions(QPainter& p);
  void drawMarkups(QPainter& p);
  void drawTerritory(QPainter& p);
  void drawOwnershipHeatmap(QPainter& p);
  void drawHint(QPainter& p);
  void drawPv(QPainter& p);
  void drawPlayerNames(QPainter& p);
  void drawStrokes(QPainter& p);
  void drawGhostStone(QPainter& p);

  Board* board_ = nullptr;
  QRect boardRect_;
  double cell_ = 0.0;
  int margin_ = 0;
  bool showCoordinates_ = true;
  bool showSuggestions_ = true;
  bool showBlackSuggestions_ = true;
  bool showWhiteSuggestions_ = true;
  CoordinateStyle coordinateStyle_ = CoordinateStyle::Default;
  std::optional<QPoint> hover_;
  AnalysisInfo analysis_;
  MarkupTool markupTool_ = MarkupTool::None;
  MarkupMap markups_;
  double zoom_ = 1.0;
  double marginFactor_ = 0.06;
  double fontScale_ = 1.0;
  int suggestionLimit_ = 5;
  std::vector<Stone> territory_;
  bool showOwnershipHeatmap_ = false;
  std::optional<QPoint> hint_;
  HintMode hintMode_ = HintMode::Full;
  bool showPv_ = false;
  bool showPvVisits_ = false;
  bool removeDeadInPv_ = false;
  bool pvHoverFreeze_ = false;
  int pvHoverIndex_ = -1;
  int pvVisitsMin_ = 0;
  int pvIndex_ = -1;
  bool pvReplaying_ = false;
  int pvReplayCount_ = 0;
  int pvReplayTotal_ = 0;
  QTimer* pvReplayTimer_ = nullptr;
  bool showPlayerNames_ = false;
  bool showLastMove_ = true;
  int backgroundBlur_ = 0;
  QString playerBlack_;
  QString playerWhite_;
  bool flipped_ = false;
  bool mirrorX_ = false;
  bool mirrorY_ = false;
  int columns_ = 19;
  int rows_ = 19;
  bool showMoveNumbers_ = false;
  std::map<std::pair<int, int>, int> moveNumbers_;
  bool showMoveRanks_ = false;
  std::optional<QPoint> dragSource_;
  Stone dragColor_ = Stone::Empty;
  std::map<std::pair<int, int>, std::pair<QString, QColor>> moveRanks_;
  bool editing_ = false;
  bool drawing_ = false;
  bool strokeActive_ = false;
  bool passMove_ = false;
  QPolygonF currentStroke_;
  QVector<QPolygonF> strokes_;
  Stone editColor_ = Stone::Empty;
  bool capturing_ = false;
  QPoint captureStart_;
  QPoint captureEnd_;
};

}  // namespace lizzie::ui