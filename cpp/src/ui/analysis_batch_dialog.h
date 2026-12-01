#pragma once

#include <QDialog>
#include <QStringList>

#include "core/game_tree.h"

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QSpinBox;
class QTableWidget;

namespace lizzie {
class BatchAnalysis;
class Leelaz;
}

namespace lizzie::ui {

/** Analyse several SGF files in sequence and report per-file statistics. */
class AnalysisBatchDialog : public QDialog {
  Q_OBJECT

 public:
  explicit AnalysisBatchDialog(lizzie::Leelaz* engine, QWidget* parent = nullptr);
  ~AnalysisBatchDialog() override;

 private:
  void addFiles();
  void startNextFile();
  void onFileFinished(int analyzed);
  void stop();
  void exportCsv();

  lizzie::Leelaz* engine_ = nullptr;
  lizzie::GameTree tree_{19, 19};
  lizzie::BatchAnalysis* batch_ = nullptr;
  QStringList files_;
  int index_ = 0;
  int secondsPerMove_ = 1;

  QListWidget* fileList_ = nullptr;
  QSpinBox* seconds_ = nullptr;
  QTableWidget* results_ = nullptr;
  QPlainTextEdit* log_ = nullptr;
  QLabel* progress_ = nullptr;
};

}  // namespace lizzie::ui
