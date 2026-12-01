#include "ui/move_list.h"

#include <QListWidget>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "core/board.h"

namespace lizzie::ui {

namespace {

QString coordinateLabel(const BoardData& node, int height) {
  if (!node.hasLastMove()) return QStringLiteral("pass");
  int letterIndex = node.lastX;
  if (node.lastX >= 8) ++letterIndex;
  return QString(QChar('A' + letterIndex)) + QString::number(height - node.lastY);
}

}  // namespace

MoveListWidget::MoveListWidget(QWidget* parent) : QWidget(parent) {
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  list_ = new QListWidget(this);
  list_->setAlternatingRowColors(true);
  layout->addWidget(list_);

  connect(list_, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
    if (!item) return;
    emit moveSelected(item->data(Qt::UserRole).toInt());
  });
}

void MoveListWidget::setBoard(Board* board) {
  board_ = board;
  refresh();
}

void MoveListWidget::refresh() {
  if (!board_ || !list_) return;
  const QSignalBlocker blocker(list_);
  list_->clear();
  const int head = board_->history().head();
  for (int i = 1; i <= head; ++i) {
    const BoardData& node = board_->history().nodeAt(i);
    const QString text = QStringLiteral("%1  %2 %3")
                             .arg(node.moveNumber)
                             .arg(node.lastColor == Stone::Black ? QStringLiteral("B")
                                                                 : QStringLiteral("W"))
                             .arg(coordinateLabel(node, board_->height()));
    auto* item = new QListWidgetItem(text, list_);
    item->setData(Qt::UserRole, i);
  }
  if (head >= 1) list_->setCurrentRow(head - 1);
}

void MoveListWidget::selectMove(int moveNumber) {
  if (!list_) return;
  const QSignalBlocker blocker(list_);
  if (moveNumber >= 1 && moveNumber <= list_->count()) list_->setCurrentRow(moveNumber - 1);
}

}  // namespace lizzie::ui
