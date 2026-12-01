#pragma once

#include <QMainWindow>

#include <memory>

#include "app/app_config.h"
#include "core/board.h"
#include "engine/analysis.h"

class QComboBox;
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
  void onStartSelectedEngine();
  void onNewGameDialog();
  void onToggleAnalyze();
  void onEngineMove();
  void onMovePlayed(int x, int y, Stone color);
  void onAnalysis(const lizzie::AnalysisInfo& info);
  void onGenmove(const QString& move);

 private:
  void createActions();
  void createMenus();
  void createToolBar();
  bool startEngine(const QString& command, int width, int height, double komi);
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
  QComboBox* engineCombo_ = nullptr;
  AppConfig config_;
  bool analyzing_ = false;
};

}  // namespace lizzie::ui
