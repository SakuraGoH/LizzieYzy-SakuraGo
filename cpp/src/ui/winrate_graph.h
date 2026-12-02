#pragma once

#include <QWidget>

#include <vector>

namespace lizzie::ui {

/** Winrate curve (counterpart of the Java `WinrateGraph`), black winrate in percent. */
class WinrateGraph : public QWidget {
  Q_OBJECT

 public:
  explicit WinrateGraph(QWidget* parent = nullptr);

  enum class Mode { Winrate = 0, Score = 1, Both = 2 };
  void setMode(Mode mode) {
    mode_ = mode;
    update();
  }
  Mode mode() const { return mode_; }

  void setMoveCount(int moves) { moveCount_ = moves; update(); }
  void setWinrate(int moveNumber, double blackWinratePercent);
  void setScore(int moveNumber, double blackScoreLead);
  void clear();

  const std::vector<double>& series() const { return series_; }

 protected:
  void paintEvent(QPaintEvent* event) override;

 private:
  std::vector<double> series_;  // index = move number (1-based), percent for black
  std::vector<double> scores_;  // black score lead per move (0 when unknown)
  Mode mode_ = Mode::Winrate;
  int moveCount_ = 0;
};

}  // namespace lizzie::ui
