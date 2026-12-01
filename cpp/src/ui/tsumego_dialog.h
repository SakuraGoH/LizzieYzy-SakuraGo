#pragma once

#include <QDialog>

#include "app/tsumego_progress.h"
#include <QStringList>

class QLabel;
class QLineEdit;
class QListWidget;

namespace lizzie::ui {

/** Browse tsumego/problem files and preview or open them. */
class TsumegoDialog : public QDialog {
  Q_OBJECT

 public:
  explicit TsumegoDialog(const QString& directory, QWidget* parent = nullptr);

 signals:
  void sgfSelected(const QString& path);

 private:
  void scan();
  void previewCurrent();
  void openCurrent();
  void pickRandom();
  void markSolved(bool solved);

  QString directory_;
  QLineEdit* dirEdit_ = nullptr;
  QListWidget* list_ = nullptr;
  QLabel* preview_ = nullptr;
  lizzie::TsumegoProgress progress_;
  QLabel* stats_ = nullptr;
};

}  // namespace lizzie::ui
