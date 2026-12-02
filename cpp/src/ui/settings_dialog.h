#pragma once

#include <QDialog>

class QCheckBox;
class QLineEdit;
class QSpinBox;
class QDoubleSpinBox;
class QComboBox;

namespace lizzie::ui {

/** Central place for the everyday options (ponder, sound, auto-save, ...). */
class SettingsDialog : public QDialog {
  Q_OBJECT

 public:
  struct Values {
    bool playPonder = true;
    bool sound = true;
    bool autoSave = false;
    bool showCoordinates = true;
    int analyzeIntervalMs = 100;
    int marginPercent = 6;
    int fontScalePercent = 100;
    int suggestionLimit = 5;
    int rankMoves = 0;
    int autoPlayDelayMs = 800;
    double candidateDelaySeconds = 0.0;
    int coordinateStyle = 0;
    double winrateThreshold = 10.0;
    double scoreThreshold = 1.0;
    int replayIntervalMs = 500;
    int graphLine = 0;
    bool showPvVisits = false;
    int pvVisitsMin = 0;
    bool graphHoverInfo = true;
    bool removeDeadInPv = false;
    bool pvHoverFreeze = false;
    int backgroundBlur = 0;
    bool gomoku = false;
    QString autoSaveDir;
  };

  explicit SettingsDialog(const Values& values, QWidget* parent = nullptr);

  Values values() const;

 private:
  QCheckBox* ponder_ = nullptr;
  QCheckBox* sound_ = nullptr;
  QCheckBox* autoSave_ = nullptr;
  QCheckBox* coordinates_ = nullptr;
  QSpinBox* interval_ = nullptr;
  QSpinBox* margin_ = nullptr;
  QSpinBox* fontScale_ = nullptr;
  QSpinBox* suggestions_ = nullptr;
  QSpinBox* rankMoves_ = nullptr;
  QSpinBox* autoPlayDelay_ = nullptr;
  QDoubleSpinBox* candidateDelay_ = nullptr;
  QComboBox* coordinateStyle_ = nullptr;
  QDoubleSpinBox* winrateThreshold_ = nullptr;
  QDoubleSpinBox* scoreThreshold_ = nullptr;
  QSpinBox* replayInterval_ = nullptr;
  QComboBox* graphLine_ = nullptr;
  QCheckBox* showPvVisits_ = nullptr;
  QSpinBox* pvVisitsMin_ = nullptr;
  QCheckBox* graphHoverInfo_ = nullptr;
  QCheckBox* removeDeadInPv_ = nullptr;
  QCheckBox* pvHoverFreeze_ = nullptr;
  QSpinBox* backgroundBlur_ = nullptr;
  QCheckBox* gomoku_ = nullptr;
  QLineEdit* autoSaveDir_ = nullptr;
};

}  // namespace lizzie::ui
