#include "ui/variation_tree.h"

#include <QSignalBlocker>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

#include "core/game_tree.h"

namespace lizzie::ui {

namespace {

QString nodeLabel(const GameTree::Node& node, int height) {
  if (node.parent < 0) return QStringLiteral("root");
  const QString color = node.color == Stone::Black ? QStringLiteral("B") : QStringLiteral("W");
  if (node.pass) {
    return QStringLiteral("%1  %2 pass").arg(node.data.moveNumber).arg(color);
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
}

void VariationTreeWidget::setTree(GameTree* tree) {
  tree_ = tree;
  refresh();
}

void VariationTreeWidget::addNode(QTreeWidgetItem* parentItem, int id) {
  if (!tree_ || id < 0 || id >= tree_->nodeCount()) return;
  const GameTree::Node& node = tree_->node(id);
  auto* item = new QTreeWidgetItem();
  item->setText(0, nodeLabel(node, tree_->height()));
  item->setData(0, Qt::UserRole, id);
  if (parentItem) {
    parentItem->addChild(item);
  } else {
    treeView_->addTopLevelItem(item);
  }
  for (const int child : node.children) addNode(item, child);
  item->setExpanded(true);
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
