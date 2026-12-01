#pragma once

#include <QDialog>
#include <QVector>

#include "app/app_config.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QDoubleSpinBox;

namespace lizzie {
class EnginePk;
}

namespace lizzie::ui {

/** Engine PK: play N games between two engines and tally the result. */
class EnginePkDialog : public QDialog {
  Q_OBJECT

 public:
  explicit EnginePkDialog(const QVector<EngineEntry>& engines, QWidget* parent = nullptr);
  ~EnginePkDialog() override;

 private:
  void startPk();
  void stopPk();

  QVector<EngineEntry> engines_;
  lizzie::EnginePk* pk_ = nullptr;
  QComboBox* first_ = nullptr;
  QComboBox* second_ = nullptr;
  QComboBox* size_ = nullptr;
  QDoubleSpinBox* komi_ = nullptr;
  QSpinBox* games_ = nullptr;
  QSpinBox* maxMoves_ = nullptr;
  QPushButton* startButton_ = nullptr;
  QPlainTextEdit* log_ = nullptr;
  QLabel* summary_ = nullptr;
};

}  // namespace lizzie::ui
