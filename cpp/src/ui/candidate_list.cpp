#include "ui/candidate_list.h"

#include <QApplication>
#include <QClipboard>
#include <QHeaderView>
#include <QMenu>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace lizzie::ui {

CandidateList::CandidateList(QWidget* parent) : QWidget(parent) {
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  table_ = new QTableWidget(0, 5, this);
  rebuildTable();
  table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  table_->horizontalHeader()->setStretchLastSection(true);
  table_->verticalHeader()->setVisible(false);
  table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table_->setSelectionBehavior(QAbstractItemView::SelectRows);
  table_->setSelectionMode(QAbstractItemView::SingleSelection);
  layout->addWidget(table_);

  table_->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(table_, &QTableWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
    const QTableWidgetItem* item = table_->itemAt(pos);
    if (!item) return;
    const int row = item->row();
    QMenu menu(this);
    QAction* copyMove = menu.addAction(QStringLiteral("Copy move"));
    QAction* copyPv = menu.addAction(QStringLiteral("Copy PV"));
    QAction* play = menu.addAction(QStringLiteral("Play move"));
    QAction* chosen = menu.exec(table_->viewport()->mapToGlobal(pos));
    if (!chosen) return;
    const int moveColumn = order_.indexOf(0);
    const int pvColumn = order_.indexOf(4);
    const QString move = table_->item(row, moveColumn)->text();
    const QString pv = table_->item(row, pvColumn)->text();
    if (chosen == copyMove) QApplication::clipboard()->setText(move);
    if (chosen == copyPv) QApplication::clipboard()->setText(pv);
    if (chosen == play) emit moveActivated(move);
  });
  connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
    if (row < 0 || row >= table_->rowCount()) return;
    if (QTableWidgetItem* item = table_->item(row, order_.indexOf(0))) {
      emit moveActivated(item->text());
    }
  });
}

void CandidateList::clear() { table_->setRowCount(0); }

void CandidateList::rebuildTable() {
  table_->setColumnCount(5);
  QStringList headers;
  for (const int column : order_) {
    switch (column) {
      case 0:
        headers << QStringLiteral("Move");
        break;
      case 1:
        headers << QStringLiteral("Winrate");
        break;
      case 2:
        headers << QStringLiteral("Score");
        break;
      case 3:
        headers << QStringLiteral("Visits");
        break;
      default:
        headers << QStringLiteral("PV");
        break;
    }
  }
  table_->setHorizontalHeaderLabels(headers);
}

void CandidateList::setColumnOrder(const QVector<int>& order) {
  if (order.size() != 5) return;
  QVector<int> sorted = order;
  std::sort(sorted.begin(), sorted.end());
  if (sorted != QVector<int>{0, 1, 2, 3, 4}) return;
  order_ = order;
  rebuildTable();
  table_->clearContents();
  table_->setRowCount(0);
}

void CandidateList::setAnalysis(const AnalysisInfo& info) {
  const int count = std::min<int>(60, static_cast<int>(info.moves.size()));
  table_->setUpdatesEnabled(false);
  table_->setRowCount(count);
  for (int row = 0; row < count; ++row) {
    const MoveInfo& move = info.moves[static_cast<std::size_t>(row)];
    QStringList cells;
    cells << move.move
          << QStringLiteral("%1%").arg(move.winrate * 100.0, 0, 'f', 2)
          << QStringLiteral("%1").arg(move.scoreMean, 0, 'f', 2)
          << QString::number(move.visits);
    QString pvText;
    for (const QString& token : move.pv) {
      if (!pvText.isEmpty()) pvText += QLatin1Char(' ');
      pvText += token;
    }
    cells << pvText;
    for (int column = 0; column < 5; ++column) {
      const QString text = cells.at(order_.at(column));
      if (QTableWidgetItem* item = table_->item(row, column)) {
        item->setText(text);
      } else {
        table_->setItem(row, column, new QTableWidgetItem(text));
      }
    }
  }
  table_->setUpdatesEnabled(true);
}

}  // namespace lizzie::ui
