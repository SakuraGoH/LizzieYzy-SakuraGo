#include "ui/move_list.h"

#include "ui/lang.h"

#include <QListWidget>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <vector>

#include "core/board.h"
#include "core/game_tree.h"

namespace lizzie::ui {

namespace {

QString coordinateLabel(const BoardData& node, int height) {
  if (!node.hasLastMove()) return Lang::instance().t(QStringLiteral("pass"));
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

void MoveListWidget::setTree(GameTree* tree) {
  tree_ = tree;
  refresh();
}

void MoveListWidget::refresh() {
  if (!board_ || !list_) return;
  const QSignalBlocker blocker(list_);
  list_->clear();
  const int head = board_->history().head();
  const std::vector<int> path =
      tree_ ? tree_->pathTo(tree_->currentId()) : std::vector<int>{};
  for (int i = 1; i <= head; ++i) {
    const BoardData& node = board_->history().nodeAt(i);
    QString text = QStringLiteral("%1  %2 %3")
                       .arg(node.moveNumber)
                       .arg(node.lastColor == Stone::Black ? QStringLiteral("B")
                                                           : QStringLiteral("W"))
                       .arg(coordinateLabel(node, board_->height()));
    const double winrate = static_cast<int>(path.size()) > i
                               ? tree_->winrate(path[static_cast<std::size_t>(i)])
                               : -1.0;
    if (winrate >= 0.0) {
      text += QStringLiteral("  %1%").arg(winrate, 0, 'f', 1);
      const double previous =
          i >= 1 ? tree_->winrate(path[static_cast<std::size_t>(i - 1)]) : -1.0;
      if (previous >= 0.0) {
        const double drop = node.lastColor == Stone::Black ? previous - winrate
                                                           : winrate - previous;
        if (drop > 10.0) text += QStringLiteral("  ⚠");
      }
    }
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
