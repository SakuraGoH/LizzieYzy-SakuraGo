#pragma once

#include <QDialog>

#include <memory>

#include "app/app_config.h"
#include "core/board.h"
#include "core/game_tree.h"

class QLabel;

namespace lizzie {
class Leelaz;
}

namespace lizzie::ui {

class BoardRenderer;

/** Second board with its own game tree and its own engine instance. */
class IndependentBoardDialog : public QDialog {
  Q_OBJECT

 public:
  explicit IndependentBoardDialog(const EngineEntry& engine, QWidget* parent = nullptr);
  ~IndependentBoardDialog() override;

 private:
  void applyTree();
  void onEngineMove();
  void onAiReply(const QString& move);

  Board board_{19, 19};
  GameTree tree_{19, 19};
  BoardRenderer* renderer_ = nullptr;
  QLabel* status_ = nullptr;
  std::unique_ptr<Leelaz> engine_;
};

}  // namespace lizzie::ui
