#pragma once

#include <QWidget>

#include <vector>

namespace lizzie::ui {

/** Winrate curve (counterpart of the Java `WinrateGraph`), black winrate in percent. */
class WinrateGraph : public QWidget {
  Q_OBJECT

 public:
  explicit WinrateGraph(QWidget* parent = nullptr);

  void setMoveCount(int moves) { moveCount_ = moves; update(); }
  void setWinrate(int moveNumber, double blackWinratePercent);
  void clear();

  const std::vector<double>& series() const { return series_; }

 protected:
  void paintEvent(QPaintEvent* event) override;

 private:
  std::vector<double> series_;  // index = move number (1-based), percent for black
  int moveCount_ = 0;
};

}  // namespace lizzie::ui
