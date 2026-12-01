#pragma once

#include <QDialog>

#include "core/board.h"

class QPushButton;

namespace lizzie::ui {

class BoardRenderer;

/** Free placement editor used to start a game from a custom position. */
class BoardEditorDialog : public QDialog {
  Q_OBJECT

 public:
  explicit BoardEditorDialog(int width, int height, QWidget* parent = nullptr);

  BoardData result() const { return board_.data(); }

 private:
  void setTool(Stone color);

  Board board_;
  BoardRenderer* renderer_ = nullptr;
};

}  // namespace lizzie::ui
