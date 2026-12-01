#pragma once

#include <QDialog>

class QCheckBox;
class QFontComboBox;
class QSpinBox;

namespace lizzie::ui {

/** Live editor for the current theme's font / colours / shadows. */
class ThemeSettingsDialog : public QDialog {
  Q_OBJECT

 public:
  explicit ThemeSettingsDialog(QWidget* parent = nullptr);

 signals:
  void changed();

 private:
  void apply();

  QFontComboBox* boardFont_ = nullptr;
  QFontComboBox* uiFont_ = nullptr;
  QCheckBox* pureBoard_ = nullptr;
  QCheckBox* pureStone_ = nullptr;
  QCheckBox* pureBackground_ = nullptr;
  QCheckBox* stoneShadow_ = nullptr;
  QCheckBox* coordinates_ = nullptr;
  QSpinBox* shadowSize_ = nullptr;
};

}  // namespace lizzie::ui
