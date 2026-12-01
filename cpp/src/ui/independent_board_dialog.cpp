#include "ui/independent_board_dialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "engine/leelaz.h"
#include "ui/board_renderer.h"
#include "util/coordinate.h"

namespace lizzie::ui {

IndependentBoardDialog::IndependentBoardDialog(const EngineEntry& engine, QWidget* parent)
    : QDialog(parent) {
  setWindowTitle(QStringLiteral("Independent board - %1").arg(engine.name));
  resize(620, 760);

  auto* layout = new QVBoxLayout(this);
  renderer_ = new BoardRenderer(this);
  renderer_->setBoard(&board_);
  layout->addWidget(renderer_, 1);

  auto* row = new QHBoxLayout();
  auto* passButton = new QPushButton(QStringLiteral("Pass"), this);
  auto* undoButton = new QPushButton(QStringLiteral("Undo"), this);
  auto* moveButton = new QPushButton(QStringLiteral("Engine move"), this);
  auto* sendButton = new QPushButton(QStringLiteral("Send to main"), this);
  analyzeButton_ = new QPushButton(QStringLiteral("Analyze"), this);
  analyzeButton_->setCheckable(true);
  row->addWidget(passButton);
  row->addWidget(undoButton);
  row->addWidget(moveButton);
  row->addWidget(sendButton);
  row->addWidget(analyzeButton_);
  layout->addLayout(row);
  status_ = new QLabel(QStringLiteral("starting engine..."), this);
  layout->addWidget(status_);

  connect(passButton, &QPushButton::clicked, this, [this]() {
    const Stone color = tree_.blacksTurn() ? Stone::Black : Stone::White;
    tree_.pass(color);
    applyTree();
    if (engine_ && engine_->isLoaded()) engine_->playPass(color);
  });
  connect(undoButton, &QPushButton::clicked, this, [this]() {
    if (!tree_.back()) return;
    applyTree();
    if (engine_ && engine_->isLoaded()) {
      engine_->clearBoard();
      const std::vector<int> path = tree_.pathTo(tree_.currentId());
      for (std::size_t i = 1; i < path.size(); ++i) {
        const GameTree::Node& node = tree_.node(path[i]);
        if (node.pass) {
          engine_->playPass(node.color);
        } else {
          engine_->play(node.color, lizzie::pointToGtp(node.x, node.y, tree_.height()));
        }
      }
    }
  });
  connect(moveButton, &QPushButton::clicked, this, &IndependentBoardDialog::onEngineMove);
  connect(analyzeButton_, &QPushButton::toggled, this, [this](bool enabled) {
    if (!engine_ || !engine_->isLoaded()) {
      status_->setText(QStringLiteral("engine is not running"));
      analyzeButton_->setChecked(false);
      return;
    }
    analyzing_ = enabled;
    if (enabled) {
      syncEngine();
      engine_->beginAnalyze(tree_.blacksTurn() ? Stone::Black : Stone::White, 100);
    } else {
      engine_->stopAnalyze();
      renderer_->clearAnalysis();
    }
  });
  connect(sendButton, &QPushButton::clicked, this, [this]() {
    emit sendToMain(board_.data(), board_.width(), board_.height());
  });

  if (!engine.command.trimmed().isEmpty()) {
    engine_ = std::make_unique<Leelaz>(this);
    connect(engine_.get(), &Leelaz::ready, this, [this, engine]() {
      status_->setText(QStringLiteral("%1 %2").arg(engine_->engineName(), engine_->engineVersion()));
      engine_->setKomi(engine.komi);
      engine_->applyRules(RuleSet::chinese());
      syncEngine();
    });
    connect(engine_.get(), &Leelaz::genmoveReady, this, &IndependentBoardDialog::onAiReply);
    connect(engine_.get(), &Leelaz::analysis, this, [this](const AnalysisInfo& info) {
      renderer_->setAnalysis(info);
      if (!info.moves.empty()) {
        status_->setText(QStringLiteral("%1 %2% visits %3")
                             .arg(info.moves.front().move)
                             .arg(info.moves.front().winrate * 100.0, 0, 'f', 1)
                             .arg(info.moves.front().visits));
      }
    });
    if (!engine_->start(engine.command)) {
      status_->setText(QStringLiteral("failed to start engine"));
    }
  } else {
    status_->setText(QStringLiteral("no engine command"));
  }
}

IndependentBoardDialog::~IndependentBoardDialog() {
  if (engine_) engine_->stop();
}

void IndependentBoardDialog::setPosition(const BoardData& data, int width, int height) {
  tree_.setSize(width, height);
  tree_.setRootData(data);
  applyTree();
  if (renderer_) renderer_->clearAnalysis();
}

void IndependentBoardDialog::applyTree() {
  board_.resetSize(tree_.width(), tree_.height());
  const std::vector<int> path = tree_.pathTo(tree_.currentId());
  for (std::size_t i = 1; i < path.size(); ++i) {
    const GameTree::Node& node = tree_.node(path[i]);
    if (node.pass) {
      board_.pass(node.color);
    } else {
      board_.place(node.x, node.y, node.color);
    }
  }
  renderer_->setBoard(&board_);
  renderer_->update();
  restartAnalysis();
}

void IndependentBoardDialog::syncEngine() {
  if (!engine_ || !engine_->isLoaded()) return;
  engine_->clearBoard();
  engine_->setBoardSize(tree_.width(), tree_.height());
  const std::vector<int> path = tree_.pathTo(tree_.currentId());
  for (std::size_t i = 1; i < path.size(); ++i) {
    const GameTree::Node& node = tree_.node(path[i]);
    if (node.pass) {
      engine_->playPass(node.color);
    } else {
      engine_->play(node.color, lizzie::pointToGtp(node.x, node.y, tree_.height()));
    }
  }
}

void IndependentBoardDialog::restartAnalysis() {
  if (!analyzing_ || !engine_ || !engine_->isLoaded()) return;
  engine_->beginAnalyze(tree_.blacksTurn() ? Stone::Black : Stone::White, 100);
}

void IndependentBoardDialog::onEngineMove() {
  if (!engine_ || !engine_->isLoaded()) {
    status_->setText(QStringLiteral("engine is not running"));
    return;
  }
  engine_->genmove(tree_.blacksTurn() ? Stone::Black : Stone::White);
}

void IndependentBoardDialog::onAiReply(const QString& move) {
  const Stone color = tree_.blacksTurn() ? Stone::Black : Stone::White;
  const QString text = move.trimmed();
  if (text == QLatin1String("pass")) {
    tree_.pass(color);
  } else if (text == QLatin1String("resign")) {
    status_->setText(QStringLiteral("engine resigned"));
    return;
  } else if (const auto point = lizzie::gtpToPoint(text, tree_.width(), tree_.height())) {
    tree_.play(point->x(), point->y(), color);
  }
  applyTree();
  status_->setText(QStringLiteral("engine played %1").arg(text));
}

}  // namespace lizzie::ui
