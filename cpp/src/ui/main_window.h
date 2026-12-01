#pragma once

#include <QMainWindow>

#include <memory>

#include "core/board.h"
#include "engine/analysis.h"

class QLabel;
class QAction;

namespace lizzie {
class Leelaz;
}

namespace lizzie::ui {

class BoardRenderer;
class WinrateGraph;

/** Main window: board + menus + toolbar + live engine analysis. */
class MainWindow : public QMainWindow {
  Q_OBJECT

 public:
  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow() override;

  BoardRenderer* boardRenderer() const { return renderer_; }
  Board* board() { return &board_; }

  /** Used by the smoke test: show a fake analysis without an engine. */
  void setFakeAnalysisForTest();

 private slots:
  void onNewGame();
  void onPass();
  void onUndo();
  void onClearBoard();
  void onLoadEngine();
  void onToggleAnalyze();
  void onEngineMove();
  void onMovePlayed(int x, int y, Stone color);
  void onAnalysis(const lizzie::AnalysisInfo& info);
  void onGenmove(const QString& move);

 private:
  void createActions();
  void createMenus();
  void createToolBar();
  void restartAnalysisIfNeeded();
  void updateStatus();
  QString coordinateFromPoint(int x, int y) const;

  Board board_{19, 19};
  BoardRenderer* renderer_ = nullptr;
  std::unique_ptr<Leelaz> engine_;
  QLabel* statusEngine_ = nullptr;
  QLabel* statusWinrate_ = nullptr;
  QAction* analyzeAction_ = nullptr;
  WinrateGraph* graph_ = nullptr;
  bool analyzing_ = false;
};

}  // namespace lizzie::ui
