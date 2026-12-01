#include "ui/engine_parameters_dialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QSpinBox>
#include <QVBoxLayout>

namespace lizzie::ui {

EngineParametersDialog::EngineParametersDialog(const Values& values, QWidget* parent)
    : QDialog(parent) {
  setWindowTitle(QStringLiteral("Engine parameters"));
  auto* layout = new QVBoxLayout(this);
  auto* form = new QFormLayout();
  layout->addLayout(form);

  visits_ = new QSpinBox(this);
  visits_->setRange(0, 100000000);
  visits_->setSpecialValueText(QStringLiteral("unlimited"));
  visits_->setValue(values.maxVisits);

  playouts_ = new QSpinBox(this);
  playouts_->setRange(0, 100000000);
  playouts_->setSpecialValueText(QStringLiteral("unlimited"));
  playouts_->setValue(values.maxPlayouts);

  time_ = new QDoubleSpinBox(this);
  time_->setRange(0.0, 600.0);
  time_->setDecimals(1);
  time_->setSingleStep(0.5);
  time_->setSuffix(QStringLiteral(" s"));
  time_->setSpecialValueText(QStringLiteral("unlimited"));
  time_->setValue(values.maxTime);

  pondering_ = new QCheckBox(QStringLiteral("Pondering"), this);
  pondering_->setChecked(values.pondering);

  form->addRow(QStringLiteral("Max visits"), visits_);
  form->addRow(QStringLiteral("Max playouts"), playouts_);
  form->addRow(QStringLiteral("Max time"), time_);
  form->addRow(QString(), pondering_);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

EngineParametersDialog::Values EngineParametersDialog::values() const {
  Values result;
  result.maxVisits = visits_->value();
  result.maxPlayouts = playouts_->value();
  result.maxTime = time_->value();
  result.pondering = pondering_->isChecked();
  return result;
}

}  // namespace lizzie::ui
