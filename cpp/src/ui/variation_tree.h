#pragma once

#include <QWidget>

class QTreeWidget;
class QTreeWidgetItem;

namespace lizzie {
class GameTree;
}

namespace lizzie::ui {

/** Variation tree (counterpart of the Java `VariationTree`). */
class VariationTreeWidget : public QWidget {
  Q_OBJECT

 public:
  explicit VariationTreeWidget(QWidget* parent = nullptr);

  void setTree(lizzie::GameTree* tree);
  void refresh();
  void selectNode(int id);
  void setShowCommentColor(bool show);

 signals:
  void nodeSelected(int id);
  void promoteRequested(int id);
  void deleteRequested(int id);
  void commentRequested(int id);

 private:
  void addNode(QTreeWidgetItem* parentItem, int id);

  lizzie::GameTree* tree_ = nullptr;
  QTreeWidget* treeView_ = nullptr;
  bool showCommentColor_ = false;
};

}  // namespace lizzie::ui
