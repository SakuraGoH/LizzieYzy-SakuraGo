#pragma once

#include <QWidget>

class QListWidget;

namespace lizzie {
class Board;
class GameTree;
}

namespace lizzie::ui {

/** Move list of the current main line (counterpart of `MoveListFrame`). */
class MoveListWidget : public QWidget {
  Q_OBJECT

 public:
  explicit MoveListWidget(QWidget* parent = nullptr);

  void setBoard(lizzie::Board* board);
  void setTree(lizzie::GameTree* tree);
  void refresh();
  void selectMove(int moveNumber);

 signals:
  void moveSelected(int moveNumber);

 private:
  lizzie::Board* board_ = nullptr;
  lizzie::GameTree* tree_ = nullptr;
  QListWidget* list_ = nullptr;
};

}  // namespace lizzie::ui
