#pragma once

#include <QDialog>

namespace lizzie {
class Board;
}

namespace lizzie::ui {

class BoardRenderer;

/** Separate always-on-top board window (counterpart of the Java float board). */
class FloatBoardDialog : public QDialog {
  Q_OBJECT

 public:
  explicit FloatBoardDialog(lizzie::Board* board, QWidget* parent = nullptr);

  BoardRenderer* renderer() const { return renderer_; }

 private:
  BoardRenderer* renderer_ = nullptr;
};

}  // namespace lizzie::ui
