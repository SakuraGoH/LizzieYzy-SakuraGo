#include "ui/settings_dialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QSpinBox>
#include <QVBoxLayout>

namespace lizzie::ui {

SettingsDialog::SettingsDialog(const Values& values, QWidget* parent) : QDialog(parent) {
  setWindowTitle(QStringLiteral("Settings"));
  auto* layout = new QVBoxLayout(this);
  auto* form = new QFormLayout();
  layout->addLayout(form);

  ponder_ = new QCheckBox(QStringLiteral("Ponder after the engine starts"), this);
  ponder_->setChecked(values.playPonder);
  sound_ = new QCheckBox(QStringLiteral("Stone sound effects"), this);
  sound_->setChecked(values.sound);
  autoSave_ = new QCheckBox(QStringLiteral("Auto-save finished games"), this);
  autoSave_->setChecked(values.autoSave);
  coordinates_ = new QCheckBox(QStringLiteral("Show coordinates"), this);
  coordinates_->setChecked(values.showCoordinates);
  interval_ = new QSpinBox(this);
  interval_->setRange(50, 5000);
  interval_->setSingleStep(50);
  interval_->setSuffix(QStringLiteral(" ms"));
  interval_->setValue(values.analyzeIntervalMs);

  form->addRow(QString(), ponder_);
  form->addRow(QString(), sound_);
  form->addRow(QString(), autoSave_);
  form->addRow(QString(), coordinates_);
  form->addRow(QStringLiteral("Analysis interval"), interval_);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

SettingsDialog::Values SettingsDialog::values() const {
  Values result;
  result.playPonder = ponder_->isChecked();
  result.sound = sound_->isChecked();
  result.autoSave = autoSave_->isChecked();
  result.showCoordinates = coordinates_->isChecked();
  result.analyzeIntervalMs = interval_->value();
  return result;
}

}  // namespace lizzie::ui
