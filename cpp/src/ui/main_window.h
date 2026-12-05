// Main window (port of the central parts of LizzieFrame).
//
// Owns the game tree (authoritative position model), the view board rendered by
// BoardRenderer, the move list / variation tree / comment / winrate docks, the
// engine instance and the dialogs (engine management, match, PK, Fox, readboard,
// tsumego, settings, theme, board editor). Every board change goes through
// applyTreeToBoard() and syncEnginePosition() so the rendered board and the
// engine position always match the tree.
#pragma once

#include <QList>
#include <QMainWindow>

#include <memory>

#include "app/app_config.h"
#include "core/board.h"
#include "core/game_info.h"
#include "core/game_tree.h"
#include "core/rules.h"
#include "core/time_control.h"
#include "engine/analysis.h"

class QComboBox;
class QLabel;
class QMenu;
class QPlainTextEdit;
class QTimer;
class QAction;

class QProcess;
namespace lizzie {
class Leelaz;
class EngineMatch;
class FoxBridge;
class BatchAnalysis;
class ReadBoardClient;
}

namespace lizzie::ui {

class BoardRenderer;
class WinrateGraph;
class FoxDialog;
class ReadBoardDialog;
class CandidateList;
class IndependentBoardDialog;
class MoveListWidget;
class VariationTreeWidget;
class FloatBoardDialog;
class GtpConsoleDialog;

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
  /** Used by the smoke test: rebuild the move list after placing stones. */
  void refreshMoveListForTest();
  /** Used by the smoke test: play through the game tree. */
  void playForTest(int x, int y, Stone color);
  void showEstimateForTest();
  void showMoveNumbersForTest();
  void showMoveRanksForTest();
  bool pasteForTest(const QString& text);
  void passForTest();
  QString resultForTest() const;
  void setAutoSaveForTest(bool enabled, const QString& dir);
  QString autoSaveForTest();
  void undoForTest();
  bool startEngineForTest(const QString& command);
  bool engineLoadedForTest() const;
  void sendEngineRawForTest(const QString& command);
  QString engineStatusForTest() const;
  void engineMoveForTest();
  void beginAnalysisForTest();
  void setPlayAgainstEngineForTest(bool enabled);
  void setAutoPlayForTest(bool enabled);
  void stopAnalysisForTest();
  bool startFoxForTest();
  quint16 foxPortForTest() const;
  void setFoxAutoPlayForTest(bool enabled);
  void flattenForTest();
  void setHandicapPositionForTest(int count);
  bool openGibForTest(const QString& path);
  void setLanguageForTest(const QString& code);
  void setTryPlayForTest(bool enabled);
  int recordMoveNumberForTest() const { return tree_.moveNumber(); }
  bool tryPlayForTest() const { return tryPlayMode_; }
  QString menuFileTextForTest() const;
  QString analysisSummaryForTest() const;
  QString pureSgfForTest() const;
  QString pureBranchForTest() const;
  QString sgfTextPure() const;
  QString sgfTextPureForPath(const std::vector<int>& path, bool includeComments = false) const;
  int candidateRowCountForTest() const;
  void forwardForTest();
  QString currentSgfForTest() const;
  /** Open an SGF file (command line / drag and drop / recent files). */
  void openSgfFile(const QString& path);
  bool applySgfText(const QString& text);
  /** Write an HTML analysis report (used by File -> Export report). */
  bool exportReportTo(const QString& path) const;

 protected:
  void closeEvent(QCloseEvent* event) override;
  void dragEnterEvent(QDragEnterEvent* event) override;
  void dropEvent(QDropEvent* event) override;

 private slots:
  void onNewGame();
  void onPass();
  void onUndo();
  void onClearBoard();
  void onLoadEngine();
  void onStopEngine();
  void onBoardSizeDialog();
  void appendEngineLog(const QString& line);
  void onStartSelectedEngine();
  void onNewGameDialog();
  void onEngineMatch();
  void onFoxDialog();
  void onFoxAiTurn(Stone color);
  void onMoveSelected(int moveNumber);
  void onNodeSelected(int nodeId);
  void onPromoteNode(int nodeId);
  void onDeleteNode(int nodeId);
  void onEditNodeComment(int nodeId);
  void onForward();
  void onManageEngines();
  void onToggleFloatBoard();
  void onEnginePk();
  void onTimeSettings();
  void onShowScore();
  void onGameInfo();
  void onBatchAnalysis();
  void startFlashAnalysis(int mode);
  void onCandidateOrder();
  bool isGomokuWin(int x, int y, Stone color) const;
  void onFlashSettings();
  void showFirstUse();
  void applyEngineParameters();
  void checkGameEnd();
  void maybeEngineReply();
  void updateMoveNumbers();
  void updateMoveRanks();
  void onResign();
  void onFlatten();
  int continueLadder();
  QString analysisSummary() const;
  QString saveAutoSgf();
  void onExportReport();
  void playStoneSound(Stone color);
  void onToggleClock();
  void onClockTick();
  void updateClockLabel();
  void onOpenSgf();
  void onOpenGib();
  void openGibPath(const QString& path);
  void onSaveSgf();
  void openSgfPath(const QString& path);
  void rememberRecent(const QString& path);
  void updateRecentMenu();
  void onChooseTheme();
  void onMatchMove(int number, Stone color, const QString& move);
  void onMatchFinished(const QString& result);
  void startMatchRound();
  void onToggleAnalyze();
  void onEngineMove();
  void onMovePlayed(int x, int y, Stone color);
  void onAnalysis(const lizzie::AnalysisInfo& info);
  void applyAnalysis(const lizzie::AnalysisInfo& info);
  void onGenmove(const QString& move);

