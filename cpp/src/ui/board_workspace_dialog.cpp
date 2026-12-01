#include "ui/board_workspace_dialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

#include "ui/independent_board_dialog.h"

namespace lizzie::ui {

BoardWorkspaceDialog::BoardWorkspaceDialog(const QVector<EngineEntry>& engines, QWidget* parent)
    : QDialog(parent), engines_(engines) {
  setWindowTitle(QStringLiteral("Board workspace"));
  resize(900, 760);

  auto* layout = new QVBoxLayout(this);
  auto* row = new QHBoxLayout();
  engineBox_ = new QComboBox(this);
  for (const EngineEntry& entry : engines_) {
    engineBox_->addItem(entry.name.isEmpty() ? entry.command : entry.name);
  }
  auto* addButton = new QPushButton(QStringLiteral("Add board"), this);
  auto* closeButton = new QPushButton(QStringLiteral("Close board"), this);
  row->addWidget(engineBox_, 1);
  row->addWidget(addButton);
  row->addWidget(closeButton);
  layout->addLayout(row);

  tabs_ = new QTabWidget(this);
  tabs_->setTabsClosable(false);
  layout->addWidget(tabs_, 1);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(addButton, &QPushButton::clicked, this, &BoardWorkspaceDialog::addBoard);
  connect(closeButton, &QPushButton::clicked, this, &BoardWorkspaceDialog::closeCurrentBoard);

  if (!engines_.isEmpty()) addBoard();
}

int BoardWorkspaceDialog::boardCount() const { return tabs_->count(); }

IndependentBoardDialog* BoardWorkspaceDialog::addBoardForTest(int engineIndex) {
  if (engineIndex < 0 || engineIndex >= engines_.size()) return nullptr;
  auto* board = new IndependentBoardDialog(engines_.at(engineIndex), nullptr);
  board->setWindowFlags(Qt::Widget);
  tabs_->addTab(board, engines_.at(engineIndex).name.isEmpty()
                           ? engines_.at(engineIndex).command
                           : engines_.at(engineIndex).name);
  tabs_->setCurrentWidget(board);
  return board;
}

void BoardWorkspaceDialog::addBoard() {
  const int index = engineBox_ ? engineBox_->currentIndex() : -1;
  if (index < 0 || index >= engines_.size()) {
    QMessageBox::information(this, QStringLiteral("Board workspace"),
                             QStringLiteral("Configure an engine first."));
    return;
  }
  addBoardForTest(index);
}

void BoardWorkspaceDialog::closeCurrentBoard() {
  QWidget* current = tabs_->currentWidget();
  if (!current) return;
  tabs_->removeTab(tabs_->indexOf(current));
  delete current;
}

}  // namespace lizzie::ui
