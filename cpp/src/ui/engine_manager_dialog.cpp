#include "ui/engine_manager_dialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace lizzie::ui {

EngineManagerDialog::EngineManagerDialog(const QVector<EngineEntry>& engines, QWidget* parent)
    : QDialog(parent) {
  setWindowTitle(QStringLiteral("Manage engines"));
  resize(760, 420);

  auto* layout = new QVBoxLayout(this);
  table_ = new QTableWidget(this);
  table_->setColumnCount(6);
  table_->setHorizontalHeaderLabels({QStringLiteral("Name"), QStringLiteral("Command"),
                                     QStringLiteral("Width"), QStringLiteral("Height"),
                                     QStringLiteral("Komi"), QStringLiteral("Default")});
  table_->horizontalHeader()->setStretchLastSection(false);
  table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
  table_->setSelectionBehavior(QAbstractItemView::SelectRows);
  table_->setSelectionMode(QAbstractItemView::SingleSelection);
  layout->addWidget(table_);

  auto* buttons = new QHBoxLayout();
  auto* addButton = new QPushButton(QStringLiteral("Add"), this);
  auto* removeButton = new QPushButton(QStringLiteral("Remove"), this);
  auto* defaultButton = new QPushButton(QStringLiteral("Set default"), this);
  buttons->addWidget(addButton);
  buttons->addWidget(removeButton);
  buttons->addWidget(defaultButton);
  buttons->addStretch();
  layout->addLayout(buttons);

  auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  layout->addWidget(box);
  connect(box, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);

  connect(addButton, &QPushButton::clicked, this, [this]() {
    EngineEntry entry;
    entry.name = QStringLiteral("New engine");
    entry.command = QStringLiteral("\"katago.exe\" gtp -model model.bin.gz -config gtp.cfg");
    entry.width = 19;
    entry.height = 19;
    entry.komi = 7.5;
    addRow(entry);
  });
  connect(removeButton, &QPushButton::clicked, this, &EngineManagerDialog::removeSelected);
  connect(defaultButton, &QPushButton::clicked, this, [this]() {
    const int row = table_->currentRow();
    if (row < 0) return;
    for (int i = 0; i < table_->rowCount(); ++i) {
      if (auto* item = table_->item(i, 5)) {
        item->setCheckState(i == row ? Qt::Checked : Qt::Unchecked);
      }
    }
  });

  for (const EngineEntry& entry : engines) addRow(entry);
}

void EngineManagerDialog::addRow(const EngineEntry& entry) {
  const int row = table_->rowCount();
  table_->insertRow(row);
  table_->setItem(row, 0, new QTableWidgetItem(entry.name));
  table_->setItem(row, 1, new QTableWidgetItem(entry.command));
  table_->setItem(row, 2, new QTableWidgetItem(QString::number(entry.width)));
  table_->setItem(row, 3, new QTableWidgetItem(QString::number(entry.height)));
  table_->setItem(row, 4, new QTableWidgetItem(QString::number(entry.komi)));
  auto* defaultItem = new QTableWidgetItem();
  defaultItem->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
  defaultItem->setCheckState(entry.isDefault ? Qt::Checked : Qt::Unchecked);
  table_->setItem(row, 5, defaultItem);
}

void EngineManagerDialog::removeSelected() {
  const int row = table_->currentRow();
  if (row >= 0) table_->removeRow(row);
}

QVector<EngineEntry> EngineManagerDialog::engines() const {
  QVector<EngineEntry> result;
  for (int row = 0; row < table_->rowCount(); ++row) {
    EngineEntry entry;
    entry.name = table_->item(row, 0) ? table_->item(row, 0)->text() : QString();
    entry.command = table_->item(row, 1) ? table_->item(row, 1)->text() : QString();
    entry.width = table_->item(row, 2) ? table_->item(row, 2)->text().toInt() : 19;
    entry.height = table_->item(row, 3) ? table_->item(row, 3)->text().toInt() : 19;
    entry.komi = table_->item(row, 4) ? table_->item(row, 4)->text().toDouble() : 7.5;
    entry.isDefault = table_->item(row, 5) && table_->item(row, 5)->checkState() == Qt::Checked;
    if (entry.width < 2) entry.width = 19;
    if (entry.height < 2) entry.height = 19;
    if (entry.command.trimmed().isEmpty()) continue;
    result.append(entry);
  }
  return result;
}

}  // namespace lizzie::ui