 private:
  void createActions();
  void createMenus();
  void createBottomBar();
  void createToolBar();
  bool startEngine(const QString& command, int width, int height, double komi);
  void restartAnalysisIfNeeded();
  void updateStatus();
  void setStatus(const QString& english);
  QString coordinateFromPoint(int x, int y) const;
  /** Rebuild the view board from the tree path down to the current node. */
  void applyTreeToBoard();
  /** Replay the current tree path into the engine. */
  void syncEnginePosition();
  void refreshTreeViews();
  /** Current tree serialised as SGF text. */
  QString sgfText() const;

  Board board_{19, 19};
  GameTree tree_{19, 19};
  BoardRenderer* renderer_ = nullptr;
  std::unique_ptr<Leelaz> engine_;
  std::unique_ptr<EngineMatch> match_;
  std::unique_ptr<BatchAnalysis> batch_;
  FoxBridge* fox_ = nullptr;
  Stone foxTurn_ = Stone::Empty;
  bool foxAutoPlay_ = true;
  FoxDialog* foxDialog_ = nullptr;
  MoveListWidget* moveList_ = nullptr;
  VariationTreeWidget* variation_ = nullptr;
  FloatBoardDialog* floatBoard_ = nullptr;
  GtpConsoleDialog* consoleDialog_ = nullptr;
  QStringList engineLog_;
  lizzie::Stone editorStone_ = lizzie::Stone::Empty;
  bool alternateEditor_ = false;
  QString deleteUndoSgf_;
  QString deleteRedoSgf_;
  bool readboardLastMove_ = true;
  int matchRounds_ = 1;
  int matchesPlayed_ = 0;
  QString matchBlackName_;
  QString matchWhiteName_;
  QString matchBlackCommand_;
  QString matchWhiteCommand_;
  int matchWidth_ = 19;
  int matchHeight_ = 19;
  int matchMaxMoves_ = 400;
  double matchKomi_ = 7.5;
  QString sgfPath_;
  QMenu* recentMenu_ = nullptr;
  QLabel* statusEngine_ = nullptr;
  QLabel* statusWinrate_ = nullptr;
  QLabel* coordLabel_ = nullptr;
  CandidateList* candidates_ = nullptr;
  QList<IndependentBoardDialog*> independentBoards_;
  QLabel* statusLead_ = nullptr;
  QLabel* statusTime_ = nullptr;
  QLabel* statusInfo_ = nullptr;
  QPlainTextEdit* commentView_ = nullptr;
  lizzie::AnalysisInfo lastAnalysis_;
  lizzie::AnalysisInfo pendingAnalysis_;
  bool analysisPending_ = false;
  QAction* analyzeAction_ = nullptr;
  WinrateGraph* graph_ = nullptr;
  QComboBox* engineCombo_ = nullptr;
  AppConfig config_;
  TimeControl timeControl_;
  RuleSet ruleSet_ = RuleSet::chinese();
  lizzie::GameInfo info_;
  bool autoSave_ = false;
  bool soundEnabled_ = true;
  bool autoPlayMode_ = false;
  bool showEstimate_ = false;
  bool showMoveNumbers_ = false;
  bool branchNumbersFromOne_ = false;
  bool showAllBranchNumbers_ = false;
  bool showMoveRanks_ = false;
  int moveRanksMode_ = 3;
  bool playAgainstEngine_ = false;
  Stone engineColor_ = Stone::White;
  std::unique_ptr<ReadBoardClient> readBoard_;
  ReadBoardDialog* readBoardDialog_ = nullptr;
  QProcess* readBoardProcess_ = nullptr;
  QString autoSaveDir_;
  int marginPercent_ = 6;
  double candidateDelaySeconds_ = 0.0;
  int coordinateStyle_ = 0;
  double winrateThreshold_ = 10.0;
  double scoreThreshold_ = 1.0;
  int replayIntervalMs_ = 500;
  int graphLine_ = 0;
  bool showPvVisits_ = false;
  int pvVisitsMin_ = 0;
  bool graphHoverInfo_ = true;
  bool removeDeadInPv_ = false;
  bool pvHoverFreeze_ = false;
  int backgroundBlur_ = 0;
  bool gomoku_ = false;
  bool heatmapEnabled_ = false;
  QString flashCommand_;
  int flashMaxVisits_ = 0;
  int flashRule_ = 0;
  bool flashAutoExit_ = false;
  bool flashPreload_ = false;
  bool flashOverride_ = false;
  bool commentColor_ = false;
  bool suppressCandidates_ = false;
  bool tryPlayMode_ = false;
  bool freeHandicap_ = false;
  QString currentEngineCommand_;
  bool engineSwitchInProgress_ = false;
  int hintModeIndex_ = 2;
  QTimer* candidateDelayTimer_ = nullptr;
  int fontScalePercent_ = 100;
  int suggestionLimit_ = 5;
  int autoPlayDelayMs_ = 800;
  int analyzeIntervalMs_ = 100;
  QTimer* clockTimer_ = nullptr;
  int blackSeconds_ = 0;
  int whiteSeconds_ = 0;
  bool clockRunning_ = false;
  bool analyzing_ = false;
};

}  // namespace lizzie::ui