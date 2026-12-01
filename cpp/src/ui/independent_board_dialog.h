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

  /** Replace the board with an external position (used by the sync action). */
  void setPosition(const lizzie::BoardData& data, int width, int height);

 signals:
  void sendToMain(const lizzie::BoardData& data, int width, int height);

 private:
  void applyTree();
  void onEngineMove();
  void onAiReply(const QString& move);
  void restartAnalysis();
  void syncEngine();

  Board board_{19, 19};
  GameTree tree_{19, 19};
  BoardRenderer* renderer_ = nullptr;
  QLabel* status_ = nullptr;
  std::unique_ptr<Leelaz> engine_;
  class QPushButton* analyzeButton_ = nullptr;
  bool analyzing_ = false;
};

}  // namespace lizzie::ui
