#pragma once

#include <QWidget>

#include "engine/analysis.h"

class QTableWidget;

namespace lizzie::ui {

/** Dock table with the current engine candidates (move, winrate, visits, PV). */
class CandidateList : public QWidget {
  Q_OBJECT

 public:
  explicit CandidateList(QWidget* parent = nullptr);

  void setAnalysis(const AnalysisInfo& info);
  void clear();

 signals:
  void moveActivated(const QString& move);

 private:
  QTableWidget* table_ = nullptr;
};

}  // namespace lizzie::ui
