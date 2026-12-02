#include "ui/variation_tree.h"

#include "ui/lang.h"

#include <QMenu>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QBrush>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

#include "core/game_tree.h"

namespace lizzie::ui {

namespace {

QString nodeLabel(const GameTree::Node& node, int height) {
  if (node.parent < 0) return Lang::instance().t(QStringLiteral("root"));
  const QString color = node.color == Stone::Black ? QStringLiteral("B") : QStringLiteral("W");
  if (node.pass) {
    return Lang::instance().t(QStringLiteral("%1  %2 pass")).arg(node.data.moveNumber).arg(color);
  }
  int letterIndex = node.x;
  if (node.x >= 8) ++letterIndex;
  const QString coordinate = QString(QChar('A' + letterIndex)) + QString::number(height - node.y);
  return QStringLiteral("%1  %2 %3").arg(node.data.moveNumber).arg(color, coordinate);
}

}  // namespace

VariationTreeWidget::VariationTreeWidget(QWidget* parent) : QWidget(parent) {
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  treeView_ = new QTreeWidget(this);
  treeView_->setHeaderHidden(true);
  treeView_->setAlternatingRowColors(true);
  layout->addWidget(treeView_);

  connect(treeView_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item, int) {
    if (!item) return;
    emit nodeSelected(item->data(0, Qt::UserRole).toInt());
  });

  treeView_->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(treeView_, &QTreeWidget::customContextMenuRequested, this,
          [this](const QPoint& position) {
            QTreeWidgetItem* item = treeView_->itemAt(position);
            if (!item) return;
            const int id = item->data(0, Qt::UserRole).toInt();
            QMenu menu(this);
            QAction* promote = menu.addAction(Lang::instance().t(QStringLiteral("Set as main line")));
            QAction* removeBranch = menu.addAction(Lang::instance().t(QStringLiteral("Delete branch")));
            QAction* editComment = menu.addAction(Lang::instance().t(QStringLiteral("Edit comment...")));
            QAction* chosen = menu.exec(treeView_->viewport()->mapToGlobal(position));
            if (chosen == promote) emit promoteRequested(id);
            else if (chosen == removeBranch) emit deleteRequested(id);
            else if (chosen == editComment) emit commentRequested(id);
          });
}

void VariationTreeWidget::setTree(GameTree* tree) {
  tree_ = tree;
  refresh();
}

void VariationTreeWidget::addNode(QTreeWidgetItem* parentItem, int id) {
  if (!tree_ || id < 0 || id >= tree_->nodeCount()) return;
  const GameTree::Node& node = tree_->node(id);
  auto* item = new QTreeWidgetItem();
  QString label = nodeLabel(node, tree_->height());
  if (node.winrate >= 0.0) label += QStringLiteral("  %1%").arg(node.winrate, 0, 'f', 1);
  item->setText(0, label);
  if (showCommentColor_ && !node.comment.empty()) {
    item->setForeground(0, QBrush(QColor(230, 160, 60)));
  }
  item->setData(0, Qt::UserRole, id);
  if (parentItem) {
    parentItem->addChild(item);
  } else {
    treeView_->addTopLevelItem(item);
  }
  for (const int child : node.children) addNode(item, child);
  item->setExpanded(true);
}

void VariationTreeWidget::setShowCommentColor(bool show) {
  showCommentColor_ = show;
  refresh();
}

void VariationTreeWidget::refresh() {
  if (!tree_ || !treeView_) return;
  const QSignalBlocker blocker(treeView_);
  treeView_->clear();
  addNode(nullptr, tree_->rootId());
  selectNode(tree_->currentId());
}

void VariationTreeWidget::selectNode(int id) {
  if (!treeView_) return;
  const QSignalBlocker blocker(treeView_);
  QTreeWidgetItemIterator it(treeView_);
  while (*it) {
    if ((*it)->data(0, Qt::UserRole).toInt() == id) {
      treeView_->setCurrentItem(*it);
      treeView_->scrollToItem(*it);
      break;
    }
    ++it;
  }
}

}  // namespace lizzie::ui
