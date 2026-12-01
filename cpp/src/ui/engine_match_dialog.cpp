#include "ui/engine_match_dialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QSpinBox>
#include <QVBoxLayout>

namespace lizzie::ui {

EngineMatchDialog::EngineMatchDialog(const QVector<EngineEntry>& engines, QWidget* parent)
    : QDialog(parent) {
  setWindowTitle(QStringLiteral("Engine match"));
  auto* layout = new QVBoxLayout(this);
  auto* form = new QFormLayout();
  layout->addLayout(form);

  black_ = new QComboBox(this);
  white_ = new QComboBox(this);
  for (const EngineEntry& entry : engines) {
    black_->addItem(entry.name.isEmpty() ? entry.command : entry.name);
    white_->addItem(entry.name.isEmpty() ? entry.command : entry.name);
  }
  if (white_->count() > 1) white_->setCurrentIndex(1);

  size_ = new QComboBox(this);
  for (int size : {9, 13, 19}) size_->addItem(QString::number(size), size);
  size_->addItem(QStringLiteral("Custom"), 0);
  size_->setCurrentIndex(2);

  width_ = new QSpinBox(this);
  width_->setRange(2, 25);
  width_->setValue(19);
  height_ = new QSpinBox(this);
  height_->setRange(2, 25);
  height_->setValue(19);
  width_->setEnabled(false);
  height_->setEnabled(false);

  komi_ = new QDoubleSpinBox(this);
  komi_->setRange(0.0, 400.0);
  komi_->setDecimals(1);
  komi_->setSingleStep(0.5);
  komi_->setValue(7.5);

  maxMoves_ = new QSpinBox(this);
  maxMoves_->setRange(10, 2000);
  maxMoves_->setValue(300);

  form->addRow(QStringLiteral("Black engine"), black_);
  form->addRow(QStringLiteral("White engine"), white_);
  form->addRow(QStringLiteral("Board size"), size_);
  form->addRow(QStringLiteral("Width"), width_);
  form->addRow(QStringLiteral("Height"), height_);
  form->addRow(QStringLiteral("Komi"), komi_);
  form->addRow(QStringLiteral("Max moves"), maxMoves_);

  connect(size_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
    const bool custom = size_->currentData().toInt() == 0;
    width_->setEnabled(custom);
    height_->setEnabled(custom);
  });

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

int EngineMatchDialog::blackIndex() const { return black_->currentIndex(); }
int EngineMatchDialog::whiteIndex() const { return white_->currentIndex(); }

int EngineMatchDialog::boardWidth() const {
  const int preset = size_->currentData().toInt();
  return preset == 0 ? width_->value() : preset;
}

int EngineMatchDialog::boardHeight() const {
  const int preset = size_->currentData().toInt();
  return preset == 0 ? height_->value() : preset;
}

double EngineMatchDialog::komi() const { return komi_->value(); }
int EngineMatchDialog::maxMoves() const { return maxMoves_->value(); }

}  // namespace lizzie::ui
