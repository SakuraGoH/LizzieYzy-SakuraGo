#include "engine/batch_analysis.h"

#include <algorithm>

#include "core/game_tree.h"
#include "engine/leelaz.h"

namespace lizzie {

BatchAnalysis::BatchAnalysis(Leelaz* engine, GameTree* tree, QObject* parent)
    : QObject(parent), engine_(engine), tree_(tree) {
  timer_.setSingleShot(true);
  connect(&timer_, &QTimer::timeout, this, &BatchAnalysis::finishPosition);
  delayTimer_.setSingleShot(true);
  connect(&delayTimer_, &QTimer::timeout, this, &BatchAnalysis::startAnalysisForCurrent);
}

BatchAnalysis::~BatchAnalysis() { stop(); }

namespace {

void collectSubtree(const GameTree& tree, int id, std::vector<int>& out) {
  out.push_back(id);
  for (const int child : tree.children(id)) collectSubtree(tree, child, out);
}

}  // namespace

void BatchAnalysis::start(int timePerMoveMs, bool wholeTree) {
  if (!engine_ || !tree_ || running_) return;
  std::vector<int> nodes;
  if (wholeTree) {
    nodes = tree_->mainLine();
  } else {
    collectSubtree(*tree_, tree_->currentId(), nodes);
  }
  beginWithLine(std::move(nodes), timePerMoveMs);
}

void BatchAnalysis::startAll(int timePerMoveMs) {
  if (!engine_ || !tree_ || running_) return;
  std::vector<int> nodes;
  collectSubtree(*tree_, tree_->rootId(), nodes);
  beginWithLine(std::move(nodes), timePerMoveMs);
}

void BatchAnalysis::beginWithLine(std::vector<int> nodes, int timePerMoveMs) {
  stop();
  running_ = true;
  analyzed_ = 0;
  index_ = 0;
  line_ = std::move(nodes);
  if (skipAnalyzed_) {
    line_.erase(std::remove_if(line_.begin(), line_.end(),
                               [this](int id) { return tree_->winrate(id) >= 0.0; }),
                line_.end());
  }
  timePerMoveMs_ = timePerMoveMs;
  timer_.setInterval(timePerMoveMs);
  analysisConnection_ = connect(engine_, &Leelaz::analysis, this, &BatchAnalysis::onAnalysis);
  beginPosition();
}

void BatchAnalysis::stop() {
  if (!running_) return;
  running_ = false;
  timer_.stop();
  delayTimer_.stop();
  if (analysisConnection_) disconnect(analysisConnection_);
  analysisConnection_ = {};
  if (engine_) engine_->stopAnalyze();
}

void BatchAnalysis::syncEngineToNode(int nodeId) {
  if (!engine_ || !tree_) return;
  engine_->stopAnalyze();
  engine_->clearBoard();
  engine_->setBoardSize(tree_->width(), tree_->height());
  const std::vector<int> path = tree_->pathTo(nodeId);
  for (std::size_t i = 1; i < path.size(); ++i) {
    const GameTree::Node& node = tree_->node(path[i]);
    if (node.pass) {
      engine_->playPass(node.color);
    } else {
      char letter = static_cast<char>('A' + node.x + (node.x >= 8 ? 1 : 0));
      const std::string coordinate =
          std::string(1, letter) + std::to_string(tree_->height() - node.y);
      engine_->play(node.color, QString::fromStdString(coordinate));
    }
  }
}

void BatchAnalysis::beginPosition() {
  if (!running_ || !tree_ || !engine_) return;
  if (index_ >= line_.size()) {
    running_ = false;
    timer_.stop();
    if (analysisConnection_) disconnect(analysisConnection_);
    analysisConnection_ = {};
    engine_->stopAnalyze();
    emit finished(analyzed_);
    return;
  }
  lastWinrate_ = -1.0;
  extensionCount_ = 0;
  currentNode_ = line_[index_];
  syncEngineToNode(currentNode_);
  // Give the engine a moment to apply the position commands before the timer that
  // bounds this position's analysis starts.
  delayTimer_.start(150);
}

void BatchAnalysis::startAnalysisForCurrent() {
  if (!running_ || !tree_ || !engine_ || currentNode_ < 0) return;
  const Stone side = tree_->node(currentNode_).data.blackToPlay ? Stone::Black : Stone::White;
  engine_->beginAnalyze(side, 100);
  emit progress(static_cast<int>(index_), static_cast<int>(line_.size()));
  timer_.setInterval(timePerMoveMs_);
  timer_.start();
}

void BatchAnalysis::finishPosition() {
  if (!running_ || !tree_) return;
  const int nodeId = line_[index_];
  if (lastWinrate_ < 0.0 && extensionCount_ < 2) {
    // No analysis line yet (engine still catching up); extend this position twice.
    ++extensionCount_;
    timer_.start();
    return;
  }
  if (lastWinrate_ >= 0.0) tree_->setWinrate(nodeId, lastWinrate_);
  ++analyzed_;
  ++index_;
  beginPosition();
}

void BatchAnalysis::onAnalysis(const AnalysisInfo& info) {
  if (!running_ || !tree_ || info.moves.empty()) return;
  const MoveInfo& best = info.moves.front();
  const int nodeId = line_[index_];
  const bool blackToPlay = tree_->node(nodeId).data.blackToPlay;
  lastWinrate_ = blackToPlay ? best.winrate * 100.0 : (1.0 - best.winrate) * 100.0;
}

}  // namespace lizzie
