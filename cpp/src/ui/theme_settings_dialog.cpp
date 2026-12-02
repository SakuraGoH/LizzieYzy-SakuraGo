#include "ui/theme_settings_dialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFontComboBox>
#include <QFormLayout>
#include <QSpinBox>
#include <QVBoxLayout>

#include "ui/theme.h"

namespace lizzie::ui {

namespace {

QFontComboBox* makeFontCombo(const QString& current, QWidget* parent) {
  auto* combo = new QFontComboBox(parent);
  if (!current.isEmpty()) combo->setCurrentFont(QFont(current));
  return combo;
}

}  // namespace

ThemeSettingsDialog::ThemeSettingsDialog(QWidget* parent) : QDialog(parent) {
  setWindowTitle(QStringLiteral("Theme settings"));
  auto* layout = new QVBoxLayout(this);
  auto* form = new QFormLayout();
  layout->addLayout(form);

  const Theme& theme = Theme::instance();
  boardFont_ = makeFontCombo(theme.fontName, this);
  uiFont_ = makeFontCombo(theme.uiFontName, this);

  pureBoard_ = new QCheckBox(QStringLiteral("Pure board colour"), this);
  pureBoard_->setChecked(theme.usePureBoard);
  pureStone_ = new QCheckBox(QStringLiteral("Pure stone colour"), this);
  pureStone_->setChecked(theme.usePureStone);
  pureBackground_ = new QCheckBox(QStringLiteral("Pure background colour"), this);
  pureBackground_->setChecked(theme.usePureBackground);
  stoneShadow_ = new QCheckBox(QStringLiteral("Stone shadows"), this);
  stoneShadow_->setChecked(theme.showStoneShadow);
  coordinates_ = new QCheckBox(QStringLiteral("Coordinates"), this);
  coordinates_->setChecked(theme.showCoordinates);
  shadowSize_ = new QSpinBox(this);
  shadowSize_->setRange(0, 200);
  shadowSize_->setValue(theme.shadowSize);

  form->addRow(QStringLiteral("Board font"), boardFont_);
  form->addRow(QStringLiteral("UI font"), uiFont_);
  form->addRow(QString(), pureBoard_);
  form->addRow(QString(), pureStone_);
  form->addRow(QString(), pureBackground_);
  form->addRow(QString(), stoneShadow_);
  form->addRow(QStringLiteral("Shadow size"), shadowSize_);
  form->addRow(QString(), coordinates_);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

  connect(pureBoard_, &QCheckBox::toggled, this, [this](bool) { apply(); });
  connect(pureStone_, &QCheckBox::toggled, this, [this](bool) { apply(); });
  connect(pureBackground_, &QCheckBox::toggled, this, [this](bool) { apply(); });
  connect(stoneShadow_, &QCheckBox::toggled, this, [this](bool) { apply(); });
  connect(coordinates_, &QCheckBox::toggled, this, [this](bool) { apply(); });
  connect(shadowSize_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { apply(); });
  connect(boardFont_, &QFontComboBox::currentFontChanged, this, [this](const QFont&) { apply(); });
  connect(uiFont_, &QFontComboBox::currentFontChanged, this, [this](const QFont&) { apply(); });
}

void ThemeSettingsDialog::apply() {
  Theme& theme = Theme::instance();
  theme.usePureBoard = pureBoard_->isChecked();
  theme.usePureStone = pureStone_->isChecked();
  theme.usePureBackground = pureBackground_->isChecked();
  theme.showStoneShadow = stoneShadow_->isChecked();
  theme.showCoordinates = coordinates_->isChecked();
  theme.shadowSize = shadowSize_->value();
  theme.fontName = boardFont_->currentFont().family();
  theme.uiFontName = uiFont_->currentFont().family();
  saveThemeOverrides();
  emit changed();
}

}  // namespace lizzie::ui
