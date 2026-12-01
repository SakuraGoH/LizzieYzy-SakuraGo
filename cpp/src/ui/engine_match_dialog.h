#pragma once

#include <QDialog>
#include <QVector>

#include "app/app_config.h"

class QComboBox;
class QSpinBox;
class QDoubleSpinBox;

namespace lizzie::ui {

/** Setup dialog for an engine-vs-engine match. */
class EngineMatchDialog : public QDialog {
  Q_OBJECT

 public:
  explicit EngineMatchDialog(const QVector<EngineEntry>& engines, QWidget* parent = nullptr);

  int blackIndex() const;
  int whiteIndex() const;
  int boardWidth() const;
  int boardHeight() const;
  double komi() const;
  int maxMoves() const;

 private:
  QComboBox* black_ = nullptr;
  QComboBox* white_ = nullptr;
  QComboBox* size_ = nullptr;
  QSpinBox* width_ = nullptr;
  QSpinBox* height_ = nullptr;
  QDoubleSpinBox* komi_ = nullptr;
  QSpinBox* maxMoves_ = nullptr;
};

}  // namespace lizzie::ui
