#pragma once

#include <QVector>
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
  void setColumnOrder(const QVector<int>& order);
  QVector<int> columnOrder() const { return order_; }
  void clear();

 signals:
  void moveActivated(const QString& move);

 private:
  QTableWidget* table_ = nullptr;
  QVector<int> order_ = {0, 1, 2, 3, 4};
  void rebuildTable();
};

}  // namespace lizzie::ui
