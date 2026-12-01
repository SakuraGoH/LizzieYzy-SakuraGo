#include "ui/float_board.h"

#include <QVBoxLayout>

#include "core/board.h"
#include "ui/board_renderer.h"

namespace lizzie::ui {

FloatBoardDialog::FloatBoardDialog(Board* board, QWidget* parent) : QDialog(parent) {
  setWindowTitle(QStringLiteral("Floating board"));
  resize(520, 560);
  renderer_ = new BoardRenderer(this);
  renderer_->setBoard(board);
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(renderer_);
}

}  // namespace lizzie::ui
