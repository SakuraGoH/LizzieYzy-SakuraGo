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
  table_->setHorizontalHeaderLabels(
      {QStringLiteral("Move"), QStringLiteral("Winrate"), QStringLiteral("Score"),
       QStringLiteral("Visits"), QStringLiteral("PV")});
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
    const QString move = table_->item(row, 0)->text();
    const QString pv = table_->item(row, 4)->text();
    if (chosen == copyMove) QApplication::clipboard()->setText(move);
    if (chosen == copyPv) QApplication::clipboard()->setText(pv);
    if (chosen == play) emit moveActivated(move);
  });
  connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
    if (row < 0 || row >= table_->rowCount()) return;
    if (QTableWidgetItem* item = table_->item(row, 0)) emit moveActivated(item->text());
  });
}

void CandidateList::clear() { table_->setRowCount(0); }

void CandidateList::setAnalysis(const AnalysisInfo& info) {
  const int count = std::min<int>(5, static_cast<int>(info.moves.size()));
  table_->setRowCount(count);
  for (int row = 0; row < count; ++row) {
    const MoveInfo& move = info.moves[static_cast<std::size_t>(row)];
    table_->setItem(row, 0, new QTableWidgetItem(move.move));
    table_->setItem(row, 1,
                    new QTableWidgetItem(
                        QStringLiteral("%1%").arg(move.winrate * 100.0, 0, 'f', 1)));
    table_->setItem(row, 2,
                    new QTableWidgetItem(QStringLiteral("%1").arg(move.scoreMean, 0, 'f', 1)));
    table_->setItem(row, 3, new QTableWidgetItem(QString::number(move.visits)));
    QString pvText;
    for (const QString& token : move.pv) {
      if (!pvText.isEmpty()) pvText += QLatin1Char(' ');
      pvText += token;
    }
    table_->setItem(row, 4, new QTableWidgetItem(pvText));
  }
}

}  // namespace lizzie::ui
