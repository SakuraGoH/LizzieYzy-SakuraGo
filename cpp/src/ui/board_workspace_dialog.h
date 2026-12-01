#pragma once

#include <QDialog>

#include "app/app_config.h"

class QComboBox;
class QTabWidget;

namespace lizzie::ui {

class IndependentBoardDialog;

/** Hosts several independent boards as tabs inside a single window. */
class BoardWorkspaceDialog : public QDialog {
  Q_OBJECT

 public:
  BoardWorkspaceDialog(const QVector<lizzie::EngineEntry>& engines, QWidget* parent = nullptr);

  int boardCount() const;
  IndependentBoardDialog* addBoardForTest(int engineIndex);

 private:
  void addBoard();
  void closeCurrentBoard();

  QVector<lizzie::EngineEntry> engines_;
  QTabWidget* tabs_ = nullptr;
  QComboBox* engineBox_ = nullptr;
};

}  // namespace lizzie::ui
