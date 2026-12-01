#pragma once

#include <QDialog>
#include <QVector>

#include "app/app_config.h"

class QTableWidget;

namespace lizzie::ui {

/** Add / edit / remove the engines stored in config.txt. */
class EngineManagerDialog : public QDialog {
  Q_OBJECT

 public:
  explicit EngineManagerDialog(const QVector<EngineEntry>& engines, QWidget* parent = nullptr);

  QVector<EngineEntry> engines() const;

 private:
  void addRow(const EngineEntry& entry);
  void removeSelected();

  QTableWidget* table_ = nullptr;
};

}  // namespace lizzie::ui
