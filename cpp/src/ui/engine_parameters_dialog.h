#pragma once

#include <QDialog>

class QCheckBox;
class QDoubleSpinBox;
class QSpinBox;

namespace lizzie::ui {

/** KataGo search parameters (kata-set-param) that are easy to expose. */
class EngineParametersDialog : public QDialog {
  Q_OBJECT

 public:
  struct Values {
    int maxVisits = 0;    // 0 = unlimited
    int maxPlayouts = 0;  // 0 = unlimited
    double maxTime = 0.0; // seconds, 0 = unlimited
    bool pondering = true;
  };

  explicit EngineParametersDialog(const Values& values, QWidget* parent = nullptr);

  Values values() const;

 private:
  QSpinBox* visits_ = nullptr;
  QSpinBox* playouts_ = nullptr;
  QDoubleSpinBox* time_ = nullptr;
  QCheckBox* pondering_ = nullptr;
};

}  // namespace lizzie::ui
