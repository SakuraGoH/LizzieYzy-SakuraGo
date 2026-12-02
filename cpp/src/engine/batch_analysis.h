#pragma once

#include <QObject>
#include <QTimer>

#include <memory>
#include <vector>

#include "engine/analysis.h"

namespace lizzie {

class GameTree;
class Leelaz;

/** Analyse every position of the main line and store each winrate on its node. */
class BatchAnalysis : public QObject {
  Q_OBJECT

 public:
  BatchAnalysis(Leelaz* engine, GameTree* tree, QObject* parent = nullptr);
  ~BatchAnalysis() override;

  void start(int timePerMoveMs, bool wholeTree = false);
  void startAll(int timePerMoveMs);
  /** Skip positions that already have a stored winrate (原版：不覆盖已有分析). */
  void setSkipAnalyzed(bool skip) { skipAnalyzed_ = skip; }
  void stop();
  bool isRunning() const { return running_; }

 signals:
  void progress(int index, int total);
  void finished(int analyzed);

 private:
  void beginWithLine(std::vector<int> line, int timePerMoveMs);
  void beginPosition();
  void finishPosition();
  void onAnalysis(const lizzie::AnalysisInfo& info);
  void syncEngineToNode(int nodeId);
  void startAnalysisForCurrent();

  Leelaz* engine_ = nullptr;
  GameTree* tree_ = nullptr;
  QTimer timer_;
  QTimer delayTimer_;
  int timePerMoveMs_ = 1000;
  int currentNode_ = -1;
  int extensionCount_ = 0;
  std::vector<int> line_;
  std::size_t index_ = 0;
  int analyzed_ = 0;
  bool running_ = false;
  bool skipAnalyzed_ = false;
  double lastWinrate_ = -1.0;
  QMetaObject::Connection analysisConnection_;
};

}  // namespace lizzie
