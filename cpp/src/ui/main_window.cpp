#include "ui/main_window.h"

#include "ui/lang.h"

#include <QAction>
#include <QActionGroup>
#include <QProcess>
#include <QScrollArea>
#include <QRegularExpression>
#include <QApplication>
#include <QBuffer>
#include <cmath>
#include <QClipboard>
#include <QCheckBox>
#include <QComboBox>
#include <QCursor>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QDockWidget>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QIcon>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QMimeData>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QScreen>
#include <QSettings>
#include <QShortcut>
#include <QSysInfo>
#include <QTableWidget>
#include <QSpinBox>
#include <cstdio>
#include <QDateTime>
#include <QDesktopServices>
#include <QUrl>
#include <QStatusBar>
#include <QTextStream>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QToolBar>

#include "core/scoring.h"
#include "core/gib.h"
#include "core/handicap.h"
#include "core/sgf.h"
#include "engine/batch_analysis.h"
#include "engine/engine_match.h"
#include "engine/fox_bridge.h"
#include "engine/readboard_client.h"
#include "engine/leelaz.h"
#include "ui/board_renderer.h"
#include "ui/candidate_list.h"
#include "ui/engine_match_dialog.h"
#include "ui/engine_manager_dialog.h"
#include "ui/engine_parameters_dialog.h"

#include "ui/engine_pk_dialog.h"
#include "ui/fox_dialog.h"
#include "ui/analysis_batch_dialog.h"
#include "ui/board_editor_dialog.h"

#include "ui/first_use_dialog.h"
#include "ui/gtp_console_dialog.h"
#include "ui/readboard_dialog.h"
#include "ui/independent_board_dialog.h"
#include "ui/settings_dialog.h"
#include "ui/tsumego_dialog.h"
#include "ui/float_board.h"
#include "ui/move_list.h"
#include "ui/sound.h"
#include "ui/theme.h"
#include "ui/theme_settings_dialog.h"
#include "ui/variation_tree.h"
#include "ui/winrate_graph.h"
#include "util/coordinate.h"

namespace lizzie::ui {

namespace {
/** Themes ship dark-on-transparent icons; tint them for the dark UI. */
QIcon tintedIcon(const QString& assets, const QString& name) {
  if (assets.isEmpty()) return QIcon();
  QPixmap pix(QDir(assets).filePath(name));
  if (pix.isNull()) return QIcon();
  QImage image = pix.toImage().convertToFormat(QImage::Format_ARGB32);
  for (int y = 0; y < image.height(); ++y) {
    QRgb* line = reinterpret_cast<QRgb*>(image.scanLine(y));
    for (int x = 0; x < image.width(); ++x) {
      const int alpha = qAlpha(line[x]);
      if (alpha == 0) continue;
      line[x] = qRgba(25, 25, 25, alpha);
    }
  }
  return QIcon(QPixmap::fromImage(image));
}
}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
  renderer_ = new BoardRenderer(this);
  renderer_->setBoard(&board_);
  setCentralWidget(renderer_);
  resize(820, 900);
  setWindowTitle(QStringLiteral("LizzieYzy C++"));
  setAcceptDrops(true);
  const QString iconPath =
      QDir(Theme::instance().assetsDirectory()).filePath(QStringLiteral("logo.png"));
  if (QFileInfo::exists(iconPath)) setWindowIcon(QIcon(iconPath));

  connect(renderer_, &BoardRenderer::movePlayed, this, &MainWindow::onMovePlayed);
  connect(renderer_, &BoardRenderer::capturedRegion, this, [this](const QRect& region) {
    const QPixmap shot = renderer_->grab();
    const QRect clipped = region.intersected(shot.rect());
    if (clipped.isEmpty()) return;
    QDir base(QCoreApplication::applicationDirPath());
    QDir dir(base.filePath(QStringLiteral("captureTsumeGo")));
    if (!dir.exists() && !base.mkdir(QStringLiteral("captureTsumeGo"))) return;
    const QString path = dir.filePath(QStringLiteral("tsumego_%1.png")
                                          .arg(QDateTime::currentDateTime().toString(
                                              QStringLiteral("yyyyMMdd_hhmmss"))));
    if (shot.copy(clipped).save(path, "PNG")) {
      statusWinrate_->setText(Lang::instance().t(QStringLiteral("saved %1")).arg(QFileInfo(path).fileName()));
    }
  });

  connect(renderer_, &BoardRenderer::markupAdded, this, [this](int, int, lizzie::Markup) {
    tree_.setMarkups(tree_.currentId(), renderer_->markups());
  });

  connect(renderer_, &BoardRenderer::wheelMoved, this, [this](int direction) {
    if (direction > 0) {
      if (!tree_.forward()) return;
    } else {
      if (!tree_.back()) return;
    }
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
    updateStatus();
  });

  connect(renderer_, &BoardRenderer::contextMenuRequested, this, [this](int x, int y) {
    QMenu menu(this);
    QAction* play = nullptr;
    if (board_.at(x, y) == Stone::Empty) play = menu.addAction(QStringLiteral("Play here"));
    QAction* insertBlack = menu.addAction(QStringLiteral("Insert black"));
    QAction* insertWhite = menu.addAction(QStringLiteral("Insert white"));
    QAction* addBranch = menu.addAction(QStringLiteral("Add variation as branch"));
    addBranch->setEnabled(!lastAnalysis_.moves.empty());
    QAction* pass = menu.addAction(QStringLiteral("Pass"));
    menu.addSeparator();
    QAction* undo = menu.addAction(QStringLiteral("Undo"));
    QAction* backOne = menu.addAction(QStringLiteral("Back one move"));
    QAction* forwardOne = menu.addAction(QStringLiteral("Forward one move"));
    QAction* findMove = menu.addAction(QStringLiteral("Find move..."));
    menu.addSeparator();
    QAction* editComment = menu.addAction(QStringLiteral("Edit comment..."));
    QAction* deleteMove = menu.addAction(QStringLiteral("Delete this move"));
    menu.addSeparator();
    QAction* copy = menu.addAction(QStringLiteral("Copy SGF"));
    QAction* paste = menu.addAction(QStringLiteral("Paste SGF"));
    QAction* chosen = menu.exec(QCursor::pos());
    if (!chosen) return;
    if (play && chosen == play) {
      onMovePlayed(x, y, tree_.blacksTurn() ? Stone::Black : Stone::White);
    } else if (chosen == insertBlack) {
      tree_.play(x, y, Stone::Black);
      applyTreeToBoard();
      syncEnginePosition();
      restartAnalysisIfNeeded();
      updateStatus();
    } else if (chosen == insertWhite) {
      tree_.play(x, y, Stone::White);
      applyTreeToBoard();
      syncEnginePosition();
      restartAnalysisIfNeeded();
      updateStatus();
    } else if (chosen == addBranch) {
      const QString vertex = coordinateFromPoint(x, y);
      for (const MoveInfo& move : lastAnalysis_.moves) {
        if (move.move.compare(vertex, Qt::CaseInsensitive) != 0) continue;
        for (const QString& token : move.pv) {
          const auto point = lizzie::gtpToPoint(token, board_.width(), board_.height());
          if (!point) break;
          tree_.play(point->x(), point->y(),
                     tree_.blacksTurn() ? Stone::Black : Stone::White);
        }
        applyTreeToBoard();
        syncEnginePosition();
        restartAnalysisIfNeeded();
        updateStatus();
        break;
      }
    } else if (chosen == pass) {
      onPass();
    } else if (chosen == undo) {
      onUndo();
    } else if (chosen == backOne) {
      if (!tree_.back()) return;
      applyTreeToBoard();
      syncEnginePosition();
      restartAnalysisIfNeeded();
      updateStatus();
    } else if (chosen == forwardOne) {
      onForward();
    } else if (chosen == findMove) {
      bool ok = false;
      const int target = QInputDialog::getInt(this, QStringLiteral("Find move"),
                                              QStringLiteral("Move number:"), tree_.moveNumber(),
                                              0, static_cast<int>(tree_.mainLine().size()), 1, &ok);
      if (!ok) return;
      const std::vector<int> line = tree_.mainLine();
      if (target >= 0 && target < static_cast<int>(line.size())) onNodeSelected(line[target]);
    } else if (chosen == editComment) {
      onEditNodeComment(tree_.currentId());
    } else if (chosen == deleteMove) {
      onDeleteNode(tree_.currentId());
    } else if (chosen == copy) {
      QApplication::clipboard()->setText(sgfText());
      setStatus(QStringLiteral("SGF copied to clipboard"));
    } else if (chosen == paste) {
      applySgfText(QApplication::clipboard()->text());
      setStatus(QStringLiteral("loaded record from clipboard"));
    }
  });

  statusEngine_ = new QLabel(QStringLiteral("no engine"), this);
  coordLabel_ = new QLabel(this);
  statusWinrate_ = new QLabel(QString(), this);
  statusLead_ = new QLabel(QString(), this);
  statusTime_ = new QLabel(QStringLiteral("time: none"), this);
  statusInfo_ = new QLabel(QString(), this);
  statusBar()->addWidget(statusEngine_, 1);
  statusBar()->addPermanentWidget(coordLabel_);
  statusBar()->addPermanentWidget(statusInfo_);
  statusBar()->addPermanentWidget(statusTime_);
  statusBar()->addPermanentWidget(statusLead_);
  statusBar()->addPermanentWidget(statusWinrate_);
  connect(renderer_, &BoardRenderer::hoverChanged, this, [this](const QPoint& point) {
    if (!board_.isValid(point.x(), point.y())) {
      coordLabel_->clear();
      return;
    }
    coordLabel_->setText(lizzie::pointToGtp(point.x(), point.y(), board_.width()));
  });

  createActions();
  createMenus();
  createToolBar();
  createBottomBar();

  bool configOk = false;
  config_ = AppConfig::load(AppConfig::defaultPath(), &configOk);
  config_.playPonder =
      QSettings().value(QStringLiteral("engine/ponder"), config_.playPonder).toBool();
  if (configOk && !config_.engines.isEmpty()) {
    for (const EngineEntry& entry : config_.engines) {
      engineCombo_->addItem(entry.name.isEmpty() ? entry.command : entry.name);
    }
    engineCombo_->setCurrentIndex(config_.defaultEngineIndex());
    // Switching the engine in the toolbar starts it right away (引擎快速切换).
    connect(engineCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int index) {
              if (engineSwitchInProgress_) return;
              if (index < 0 || index >= config_.engines.size()) return;
              if (!engine_ || !engine_->isLoaded()) return;
              const QString command = config_.engines.at(index).command.trimmed();
              if (command.isEmpty() || command == currentEngineCommand_) return;
              engineSwitchInProgress_ = true;
              startEngine(command, tree_.width(), tree_.height(), config_.komi);
              engineSwitchInProgress_ = false;
            });
    if (config_.boardWidth >= 2 && config_.boardHeight >= 2) {
      tree_.setSize(config_.boardWidth, config_.boardHeight);
      applyTreeToBoard();
    }
    statusEngine_->setText(Lang::instance().t(QStringLiteral("config: %1 engines")).arg(config_.engines.size()));
  } else {
    engineCombo_->addItem(QStringLiteral("(no config.txt)"));
    engineCombo_->setEnabled(false);
    if (!QCoreApplication::arguments().contains(QStringLiteral("--smoke"))) {
    QSettings startup;
    if (startup.value(QStringLiteral("openLast"), false).toBool()) {
      const QStringList recent = startup.value(QStringLiteral("recentFiles")).toStringList();
      if (!recent.isEmpty()) QTimer::singleShot(0, this, [this, recent]() { openSgfFile(recent.first()); });
    }
      QTimer::singleShot(0, this, [this]() { showFirstUse(); });
    }
  }

  auto* dock = new QDockWidget(QStringLiteral("Winrate"), this);  dock->setObjectName(QStringLiteral("winrateDock"));
  dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
  graph_ = new WinrateGraph(dock);
  dock->setWidget(graph_);
  addDockWidget(Qt::RightDockWidgetArea, dock);

  auto* moveDock = new QDockWidget(QStringLiteral("Moves"), this);
  moveDock->setObjectName(QStringLiteral("moveDock"));
  moveList_ = new MoveListWidget(moveDock);
  moveList_->setBoard(&board_);
  moveList_->setTree(&tree_);
  moveDock->setWidget(moveList_);
  addDockWidget(Qt::LeftDockWidgetArea, moveDock);
  connect(moveList_, &MoveListWidget::moveSelected, this, &MainWindow::onMoveSelected);

  auto* treeDock = new QDockWidget(QStringLiteral("Variations"), this);
  treeDock->setObjectName(QStringLiteral("variationDock"));
  variation_ = new VariationTreeWidget(treeDock);
  variation_->setTree(&tree_);
  treeDock->setWidget(variation_);
  addDockWidget(Qt::LeftDockWidgetArea, treeDock);
  connect(variation_, &VariationTreeWidget::nodeSelected, this, &MainWindow::onNodeSelected);
  connect(variation_, &VariationTreeWidget::promoteRequested, this, &MainWindow::onPromoteNode);
  connect(variation_, &VariationTreeWidget::deleteRequested, this, &MainWindow::onDeleteNode);
  connect(variation_, &VariationTreeWidget::commentRequested, this,
          &MainWindow::onEditNodeComment);

  auto* commentDock = new QDockWidget(QStringLiteral("Comment"), this);
  commentDock->setObjectName(QStringLiteral("commentDock"));
  commentView_ = new QPlainTextEdit(commentDock);
  commentView_->setReadOnly(true);
  commentDock->setWidget(commentView_);
  addDockWidget(Qt::RightDockWidgetArea, commentDock);

  auto* candidateDock = new QDockWidget(QStringLiteral("Candidates"), this);
  candidateDock->setObjectName(QStringLiteral("candidateDock"));
  candidates_ = new CandidateList(candidateDock);
  candidateDock->setWidget(candidates_);
  addDockWidget(Qt::RightDockWidgetArea, candidateDock);
  {
    const QString stored =
        QSettings().value(QStringLiteral("view/candidateOrder"), QStringLiteral("0,1,2,3,4"))
            .toString();
    QVector<int> order;
    for (const QString& part : stored.split(QLatin1Char(','))) {
      order << part.toInt();
    }
    if (order.size() == 5) candidates_->setColumnOrder(order);
  }  connect(candidates_, &CandidateList::moveActivated, this, [this](const QString& move) {
    const auto point = lizzie::gtpToPoint(move, tree_.width(), tree_.height());
    if (!point) return;
    if (board_.at(point->x(), point->y()) != Stone::Empty) return;
    onMovePlayed(point->x(), point->y(), tree_.blacksTurn() ? Stone::Black : Stone::White);
  });

  fox_ = new FoxBridge(this);
  connect(fox_, &FoxBridge::foxMove, this, [this](int x, int y, Stone color) {
    tree_.play(x, y, color);
    applyTreeToBoard();
    syncEnginePosition();
    restartAnalysisIfNeeded();
    updateStatus();
  });
  connect(fox_, &FoxBridge::ruleChanged, this, [this](int size, double komi, const QStringList&) {
    if (size >= 2) {
      tree_.setSize(size, size);
      applyTreeToBoard();
      if (engine_ && engine_->isLoaded()) {
        engine_->setBoardSize(size, size);
        engine_->setKomi(komi);
        engine_->clearBoard();
      }
    }
    statusWinrate_->setText(Lang::instance().t(QStringLiteral("fox: %1x%1, komi %2")).arg(size).arg(komi));
  });
  connect(fox_, &FoxBridge::aiTurn, this, &MainWindow::onFoxAiTurn);
  connect(fox_, &FoxBridge::gameEnded, this, [this]() {
    foxTurn_ = Stone::Empty;
    setStatus(QStringLiteral("fox: game ended"));
    saveAutoSgf();
  });
  connect(fox_, &FoxBridge::connectionChanged, this, [this](bool connected) {
    if (foxDialog_) foxDialog_->refreshState();
    statusEngine_->setText(connected ? QStringLiteral("fox: client connected")
                                     : QStringLiteral("fox: waiting for client"));
  });
  connect(fox_, &FoxBridge::log, this, [this](const QString& line) {
    if (foxDialog_) foxDialog_->appendLog(line);
  });

  QSettings settings;
  if (!settings.value(QStringLiteral("window/geometry")).toByteArray().isEmpty()) {
    restoreGeometry(settings.value(QStringLiteral("window/geometry")).toByteArray());
    restoreState(settings.value(QStringLiteral("window/state")).toByteArray());
  }
  // Do not start off-screen when the saved layout referenced a monitor that is gone.
  const QRect available = QGuiApplication::primaryScreen()
                              ? QGuiApplication::primaryScreen()->availableGeometry()
                              : QRect(0, 0, 1280, 800);
  if (!available.isEmpty() && !geometry().intersects(available)) {
    resize(available.size() * 0.85);
    move(available.center() - rect().center());
  }
  renderer_->setZoom(settings.value(QStringLiteral("view/zoom"), 1.0).toDouble());
  if (settings.value(QStringLiteral("view/onTop"), false).toBool()) {
    setWindowFlag(Qt::WindowStaysOnTopHint, true);
  }
  marginPercent_ = settings.value(QStringLiteral("view/marginPercent"), 6).toInt();
  fontScalePercent_ = settings.value(QStringLiteral("view/fontScalePercent"), 100).toInt();
  suggestionLimit_ = settings.value(QStringLiteral("view/suggestionLimit"), 5).toInt();
  autoPlayDelayMs_ = settings.value(QStringLiteral("engine/autoPlayDelay"), 800).toInt();
  candidateDelaySeconds_ = settings.value(QStringLiteral("view/candidateDelay"), 0.0).toDouble();
  coordinateStyle_ = std::clamp(settings.value(QStringLiteral("view/coordinateStyle"), 0).toInt(), 0, 4);
  winrateThreshold_ = settings.value(QStringLiteral("view/winrateThreshold"), 10.0).toDouble();
  scoreThreshold_ = settings.value(QStringLiteral("view/scoreThreshold"), 1.0).toDouble();
  replayIntervalMs_ = settings.value(QStringLiteral("view/replayInterval"), 500).toInt();
  graphLine_ = std::clamp(settings.value(QStringLiteral("view/graphLine"), 0).toInt(), 0, 2);
  if (graph_) graph_->setMode(static_cast<WinrateGraph::Mode>(graphLine_));
  showPvVisits_ = settings.value(QStringLiteral("view/showPvVisits"), false).toBool();
  pvVisitsMin_ = settings.value(QStringLiteral("view/pvVisitsMin"), 0).toInt();
  renderer_->setShowPvVisits(showPvVisits_, pvVisitsMin_);
  graphHoverInfo_ = settings.value(QStringLiteral("view/graphHover"), true).toBool();
  removeDeadInPv_ = settings.value(QStringLiteral("view/removeDeadInPv"), false).toBool();
  renderer_->setRemoveDeadStonesInPv(removeDeadInPv_);
  pvHoverFreeze_ = settings.value(QStringLiteral("view/pvHoverFreeze"), false).toBool();
  renderer_->setPvHoverFreeze(pvHoverFreeze_);
  backgroundBlur_ = settings.value(QStringLiteral("view/backgroundBlur"), 0).toInt();
  gomoku_ = settings.value(QStringLiteral("view/gomoku"), false).toBool();
  flashCommand_ = settings.value(QStringLiteral("flash/command")).toString();
  flashMaxVisits_ = settings.value(QStringLiteral("flash/maxVisits"), 0).toInt();
  flashRule_ = settings.value(QStringLiteral("flash/rules"), 0).toInt();
  flashAutoExit_ = settings.value(QStringLiteral("flash/autoExit"), false).toBool();
  flashPreload_ = settings.value(QStringLiteral("flash/preload"), false).toBool();
  flashOverride_ = settings.value(QStringLiteral("flash/override"), false).toBool();
  renderer_->setBackgroundBlur(backgroundBlur_);
  if (graph_) graph_->setShowHoverInfo(graphHoverInfo_);
  renderer_->setCoordinateStyle(static_cast<BoardRenderer::CoordinateStyle>(coordinateStyle_));
  renderer_->setMirrorX(settings.value(QStringLiteral("view/mirrorX"), false).toBool());
  renderer_->setMirrorY(settings.value(QStringLiteral("view/mirrorY"), false).toBool());
  renderer_->setShowLastMove(settings.value(QStringLiteral("view/showLastMove"), true).toBool());
  renderer_->setShowCoordinates(settings.value(QStringLiteral("view/coordinates"), true).toBool());
  renderer_->setShowSuggestions(settings.value(QStringLiteral("view/suggestions"), true).toBool());
  autoSaveDir_ = settings.value(QStringLiteral("save/dir"), QString()).toString();
  renderer_->setMarginFactor(marginPercent_ / 100.0);
  renderer_->setFontScale(fontScalePercent_ / 100.0);
  renderer_->setSuggestionLimit(suggestionLimit_);

  clockTimer_ = new QTimer(this);
  clockTimer_->setInterval(1000);
  connect(clockTimer_, &QTimer::timeout, this, &MainWindow::onClockTick);
  candidateDelayTimer_ = new QTimer(this);
  candidateDelayTimer_->setSingleShot(true);
  connect(candidateDelayTimer_, &QTimer::timeout, this, [this]() {
    suppressCandidates_ = false;
    if (!lastAnalysis_.moves.empty()) {
      renderer_->setAnalysis(lastAnalysis_);
      if (candidates_) candidates_->setAnalysis(lastAnalysis_);
      if (floatBoard_ && floatBoard_->isVisible()) {
        floatBoard_->renderer()->setAnalysis(lastAnalysis_);
      }
    }
  });
  // Keep the menu order of the original: File, View, Game, Help.
  {
    const QStringList order = {
        QStringLiteral("&File"), QStringLiteral("&View"), QStringLiteral("&Game"),
        QStringLiteral("&Analysis"), QStringLiteral("&Edit"), QStringLiteral("&Sync"),
        QStringLiteral("&Help"), QStringLiteral("&Setup")};
    const QList<QAction*> menuActions = menuBar()->actions();
    QList<QAction*> ordered;
    for (const QString& key : order) {
      for (QAction* action : menuActions) {
        if (action->text() == key) ordered << action;
      }
    }
    for (QAction* action : menuActions) {
      if (!ordered.contains(action)) ordered << action;
    }
    for (QAction* action : menuActions) menuBar()->removeAction(action);
    for (QAction* action : ordered) menuBar()->addAction(action);
  }
  const auto installShortcut = [this](const QKeySequence& key, const std::function<void()>& handler) {
    auto* shortcut = new QShortcut(key, this);
    connect(shortcut, &QShortcut::activated, this, handler);
  };
  installShortcut(QKeySequence(Qt::Key_End), [this]() {
    const std::vector<int> line = tree_.mainLine();
    if (line.empty() || !tree_.goTo(line.back())) return;
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
    updateStatus();
  });
  installShortcut(QKeySequence(Qt::Key_Home), [this]() {
    if (!tree_.goTo(0)) return;
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
    updateStatus();
  });
  installShortcut(QKeySequence(Qt::CTRL | Qt::Key_Up), [this]() {
    for (int i = 0; i < 10; ++i) {
      if (!tree_.forward(0)) break;
    }
    applyTreeToBoard();
    syncEnginePosition();
    restartAnalysisIfNeeded();
    updateStatus();
  });
  installShortcut(QKeySequence(Qt::CTRL | Qt::Key_Down), [this]() {
    for (int i = 0; i < 10; ++i) {
      const int parent = tree_.parentOf(tree_.currentId());
      if (parent < 0) break;
      tree_.goTo(parent);
    }
    applyTreeToBoard();
    syncEnginePosition();
    restartAnalysisIfNeeded();
    updateStatus();
  });
  const auto triggerEnglish = [this](const QString& english) {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == english) {
        action->trigger();
        return;
      }
    }
  };
  installShortcut(QKeySequence(Qt::Key_O),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Open SGF...")); });
  installShortcut(QKeySequence(Qt::CTRL | Qt::Key_S),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Save SGF...")); });
  installShortcut(QKeySequence(Qt::Key_S),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Save SGF...")); });
  installShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Save pure SGF (no comments)...")); });
  installShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_S),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Save pure branch SGF...")); });
  installShortcut(QKeySequence(Qt::ALT | Qt::Key_S),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Save board image...")); });
  installShortcut(QKeySequence(Qt::SHIFT | Qt::ALT | Qt::Key_S),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Save winrate graph...")); });
  installShortcut(QKeySequence(Qt::SHIFT | Qt::Key_S),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Save sub-board image...")); });
  installShortcut(QKeySequence(Qt::ALT | Qt::Key_C),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Copy sub-board image")); });
  installShortcut(QKeySequence(Qt::SHIFT | Qt::Key_C),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Copy board image")); });
  installShortcut(QKeySequence(Qt::CTRL | Qt::Key_C),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Copy SGF to clipboard")); });
  installShortcut(QKeySequence(Qt::CTRL | Qt::Key_V),
                  [triggerEnglish]() { triggerEnglish(QStringLiteral("Paste SGF from clipboard")); });  installShortcut(QKeySequence(Qt::Key_Q), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Open URL...")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::Key_C), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Show coordinates")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::Key_F), [this]() {
    const bool show = !renderer_->showSuggestions();
    renderer_->setShowSuggestions(show);
    QSettings().setValue(QStringLiteral("view/suggestions"), show);
  });
  installShortcut(QKeySequence(Qt::Key_U), [this]() {
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("candidateDock"))) {
      dock->setVisible(!dock->isVisible());
    }
  });
  installShortcut(QKeySequence(Qt::Key_M), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Move numbers")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::Key_I), [this]() { onGameInfo(); });
  installShortcut(QKeySequence(Qt::ALT | Qt::Key_N), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() ==
          QStringLiteral("Human vs engine (analyse mode)")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::Key_N), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() ==
          QStringLiteral("Human vs engine (genmove mode)")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::ALT | Qt::Key_E), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Engine vs engine")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::ALT | Qt::Key_T), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Comment panel")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::Key_Delete), [this]() { onDeleteNode(tree_.currentId()); });
  installShortcut(QKeySequence(Qt::Key_Backspace), [this]() { onDeleteNode(tree_.currentId()); });
  installShortcut(QKeySequence(Qt::Key_Space), [this]() {
    if (analyzeAction_) analyzeAction_->trigger();
  });
  installShortcut(QKeySequence(Qt::CTRL | Qt::Key_B), [this]() { startFlashAnalysis(1); });
  installShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Up), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Flip horizontally")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Down), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Flip vertically")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::ALT | Qt::Key_M), [this]() {
    showAllBranchNumbers_ = !showAllBranchNumbers_;
    QSettings().setValue(QStringLiteral("view/allBranchNumbers"), showAllBranchNumbers_);
    updateMoveNumbers();
  });
  installShortcut(QKeySequence(Qt::CTRL | Qt::Key_T), [this]() {
    commentColor_ = !commentColor_;
    if (variation_) variation_->setShowCommentColor(commentColor_);
    setStatus(commentColor_ ? QStringLiteral("comment node colours on")
                            : QStringLiteral("comment node colours off"));
  });  installShortcut(QKeySequence(Qt::Key_E), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("GTP console...")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::ALT | Qt::Key_Z), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Floating board")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::Key_Return), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Play against engine")) {
        action->trigger();
        return;
      }
    }
  });  installShortcut(QKeySequence(Qt::Key_J), [this]() {
    hintModeIndex_ = (hintModeIndex_ + 1) % 3;
    renderer_->setHintMode(static_cast<BoardRenderer::HintMode>(hintModeIndex_));
    setStatus(hintModeIndex_ == 0   ? QStringLiteral("next move hint: hidden")
              : hintModeIndex_ == 1 ? QStringLiteral("next move hint: circle only")
                                    : QStringLiteral("next move hint: full"));
  });
  installShortcut(QKeySequence(Qt::Key_R), [this]() { renderer_->startPvReplay(); });
  installShortcut(QKeySequence(Qt::Key_Slash), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Show estimate")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::CTRL | Qt::Key_W), [this]() {
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("winrateDock"))) {
      const bool floating = dock->isFloating();
      dock->setFloating(!floating);
      if (!floating) dock->resize(720, 480);
    }
  });  installShortcut(QKeySequence(Qt::Key_G), [this]() {
    renderer_->resetPvHover();
    renderer_->update();
  });  installShortcut(QKeySequence(Qt::Key_V), [this]() {
    tryPlayMode_ = !tryPlayMode_;
    if (!tryPlayMode_) {
      applyTreeToBoard();
      syncEnginePosition();
    }
    setStatus(tryPlayMode_ ? QStringLiteral("try-play mode") : QStringLiteral("try-play mode off"));
  });  installShortcut(QKeySequence(Qt::Key_N), [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Play against engine")) {
        action->trigger();
        return;
      }
    }
  });
  installShortcut(QKeySequence(Qt::ALT | Qt::Key_W), [this]() {
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("winrateDock"))) {
      dock->setVisible(!dock->isVisible());
    }
  });
  for (int n = 1; n <= 9; ++n) {
    installShortcut(QKeySequence(Qt::Key_0 + n), [this, n]() {
      renderer_->setPvCandidateIndex(renderer_->pvCandidateIndex() == n - 1 ? -1 : n - 1);
    });
  }
  installShortcut(QKeySequence(Qt::Key_BracketLeft), [this]() {
    marginPercent_ = std::max(2, marginPercent_ - 1);
    renderer_->setMarginFactor(marginPercent_ / 100.0);
    QSettings().setValue(QStringLiteral("view/marginPercent"), marginPercent_);
  });
  installShortcut(QKeySequence(Qt::Key_BracketRight), [this]() {
    marginPercent_ = std::min(12, marginPercent_ + 1);
    renderer_->setMarginFactor(marginPercent_ / 100.0);
    QSettings().setValue(QStringLiteral("view/marginPercent"), marginPercent_);
  });
  Lang::instance().localize(this);
}

MainWindow::~MainWindow() {
  if (engine_) {
    engine_->stop();
    engine_.reset();
  }
  if (fox_) fox_->close();
}

void MainWindow::applyTreeToBoard() {
  board_.resetSize(tree_.width(), tree_.height());
  board_.replaceData(tree_.node(0).data);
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
  board_.setNoCapture(gomoku_);
  renderer_->setMarkups(tree_.markups(tree_.currentId()));
  renderer_->setPassMove(tree_.node(tree_.currentId()).pass);
  renderer_->setPlayerNames(QString::fromStdString(info_.playerBlack),
                             QString::fromStdString(info_.playerWhite));
  renderer_->setHint(std::nullopt);
  updateMoveNumbers();
  updateMoveRanks();
  if (QSettings().value(QStringLiteral("view/autoSync"), false).toBool()) {
    for (IndependentBoardDialog* board : independentBoards_) {
      board->setPosition(board_.data(), board_.width(), board_.height());
    }
  }
  if (showEstimate_) renderer_->setTerritory(territoryMap(board_));
  renderer_->update();
  if (commentView_) {
    commentView_->setPlainText(QString::fromStdString(tree_.comment(tree_.currentId())));
  }
  if (moveList_) {
    moveList_->setBoard(&board_);
  moveList_->setTree(&tree_);
    moveList_->refresh();
  }
  if (variation_) variation_->refresh();
}

void MainWindow::syncEnginePosition() {
  if (!engine_ || !engine_->isLoaded()) return;
  engine_->clearBoard();
  engine_->setBoardSize(tree_.width(), tree_.height());
  const BoardData& rootData = tree_.node(0).data;
  if (rootData.blackToPlay) {
    // Positions created with the board editor are replayed as ordinary plays.
    bool hasStones = false;
    for (const Stone stone : rootData.stones) {
      if (stone != Stone::Empty) {
        hasStones = true;
        break;
      }
    }
    if (hasStones) {
      for (const Stone colour : {Stone::Black, Stone::White}) {
        for (int y = 0; y < tree_.height(); ++y) {
          for (int x = 0; x < tree_.width(); ++x) {
            const std::size_t index = static_cast<std::size_t>(y * tree_.width() + x);
            if (index < rootData.stones.size() && rootData.stones[index] == colour) {
              engine_->play(colour, coordinateFromPoint(x, y));
            }
          }
        }
      }
    }
  }
  if (!rootData.blackToPlay) {
    QStringList handicap;
    for (int y = 0; y < tree_.height(); ++y) {
      for (int x = 0; x < tree_.width(); ++x) {
        const std::size_t index = static_cast<std::size_t>(y * tree_.width() + x);
        if (index < rootData.stones.size() && rootData.stones[index] == Stone::Black) {
          handicap << coordinateFromPoint(x, y);
        }
      }
    }
    if (!handicap.isEmpty()) {
      if (freeHandicap_) {
        engine_->setFreeHandicap(handicap);
      } else {
        engine_->setFixedHandicap(handicap.size());
      }
    }
  }
  const std::vector<int> path = tree_.pathTo(tree_.currentId());
  Stone lastSent = Stone::Empty;
  for (std::size_t i = 1; i < path.size(); ++i) {
    const GameTree::Node& node = tree_.node(path[i]);
    if (lastSent != Stone::Empty && node.color == lastSent) {
      engine_->playPass(node.color == Stone::Black ? Stone::White : Stone::Black);
    }
    if (node.pass) {
      engine_->playPass(node.color);
    } else {
      engine_->play(node.color, coordinateFromPoint(node.x, node.y));
    }
    lastSent = node.color;
  }
}

void MainWindow::refreshTreeViews() {
  if (moveList_) moveList_->refresh();
  if (variation_) variation_->refresh();
}

void MainWindow::onPromoteNode(int nodeId) {
  if (!tree_.promote(nodeId)) return;
  applyTreeToBoard();
  syncEnginePosition();
  restartAnalysisIfNeeded();
  refreshTreeViews();
  setStatus(QStringLiteral("main line updated"));
}

void MainWindow::onDeleteNode(int nodeId) {
  if (nodeId == 0) return;
  const auto answer = QMessageBox::question(
      this, QStringLiteral("Delete branch"),
      QStringLiteral("Delete this branch and every variation below it?"));
  if (answer != QMessageBox::Yes) return;
  tree_.removeSubtree(nodeId);
  applyTreeToBoard();
  syncEnginePosition();
  restartAnalysisIfNeeded();
  updateStatus();
}

void MainWindow::onEditNodeComment(int nodeId) {
  bool ok = false;
  const QString text = QInputDialog::getMultiLineText(
      this, QStringLiteral("Comment"), QStringLiteral("Comment:"),
      QString::fromStdString(tree_.comment(nodeId)), &ok);
  if (!ok) return;
  tree_.setComment(nodeId, text.toStdString());
  if (variation_) variation_->refresh();
}

void MainWindow::onNodeSelected(int nodeId) {
  if (!tree_.goTo(nodeId)) return;
  applyTreeToBoard();
  syncEnginePosition();
  restartAnalysisIfNeeded();
  updateStatus();
}

QString MainWindow::coordinateFromPoint(int x, int y) const {
  return lizzie::pointToGtp(x, y, board_.height());
}

void MainWindow::createActions() {
  const QString assets = Theme::instance().assetsDirectory();
  const QIcon analyzeIcon =
      tintedIcon(assets, QStringLiteral("analyze.png"));
  analyzeAction_ = new QAction(analyzeIcon, QStringLiteral("Analyze"), this);
  analyzeAction_->setCheckable(true);
  connect(analyzeAction_, &QAction::triggered, this, &MainWindow::onToggleAnalyze);
}

void MainWindow::createMenus() {
  QMenu* fileMenu = new QMenu(QStringLiteral("&File"), this);
  QMenu* viewMenu = new QMenu(QStringLiteral("&View"), this);
  QMenu* gameMenu = new QMenu(QStringLiteral("&Game"), this);
  QMenu* analysisMenu = new QMenu(QStringLiteral("&Analysis"), this);
  QMenu* editMenu = new QMenu(QStringLiteral("&Edit"), this);
  QMenu* syncMenu = new QMenu(QStringLiteral("&Sync"), this);
  QMenu* helpMenu = new QMenu(QStringLiteral("&Help"), this);
  QMenu* setupMenu = new QMenu(QStringLiteral("&Setup"), this);
  fileMenu->addAction(QStringLiteral("New game..."), this, &MainWindow::onNewGameDialog)
      ->setShortcut(QKeySequence::New);
  fileMenu->addAction(QStringLiteral("Clear board"), this, &MainWindow::onNewGame);
  fileMenu->addSeparator();
  fileMenu->addAction(QStringLiteral("Capture tsumego..."), this, [this]() {
    renderer_->startCapture();
    setStatus(QStringLiteral("drag on the board to capture"));
  });
  fileMenu->addAction(QStringLiteral("Export report (HTML)..."), this, &MainWindow::onExportReport);
  fileMenu->addAction(QStringLiteral("Save board image..."), this, [this]() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save board image"), QStringLiteral("board.png"),
        QStringLiteral("PNG image (*.png)"));
    if (path.isEmpty()) return;
    if (renderer_->grab().save(path, "PNG")) {
      statusWinrate_->setText(Lang::instance().t(QStringLiteral("saved %1")).arg(QFileInfo(path).fileName()));
    }
  });
  fileMenu->addAction(QStringLiteral("Save sub-board image..."), this, [this]() {
    const QPixmap pix =
        (floatBoard_ && floatBoard_->isVisible()) ? floatBoard_->grab() : QPixmap();
    if (pix.isNull()) {
      setStatus(QStringLiteral("no floating board to capture"));
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save sub-board image"), QStringLiteral("subboard.png"),
        QStringLiteral("PNG image (*.png)"));
    if (path.isEmpty()) return;
    pix.save(path);
    setStatus(QStringLiteral("sub-board image saved"));
  });
  fileMenu->addAction(QStringLiteral("Copy sub-board image"), this, [this]() {
    const QPixmap pix =
        (floatBoard_ && floatBoard_->isVisible()) ? floatBoard_->grab() : QPixmap();
    if (pix.isNull()) {
      setStatus(QStringLiteral("no floating board to capture"));
      return;
    }
    QApplication::clipboard()->setPixmap(pix);
    setStatus(QStringLiteral("sub-board copied to clipboard"));
  });  fileMenu->addAction(QStringLiteral("Copy board image"), this,
                      [this]() { QApplication::clipboard()->setPixmap(renderer_->grab()); });
  fileMenu->addAction(QStringLiteral("Save winrate graph..."), this, [this]() {
    if (!graph_) return;
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save winrate graph"), QStringLiteral("winrate.png"),
        QStringLiteral("PNG image (*.png)"));
    if (path.isEmpty()) return;
    if (graph_->grab().save(path, "PNG")) {
      statusWinrate_->setText(Lang::instance().t(QStringLiteral("saved %1")).arg(QFileInfo(path).fileName()));
    }
  });
  fileMenu->addAction(QStringLiteral("Open save folder"), this, [this]() {
    const QDir base(QCoreApplication::applicationDirPath());
    const QString dir = autoSaveDir_.isEmpty() ? base.filePath(QStringLiteral("save")) : autoSaveDir_;
    QDir().mkpath(dir);
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
  });
  fileMenu->addAction(QStringLiteral("Open GIB..."), this, &MainWindow::onOpenGib);
  fileMenu->addAction(QStringLiteral("Open URL..."), this, [this]() {
    const QString url = QInputDialog::getText(this, QStringLiteral("Open URL"),
                                              QStringLiteral("SGF URL:"), QLineEdit::Normal);
    if (url.trimmed().isEmpty()) return;
    setStatus(QStringLiteral("loading SGF from URL..."));
    auto* manager = new QNetworkAccessManager(this);
    QNetworkReply* reply = manager->get(QNetworkRequest(QUrl(url.trimmed())));
    connect(reply, &QNetworkReply::finished, this, [this, reply, manager]() {
      const QByteArray body = reply->readAll();
      const bool ok = reply->error() == QNetworkReply::NoError;
      reply->deleteLater();
      manager->deleteLater();
      if (!ok || !applySgfText(QString::fromUtf8(body))) {
        setStatus(QStringLiteral("failed to load SGF from URL"));
        QMessageBox::warning(this, QStringLiteral("Open URL"),
                             Lang::instance().t(QStringLiteral("failed to load SGF from URL")));
        return;
      }
      setStatus(QStringLiteral("SGF loaded from URL"));
    });
  });  fileMenu->addAction(QStringLiteral("Open SGF..."), this, &MainWindow::onOpenSgf)
      ->setShortcut(QKeySequence::Open);
  fileMenu->addAction(QStringLiteral("Copy analysis summary"), this, [this]() {
    if (lastAnalysis_.moves.empty()) {
      setStatus(QStringLiteral("no analysis to copy"));
      return;
    }
    QApplication::clipboard()->setText(analysisSummary());
    setStatus(QStringLiteral("analysis summary copied"));
  });  fileMenu->addAction(QStringLiteral("Copy SGF to clipboard"), this, [this]() {
    QApplication::clipboard()->setText(sgfText());
    setStatus(QStringLiteral("SGF copied to clipboard"));
  });
  fileMenu->addAction(QStringLiteral("Paste SGF from clipboard"), this, [this]() {
    const QString text = QApplication::clipboard()->text().trimmed();
    if (text.isEmpty()) {
      setStatus(QStringLiteral("clipboard is empty"));
      return;
    }
    if (!applySgfText(text)) {
      QMessageBox::warning(this, QStringLiteral("SGF"),
                           QStringLiteral("The clipboard does not contain an SGF record."));
      return;
    }
    sgfPath_.clear();
    setWindowTitle(QStringLiteral("LizzieYzy C++ - pasted record"));
    setStatus(QStringLiteral("loaded record from clipboard"));
  });
  QMenu* pureMenu = fileMenu->addMenu(QStringLiteral("Save pure SGF"));
  pureMenu->addAction(QStringLiteral("Save pure SGF (no comments)..."), this, [this]() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save pure SGF"), QStringLiteral("pure.sgf"),
        QStringLiteral("SGF files (*.sgf)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    file.write(sgfTextPure().toUtf8());
    statusWinrate_->setText(Lang::instance().t(QStringLiteral("saved %1 (pure)")).arg(QFileInfo(path).fileName()));
  });
  pureMenu->addAction(QStringLiteral("Save pure SGF (with comments)..."), this, [this]() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save pure SGF (with comments)"), QStringLiteral("pure_comments.sgf"),
        QStringLiteral("SGF files (*.sgf)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    file.write(sgfTextPureForPath(tree_.mainLine(), true).toUtf8());
    statusWinrate_->setText(Lang::instance().t(QStringLiteral("saved %1 (pure)")).arg(QFileInfo(path).fileName()));
  });
  pureMenu->addAction(QStringLiteral("Save pure branch SGF..."), this, [this]() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save pure branch SGF"), QStringLiteral("branch.sgf"),
        QStringLiteral("SGF files (*.sgf)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    file.write(sgfTextPureForPath(tree_.pathTo(tree_.currentId())).toUtf8());
    statusWinrate_->setText(Lang::instance().t(QStringLiteral("saved %1 (branch)")).arg(QFileInfo(path).fileName()));
  });
  fileMenu->addAction(QStringLiteral("Save SGF..."), this, &MainWindow::onSaveSgf);
  auto* openLastAction = fileMenu->addAction(QStringLiteral("Open last game on start"));
  openLastAction->setCheckable(true);
  openLastAction->setChecked(QSettings().value(QStringLiteral("openLast"), false).toBool());
  connect(openLastAction, &QAction::toggled, this, [](bool enabled) {
    QSettings().setValue(QStringLiteral("openLast"), enabled);
  });
  fileMenu->addAction(QStringLiteral("Reload current game"), this, [this]() {
    if (!sgfPath_.isEmpty()) openSgfFile(sgfPath_);
  });
  recentMenu_ = fileMenu->addMenu(QStringLiteral("Recent"));
  updateRecentMenu();
  fileMenu->addSeparator();
  auto* autoSaveAction = fileMenu->addAction(QStringLiteral("Auto-save games"));
  autoSaveAction->setCheckable(true);
  autoSaveAction->setChecked(QSettings().value(QStringLiteral("autoSave"), false).toBool());
  connect(autoSaveAction, &QAction::toggled, this, [this](bool enabled) {
    autoSave_ = enabled;
    QSettings().setValue(QStringLiteral("autoSave"), enabled);
  });
  autoSave_ = autoSaveAction->isChecked();
  auto* soundAction = fileMenu->addAction(QStringLiteral("Sound effects"));
  soundAction->setCheckable(true);
  soundAction->setChecked(QSettings().value(QStringLiteral("sound"), true).toBool());
  connect(soundAction, &QAction::toggled, this, [this](bool enabled) {
    soundEnabled_ = enabled;
    QSettings().setValue(QStringLiteral("sound"), enabled);
  });
  soundEnabled_ = soundAction->isChecked();
  fileMenu->addAction(QStringLiteral("Theme..."), this, &MainWindow::onChooseTheme);
  fileMenu->addAction(QStringLiteral("Settings..."), this, [this]() {
    SettingsDialog::Values values;
    values.playPonder = config_.playPonder;
    values.sound = soundEnabled_;
    values.autoSave = autoSave_;
    values.showCoordinates = renderer_->showCoordinates();
    values.analyzeIntervalMs = analyzeIntervalMs_;
    values.marginPercent = marginPercent_;
    values.fontScalePercent = fontScalePercent_;
    values.suggestionLimit = suggestionLimit_;
    values.candidateDelaySeconds = candidateDelaySeconds_;
    values.coordinateStyle = coordinateStyle_;
    values.winrateThreshold = winrateThreshold_;
    values.scoreThreshold = scoreThreshold_;
    values.replayIntervalMs = replayIntervalMs_;
    values.graphLine = graphLine_;
    values.showPvVisits = showPvVisits_;
    values.pvVisitsMin = pvVisitsMin_;
    values.graphHoverInfo = graphHoverInfo_;
    values.removeDeadInPv = removeDeadInPv_;
    values.pvHoverFreeze = pvHoverFreeze_;
    values.backgroundBlur = backgroundBlur_;
    values.gomoku = gomoku_;
    values.rankMoves = QSettings().value(QStringLiteral("view/rankMoves"), 0).toInt();
    values.autoSaveDir = autoSaveDir_;
    values.autoPlayDelayMs = autoPlayDelayMs_;
    SettingsDialog dialog(values, this);
    if (dialog.exec() != QDialog::Accepted) return;
    const SettingsDialog::Values result = dialog.values();
    config_.playPonder = result.playPonder;
    soundEnabled_ = result.sound;
    autoSave_ = result.autoSave;
    renderer_->setShowCoordinates(result.showCoordinates);
    QSettings().setValue(QStringLiteral("view/coordinates"), result.showCoordinates);
    analyzeIntervalMs_ = result.analyzeIntervalMs;
    marginPercent_ = result.marginPercent;
    fontScalePercent_ = result.fontScalePercent;
    suggestionLimit_ = result.suggestionLimit;
    QSettings().setValue(QStringLiteral("view/rankMoves"), result.rankMoves);
    autoSaveDir_ = result.autoSaveDir;
    autoPlayDelayMs_ = result.autoPlayDelayMs;
    candidateDelaySeconds_ = result.candidateDelaySeconds;
    coordinateStyle_ = result.coordinateStyle;
    renderer_->setCoordinateStyle(static_cast<BoardRenderer::CoordinateStyle>(coordinateStyle_));
    QSettings().setValue(QStringLiteral("view/coordinateStyle"), coordinateStyle_);
    winrateThreshold_ = result.winrateThreshold;
    scoreThreshold_ = result.scoreThreshold;
    replayIntervalMs_ = result.replayIntervalMs;
    QSettings().setValue(QStringLiteral("view/replayInterval"), replayIntervalMs_);
    graphLine_ = result.graphLine;
    if (graph_) graph_->setMode(static_cast<WinrateGraph::Mode>(graphLine_));
    QSettings().setValue(QStringLiteral("view/graphLine"), graphLine_);
    showPvVisits_ = result.showPvVisits;
    pvVisitsMin_ = result.pvVisitsMin;
    renderer_->setShowPvVisits(showPvVisits_, pvVisitsMin_);
    QSettings().setValue(QStringLiteral("view/showPvVisits"), showPvVisits_);
    QSettings().setValue(QStringLiteral("view/pvVisitsMin"), pvVisitsMin_);
    graphHoverInfo_ = result.graphHoverInfo;
    if (graph_) graph_->setShowHoverInfo(graphHoverInfo_);
    QSettings().setValue(QStringLiteral("view/graphHover"), graphHoverInfo_);
    removeDeadInPv_ = result.removeDeadInPv;
    renderer_->setRemoveDeadStonesInPv(removeDeadInPv_);
    QSettings().setValue(QStringLiteral("view/removeDeadInPv"), removeDeadInPv_);
    pvHoverFreeze_ = result.pvHoverFreeze;
    renderer_->setPvHoverFreeze(pvHoverFreeze_);
    QSettings().setValue(QStringLiteral("view/pvHoverFreeze"), pvHoverFreeze_);
    backgroundBlur_ = result.backgroundBlur;
    renderer_->setBackgroundBlur(backgroundBlur_);
    QSettings().setValue(QStringLiteral("view/backgroundBlur"), backgroundBlur_);
    gomoku_ = result.gomoku;
    QSettings().setValue(QStringLiteral("view/gomoku"), gomoku_);
    applyTreeToBoard();
    QSettings().setValue(QStringLiteral("view/winrateThreshold"), winrateThreshold_);
    QSettings().setValue(QStringLiteral("view/scoreThreshold"), scoreThreshold_);
    updateMoveRanks();
    QSettings().setValue(QStringLiteral("view/candidateDelay"), candidateDelaySeconds_);
    QSettings().setValue(QStringLiteral("engine/autoPlayDelay"), autoPlayDelayMs_);
    renderer_->setMarginFactor(marginPercent_ / 100.0);
    updateMoveRanks();
    renderer_->setFontScale(fontScalePercent_ / 100.0);
    renderer_->setSuggestionLimit(suggestionLimit_);
    QSettings().setValue(QStringLiteral("view/marginPercent"), marginPercent_);
    QSettings().setValue(QStringLiteral("view/fontScalePercent"), fontScalePercent_);
    QSettings().setValue(QStringLiteral("view/suggestionLimit"), suggestionLimit_);
    QSettings().setValue(QStringLiteral("save/dir"), autoSaveDir_);
    QSettings().setValue(QStringLiteral("sound"), soundEnabled_);
    QSettings().setValue(QStringLiteral("autoSave"), autoSave_);
    const QString configPath = AppConfig::defaultPath();
    if (!configPath.isEmpty()) config_.saveTo(configPath);
    renderer_->update();
  });
  fileMenu->addAction(QStringLiteral("Theme settings..."), this, [this]() {    ThemeSettingsDialog dialog(this);
    connect(&dialog, &ThemeSettingsDialog::changed, this, [this]() {
      renderer_->update();
      const QString uiFont = Theme::instance().uiFontName;
      if (!uiFont.isEmpty() && uiFont != QStringLiteral("Lizzie Default")) {
        qApp->setFont(QFont(uiFont, qApp->font().pointSize()));
      }
    });
    dialog.exec();
  });
  fileMenu->addSeparator();
  fileMenu->addAction(QStringLiteral("Quit"), qApp, &QApplication::quit)
      ->setShortcut(QKeySequence::Quit);

  gameMenu->addAction(QStringLiteral("Back"), this, &MainWindow::onUndo)
      ->setShortcut(QKeySequence(Qt::Key_Left));
  gameMenu->addAction(QStringLiteral("Forward"), this, &MainWindow::onForward)
      ->setShortcut(QKeySequence(Qt::Key_Right));
  gameMenu->addSeparator();
  QMenu* rulesMenu = gameMenu->addMenu(QStringLiteral("Rules"));
  const QVector<RuleSet> ruleSets{RuleSet::chinese(), RuleSet::japanese(), RuleSet::korean(),
                                  RuleSet::aga()};
  const QString savedRule = QSettings().value(QStringLiteral("rules")).toString();
  for (const RuleSet& rules : ruleSets) {
    if (!savedRule.isEmpty() && QString::fromStdString(rules.name) == savedRule) {
      ruleSet_ = rules;
    }
    QAction* action = rulesMenu->addAction(QString::fromStdString(rules.name));
    action->setCheckable(true);
    action->setChecked(QString::fromStdString(rules.name) ==
                       QString::fromStdString(ruleSet_.name));
    connect(action, &QAction::triggered, this, [this, rules]() {
      ruleSet_ = rules;
      QSettings().setValue(QStringLiteral("rules"), QString::fromStdString(rules.name));
      if (engine_ && engine_->isLoaded()) engine_->applyRules(ruleSet_);
      statusWinrate_->setText(
          QStringLiteral("rules: %1").arg(QString::fromStdString(rules.name)));
    });
  }
  QMenu* newGameMenu = gameMenu->addMenu(QStringLiteral("New game"));
  newGameMenu->addAction(QStringLiteral("New game..."), this, &MainWindow::onNewGameDialog);
  newGameMenu->addAction(QStringLiteral("Human vs engine (analyse mode)"), this, [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->text() == QStringLiteral("Play against engine")) {
        action->setChecked(true);
        emit action->triggered(true);
        return;
      }
    }
  });
  newGameMenu->addAction(QStringLiteral("Human vs engine (genmove mode)"), this, [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->text() == QStringLiteral("Play against engine")) {
        action->setChecked(true);
        emit action->triggered(true);
        return;
      }
    }
  });
  newGameMenu->addAction(QStringLiteral("Engine vs engine"), this, [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->text() == QStringLiteral("Auto play (engine vs engine)")) {
        action->setChecked(true);
        emit action->triggered(true);
        return;
      }
    }
  });
  auto* playAction = gameMenu->addAction(QStringLiteral("Play against engine"));
  playAction->setCheckable(true);
  connect(playAction, &QAction::triggered, this, [this](bool enabled) {
    if (enabled && (!engine_ || !engine_->isLoaded())) {
      QMessageBox::information(this, QStringLiteral("Play against engine"),
                               QStringLiteral("Start an engine first."));
      return;
    }
    playAgainstEngine_ = enabled;
    statusWinrate_->setText(
        enabled ? QStringLiteral("playing against the engine (%1)")
                      .arg(engineColor_ == Stone::Black ? QStringLiteral("Black")
                                                        : QStringLiteral("White"))
                : QStringLiteral("engine play disabled"));
    maybeEngineReply();
  });
  QMenu* engineColourMenu = gameMenu->addMenu(QStringLiteral("Engine colour"));
  auto* colourGroup = new QActionGroup(this);
  colourGroup->setExclusive(true);
  const QString savedColour = QSettings().value(QStringLiteral("play/engineColour"), QStringLiteral("White")).toString();
  engineColor_ = savedColour == QLatin1String("Black") ? Stone::Black : Stone::White;
  for (const Stone colour : {Stone::Black, Stone::White}) {
    QAction* action = engineColourMenu->addAction(
        colour == Stone::Black ? QStringLiteral("Black") : QStringLiteral("White"));
    action->setCheckable(true);
    action->setChecked(colour == engineColor_);
    colourGroup->addAction(action);
    connect(action, &QAction::triggered, this, [this, colour]() {
      engineColor_ = colour;
      QSettings().setValue(QStringLiteral("play/engineColour"),
                           colour == Stone::Black ? QStringLiteral("Black")
                                                  : QStringLiteral("White"));
      maybeEngineReply();
    });
  }
  gameMenu->addAction(QStringLiteral("Game info..."), this, [this]() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Game info"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout();
    layout->addLayout(form);
    auto* blackEdit = new QLineEdit(QString::fromStdString(info_.playerBlack), &dialog);
    auto* whiteEdit = new QLineEdit(QString::fromStdString(info_.playerWhite), &dialog);
    auto* eventEdit = new QLineEdit(QString::fromStdString(info_.event), &dialog);
    auto* dateEdit = new QLineEdit(QString::fromStdString(info_.date), &dialog);
    auto* resultEdit = new QLineEdit(QString::fromStdString(info_.result), &dialog);
    auto* komiEdit = new QDoubleSpinBox(&dialog);
    komiEdit->setRange(-100.0, 100.0);
    komiEdit->setSingleStep(0.5);
    komiEdit->setValue(config_.komi);
    form->addRow(QStringLiteral("Black"), blackEdit);
    form->addRow(QStringLiteral("White"), whiteEdit);
    form->addRow(QStringLiteral("Event"), eventEdit);
    form->addRow(QStringLiteral("Date"), dateEdit);
    form->addRow(QStringLiteral("Result"), resultEdit);
    form->addRow(QStringLiteral("Komi"), komiEdit);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    info_.playerBlack = blackEdit->text().toStdString();
    info_.playerWhite = whiteEdit->text().toStdString();
    info_.event = eventEdit->text().toStdString();
    info_.date = dateEdit->text().toStdString();
    info_.result = resultEdit->text().toStdString();
    config_.komi = komiEdit->value();
    if (engine_ && engine_->isLoaded()) engine_->setKomi(config_.komi);
    updateStatus();
    setStatus(QStringLiteral("game info updated"));
  });
  gameMenu->addAction(QStringLiteral("Flatten moves (no undo)"), this, &MainWindow::onFlatten);
  gameMenu->addAction(QStringLiteral("Resign"), this, &MainWindow::onResign);
  gameMenu->addAction(QStringLiteral("Pass"), this, &MainWindow::onPass)
      ->setShortcut(QKeySequence(Qt::Key_P));
  gameMenu->addAction(QStringLiteral("Undo"), this, &MainWindow::onUndo)
      ->setShortcut(QKeySequence::Undo);
  gameMenu->addSeparator();
  gameMenu->addAction(QStringLiteral("Time settings..."), this, &MainWindow::onTimeSettings);
  gameMenu->addAction(QStringLiteral("Next variation"), this, [this]() {
    if (tree_.nextSibling()) {
      applyTreeToBoard();
      syncEnginePosition();
      updateStatus();
    }
  })->setShortcut(QKeySequence(Qt::Key_Down));
  gameMenu->addAction(QStringLiteral("Previous variation"), this, [this]() {
    const int parent = tree_.parentOf(tree_.currentId());
    if (parent < 0) return;
    const auto& children = tree_.children(parent);
    for (std::size_t i = 0; i < children.size(); ++i) {
      if (children[i] != tree_.currentId()) continue;
      if (i == 0) return;
      tree_.goTo(children[i - 1]);
      applyTreeToBoard();
      syncEnginePosition();
      updateStatus();
      return;
    }
  })->setShortcut(QKeySequence(Qt::Key_Up));
  gameMenu->addAction(QStringLiteral("Promote current line"), this, [this]() {
    tree_.promote(tree_.currentId());
    applyTreeToBoard();
    syncEnginePosition();
    restartAnalysisIfNeeded();
    refreshTreeViews();
  });
  gameMenu->addAction(QStringLiteral("Delete from here"), this, [this]() {
    onDeleteNode(tree_.currentId());
  });
  gameMenu->addAction(QStringLiteral("Edit comment..."), this,
                      [this]() { onEditNodeComment(tree_.currentId()); });
  gameMenu->addAction(QStringLiteral("Count score..."), this, &MainWindow::onShowScore);
  gameMenu->addAction(QStringLiteral("Hint (best move)"), this, [this]() {
    if (!engine_ || !engine_->isLoaded()) {
      QMessageBox::information(this, QStringLiteral("Hint"),
                               QStringLiteral("Start an engine first."));
      return;
    }
    renderer_->setHint(std::nullopt);
    engine_->beginAnalyze(tree_.blacksTurn() ? Stone::Black : Stone::White, analyzeIntervalMs_);
    setStatus(QStringLiteral("hint: analysing..."));
    QTimer::singleShot(2000, this, [this]() {
      engine_->stopAnalyze();
      if (lastAnalysis_.moves.empty()) {
        setStatus(QStringLiteral("hint: no analysis"));
        return;
      }
      const MoveInfo& best = lastAnalysis_.moves.front();
      const auto point = lizzie::gtpToPoint(best.move, tree_.width(), tree_.height());
      if (point) {
        renderer_->setHint(point);
        statusWinrate_->setText(Lang::instance().t(QStringLiteral("hint: %1 (%2%)"))
                                    .arg(best.move)
                                    .arg(best.winrate * 100.0, 0, 'f', 2));
      }
    });
  });
  auto* estimateAction = gameMenu->addAction(QStringLiteral("Show estimate"));
  estimateAction->setCheckable(true);
  connect(estimateAction, &QAction::triggered, this, [this](bool enabled) {
    showEstimate_ = enabled;
    if (enabled) {
      renderer_->setTerritory(territoryMap(board_));
      const ScoreResult score = scoreBoard(board_, config_.komi, ruleSet_.scoring);
      statusWinrate_->setText(QString::fromStdString(score.resultString()));
    } else {
      renderer_->clearTerritory();
    }
  });
  gameMenu->addAction(QStringLiteral("Game info..."), this, &MainWindow::onGameInfo);
  gameMenu->addAction(QStringLiteral("Flash analysis settings..."), this,
                      &MainWindow::onFlashSettings);  gameMenu->addAction(QStringLiteral("Flash analyse whole game"), this,
                      [this]() { startFlashAnalysis(1); });
  gameMenu->addAction(QStringLiteral("Flash analyse current branch"), this,
                      [this]() { startFlashAnalysis(0); });
  gameMenu->addAction(QStringLiteral("Flash analyse all branches"), this,
                      [this]() { startFlashAnalysis(2); });  gameMenu->addAction(QStringLiteral("Batch analysis..."), this, &MainWindow::onBatchAnalysis);
  gameMenu->addAction(QStringLiteral("Tsumego..."), this, [this]() {
    const QString dir =
        QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("captureTsumeGo"));
    TsumegoDialog dialog(dir, this);
    connect(&dialog, &TsumegoDialog::sgfSelected, this,
            [this](const QString& path) { openSgfFile(path); });
    dialog.exec();
  });
  gameMenu->addAction(QStringLiteral("Set up position..."), this, [this]() {
    BoardEditorDialog dialog(tree_.width(), tree_.height(), this);
    dialog.setInitialPosition(board_.data());
    if (dialog.exec() != QDialog::Accepted) return;
    tree_.setSize(tree_.width(), tree_.height());
    tree_.setRootData(dialog.result());
    applyTreeToBoard();
    syncEnginePosition();
    setStatus(QStringLiteral("custom position set"));
  });
  auto* autoPlayAction = gameMenu->addAction(QStringLiteral("Auto play (engine vs engine)"));
  autoPlayAction->setCheckable(true);
  connect(autoPlayAction, &QAction::triggered, this, [this](bool enabled) {
    if (enabled && (!engine_ || !engine_->isLoaded())) {
      QMessageBox::information(this, QStringLiteral("Auto play"),
                               QStringLiteral("Start an engine first."));
      return;
    }
    autoPlayMode_ = enabled;
    if (enabled) {
      engine_->stopAnalyze();
      engine_->genmove(tree_.blacksTurn() ? Stone::Black : Stone::White);
      setStatus(QStringLiteral("auto play running"));
    } else {
      setStatus(QStringLiteral("auto play stopped"));
    }
  });
  auto* clockAction = gameMenu->addAction(QStringLiteral("Start clock"));
  clockAction->setCheckable(true);
  connect(clockAction, &QAction::triggered, this, [this](bool checked) {
    if (checked && !timeControl_.enabled()) {
      setStatus(QStringLiteral("set a time control first"));
    }
    onToggleClock();
  });

  QMenu* engineMenu = gameMenu->addMenu(QStringLiteral("Engine"));
  engineMenu->addAction(QStringLiteral("Start selected engine"), this,
                        &MainWindow::onStartSelectedEngine);
  engineMenu->addAction(QStringLiteral("Manage engines..."), this, &MainWindow::onManageEngines);
  engineMenu->addAction(QStringLiteral("Batch analysis (files)..."), this, [this]() {
    if (!engine_ || !engine_->isLoaded()) {
      QMessageBox::information(this, QStringLiteral("Batch analysis"),
                               QStringLiteral("Start an engine first."));
      return;
    }
    AnalysisBatchDialog dialog(engine_.get(), this);
    dialog.exec();
    engine_->stopAnalyze();
    syncEnginePosition();
  });
  engineMenu->addAction(QStringLiteral("Read board..."), this, [this]() {
    if (!readBoard_) {
      readBoard_ = std::make_unique<ReadBoardClient>(this);
      connect(readBoard_.get(), &ReadBoardClient::boardSynced, this,
              [this](const std::vector<Stone>& stones, int width, int height) {
                tree_.setSize(width, height);
                Board scratch(width, height);
                for (int y = 0; y < height; ++y) {
                  for (int x = 0; x < width; ++x) {
                    const std::size_t index = static_cast<std::size_t>(y * width + x);
                    if (index < stones.size() && stones[index] != Stone::Empty) {
                      scratch.setStone(x, y, stones[index]);
                    }
                  }
                }
                BoardData data = scratch.data();
                if (readBoard_ && readBoard_->hasLastMove() && readboardLastMove_) {
                  data.lastX = readBoard_->lastMoveX();
                  data.lastY = readBoard_->lastMoveY();
                  data.lastColor = readBoard_->lastMoveColor();
                  // The side that just played is the marker colour; the other side moves.
                  data.blackToPlay = readBoard_->lastMoveColor() == Stone::White;
                }
                tree_.setRootData(data);
                applyTreeToBoard();
                syncEnginePosition();
                setStatus(QStringLiteral("board synchronised from readboard"));
              });
      connect(readBoard_.get(), &ReadBoardClient::ready, this,
              [this]() { setStatus(QStringLiteral("readboard ready")); });
    }
    readBoard_->disconnectFromTool();
    if (readBoardProcess_) {
      readBoardProcess_->kill();
      readBoardProcess_->waitForFinished(500);
      readBoardProcess_->deleteLater();
      readBoardProcess_ = nullptr;
    }
    if (!readBoard_->listen(0)) {
      setStatus(QStringLiteral("cannot start the readboard tool"));
      return;
    }
    const quint16 port = readBoard_->listeningPort();
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString dir = QDir(appDir).filePath(QStringLiteral("readboard"));
    readBoardProcess_ = new QProcess(this);
    // readboard.bat does "cd readboard" itself, so start it from the application directory.
    readBoardProcess_->setWorkingDirectory(appDir);
    const bool hasBat = QFileInfo::exists(QDir(dir).filePath(QStringLiteral("readboard.bat")));
    const QString exe = hasBat ? QDir(dir).filePath(QStringLiteral("readboard.bat"))
                               : QDir(dir).filePath(QStringLiteral("readboard.exe"));
    const QStringList args = {QStringLiteral("yzy"), QStringLiteral(" "),
                              QStringLiteral(" "), QStringLiteral(" "),
                              QStringLiteral("1"), QStringLiteral("cn"),
                              QString::number(port)};
    if (hasBat) {
      QStringList batArgs = {QStringLiteral("/c"), QStringLiteral("readboard\\readboard.bat")};
      batArgs += args;
      readBoardProcess_->start(QStringLiteral("cmd.exe"), batArgs);
    } else {
      readBoardProcess_->start(exe, args);
    }
    setStatus(QStringLiteral("readboard started (port %1)").arg(port));
  });
  engineMenu->addAction(QStringLiteral("Engine parameters..."), this, [this]() {
    if (!engine_ || !engine_->isLoaded()) {
      QMessageBox::information(this, QStringLiteral("Engine parameters"),
                               QStringLiteral("Start an engine first."));
      return;
    }
    QSettings settings;
    EngineParametersDialog::Values values;
    values.maxVisits = settings.value(QStringLiteral("engine/maxVisits"), 0).toInt();
    values.maxPlayouts = settings.value(QStringLiteral("engine/maxPlayouts"), 0).toInt();
    values.maxTime = settings.value(QStringLiteral("engine/maxTime"), 0.0).toDouble();
    values.pondering = settings.value(QStringLiteral("engine/ponder"), true).toBool();
    EngineParametersDialog dialog(values, this);
    if (dialog.exec() != QDialog::Accepted) return;
    const EngineParametersDialog::Values result = dialog.values();
    settings.setValue(QStringLiteral("engine/maxVisits"), result.maxVisits);
    settings.setValue(QStringLiteral("engine/maxPlayouts"), result.maxPlayouts);
    settings.setValue(QStringLiteral("engine/maxTime"), result.maxTime);
    settings.setValue(QStringLiteral("engine/ponder"), result.pondering);
    applyEngineParameters();
    setStatus(QStringLiteral("engine parameters applied"));
  });
  engineMenu->addAction(QStringLiteral("Open engine folder"), this, []() {
    const QString path = AppConfig::defaultPath();
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
  });
  auto* ponderAction = engineMenu->addAction(QStringLiteral("Ponder (analyse after moves)"));
  ponderAction->setCheckable(true);
  ponderAction->setChecked(QSettings().value(QStringLiteral("engine/ponder"), config_.playPonder).toBool());
  connect(ponderAction, &QAction::toggled, this, [this](bool enabled) {
    config_.playPonder = enabled;
    QSettings().setValue(QStringLiteral("engine/ponder"), enabled);
    if (engine_ && engine_->isLoaded()) {
      analyzing_ = enabled;
      if (analyzeAction_) analyzeAction_->setChecked(enabled);
      restartAnalysisIfNeeded();
    }
    statusWinrate_->setText(enabled ? QStringLiteral("ponder on")
                                    : QStringLiteral("ponder off"));
  });  engineMenu->addAction(QStringLiteral("Restart current engine"), this, [this]() {
    const int index = engineCombo_ ? engineCombo_->currentIndex() : -1;
    if (index < 0 || index >= config_.engines.size()) {
      QMessageBox::information(this, QStringLiteral("Restart engine"),
                               QStringLiteral("Configure an engine first."));
      return;
    }
    const EngineEntry entry = config_.engines.at(index);
    if (engine_) {
      engine_->stop();
      engine_.reset();
    }
    if (!startEngine(entry.command, tree_.width(), tree_.height(), config_.komi)) {
      statusEngine_->setText(QStringLiteral("failed to restart the engine"));
    }
  });
  engineMenu->addAction(QStringLiteral("Stop engine"), this, &MainWindow::onStopEngine);
  engineMenu->addAction(QStringLiteral("Shut down all engines"), this, [this]() {
    if (engine_) {
      engine_->stop();
      engine_.reset();
    }
    for (IndependentBoardDialog* board : independentBoards_) board->close();
    statusEngine_->setText(QStringLiteral("no engine"));
  });
  engineMenu->addAction(QStringLiteral("GTP console..."), this, [this]() {
    if (!consoleDialog_) {
      consoleDialog_ = new GtpConsoleDialog(engine_.get(), this);
    }
    consoleDialog_->setEngine(engine_.get());
    for (const QString& line : engineLog_) consoleDialog_->appendLine(line);
    consoleDialog_->show();
    consoleDialog_->raise();
    consoleDialog_->activateWindow();
  });
  engineMenu->addAction(QStringLiteral("Engine match..."), this, &MainWindow::onEngineMatch);
  engineMenu->addAction(QStringLiteral("Engine PK (batch)..."), this, &MainWindow::onEnginePk);
  engineMenu->addAction(QStringLiteral("Fox direct..."), this, &MainWindow::onFoxDialog);
  engineMenu->addAction(QStringLiteral("Load engine..."), this, &MainWindow::onLoadEngine);
  engineMenu->addAction(analyzeAction_);
  engineMenu->addAction(QStringLiteral("Play move for side to move"), this,
                        &MainWindow::onEngineMove);

  auto* floatAction = viewMenu->addAction(QStringLiteral("Floating board"));
  floatAction->setCheckable(true);
  connect(floatAction, &QAction::triggered, this, &MainWindow::onToggleFloatBoard);

  viewMenu->addAction(QStringLiteral("New independent board..."), this, [this]() {
    const int index = engineCombo_ ? engineCombo_->currentIndex() : -1;
    if (index < 0 || index >= config_.engines.size()) {
      QMessageBox::information(this, QStringLiteral("Independent board"),
                               QStringLiteral("Configure an engine first."));
      return;
    }
    auto* board = new IndependentBoardDialog(config_.engines.at(index), this);
    board->setAttribute(Qt::WA_DeleteOnClose);
    independentBoards_.append(board);
    connect(board, &QObject::destroyed, this,
            [this, board]() { independentBoards_.removeAll(board); });
    connect(board, &IndependentBoardDialog::sendToMain, this,
            [this](const BoardData& data, int width, int height) {
              tree_.setSize(width, height);
              tree_.setRootData(data);
              applyTreeToBoard();
              syncEnginePosition();
              setStatus(QStringLiteral("position pulled from sub-board"));
            });
    board->show();
  });
  QMenu* languageMenu = viewMenu->addMenu(QStringLiteral("Language"));
  auto* chineseAction = languageMenu->addAction(QStringLiteral("Chinese"));
  auto* englishAction = languageMenu->addAction(QStringLiteral("English"));
  chineseAction->setCheckable(true);
  englishAction->setCheckable(true);
  chineseAction->setChecked(Lang::instance().language() == Lang::Language::Chinese);
  englishAction->setChecked(Lang::instance().language() == Lang::Language::English);
  connect(chineseAction, &QAction::triggered, this, [this, chineseAction, englishAction]() {
    Lang::instance().setLanguage(Lang::Language::Chinese);
    Lang::instance().localize(this);
    chineseAction->setChecked(true);
    englishAction->setChecked(false);
    statusWinrate_->setText(QString::fromUtf8("界面语言：中文"));
  });
  connect(englishAction, &QAction::triggered, this, [this, chineseAction, englishAction]() {
    Lang::instance().setLanguage(Lang::Language::English);
    Lang::instance().localize(this);
    chineseAction->setChecked(false);
    englishAction->setChecked(true);
    setStatus(QStringLiteral("UI language: English"));
  });
  viewMenu->addAction(QStringLiteral("Sync position to sub-boards"), this, [this]() {
    if (independentBoards_.isEmpty()) {
      setStatus(QStringLiteral("no independent board open"));
      return;
    }
    for (IndependentBoardDialog* board : independentBoards_) {
      board->setPosition(board_.data(), board_.width(), board_.height());
    }
    statusWinrate_->setText(
        QStringLiteral("synced %1 sub-board(s)").arg(independentBoards_.size()));
  });
  auto* autoSyncAction = viewMenu->addAction(QStringLiteral("Auto-sync sub-boards"));
  autoSyncAction->setCheckable(true);
  autoSyncAction->setChecked(QSettings().value(QStringLiteral("view/autoSync"), false).toBool());
  connect(autoSyncAction, &QAction::toggled, this, [this](bool enabled) {
    QSettings().setValue(QStringLiteral("view/autoSync"), enabled);
  });  auto* flipAction = viewMenu->addAction(QStringLiteral("Flip board"));
  flipAction->setCheckable(true);
  flipAction->setChecked(QSettings().value(QStringLiteral("view/flip"), false).toBool());
  renderer_->setFlipped(flipAction->isChecked());
  connect(flipAction, &QAction::toggled, this, [this](bool enabled) {
    renderer_->setFlipped(enabled);
    QSettings().setValue(QStringLiteral("view/flip"), enabled);
  });
  auto* fullScreenAction = viewMenu->addAction(QStringLiteral("Full screen"));
  fullScreenAction->setCheckable(true);
  fullScreenAction->setShortcut(QKeySequence(Qt::Key_F11));
  connect(fullScreenAction, &QAction::toggled, this, [this](bool enabled) {
    if (enabled) {
      showFullScreen();
    } else {
      showNormal();
    }
  });
  auto* coordsAction = viewMenu->addAction(QStringLiteral("Show coordinates"));
  coordsAction->setCheckable(true);
  coordsAction->setChecked(
      QSettings().value(QStringLiteral("view/coordinates"), true).toBool());
  connect(coordsAction, &QAction::toggled, this, [this](bool enabled) {
    renderer_->setShowCoordinates(enabled);
    QSettings().setValue(QStringLiteral("view/coordinates"), enabled);
  });  auto* lastMoveAction = viewMenu->addAction(QStringLiteral("Show last move"));
  lastMoveAction->setCheckable(true);
  lastMoveAction->setChecked(
      QSettings().value(QStringLiteral("view/showLastMove"), true).toBool());
  connect(lastMoveAction, &QAction::toggled, this, [this](bool enabled) {
    renderer_->setShowLastMove(enabled);
    QSettings().setValue(QStringLiteral("view/showLastMove"), enabled);
  });  auto* flipHAction = viewMenu->addAction(QStringLiteral("Flip horizontally"));
  flipHAction->setCheckable(true);
  flipHAction->setChecked(QSettings().value(QStringLiteral("view/mirrorX"), false).toBool());
  connect(flipHAction, &QAction::toggled, this, [this](bool enabled) {
    renderer_->setMirrorX(enabled);
    QSettings().setValue(QStringLiteral("view/mirrorX"), enabled);
  });
  auto* flipVAction = viewMenu->addAction(QStringLiteral("Flip vertically"));
  flipVAction->setCheckable(true);
  flipVAction->setChecked(QSettings().value(QStringLiteral("view/mirrorY"), false).toBool());
  connect(flipVAction, &QAction::toggled, this, [this](bool enabled) {
    renderer_->setMirrorY(enabled);
    QSettings().setValue(QStringLiteral("view/mirrorY"), enabled);
  });  auto* onTopAction = viewMenu->addAction(QStringLiteral("Always on top"));
  onTopAction->setCheckable(true);
  onTopAction->setChecked(QSettings().value(QStringLiteral("view/onTop"), false).toBool());
  connect(onTopAction, &QAction::toggled, this, [this](bool enabled) {
    QSettings().setValue(QStringLiteral("view/onTop"), enabled);
    const QRect geometry = this->geometry();
    setWindowFlag(Qt::WindowStaysOnTopHint, enabled);
    show();
    setGeometry(geometry);
  });
  auto* ranksMenu = viewMenu->addMenu(QStringLiteral("Move quality marks"));
  auto* ranksGroup = new QActionGroup(this);
  ranksGroup->setExclusive(true);
  const QStringList rankLabels = {QStringLiteral("Always"), QStringLiteral("Only while playing"),
                                  QStringLiteral("Never")};
  moveRanksMode_ = QSettings().value(QStringLiteral("view/moveRanksMode"), 3).toInt();
  for (int i = 0; i < rankLabels.size(); ++i) {
    auto* rankAction = ranksMenu->addAction(rankLabels.at(i));
    rankAction->setCheckable(true);
    rankAction->setChecked(moveRanksMode_ == i);
    ranksGroup->addAction(rankAction);
    connect(rankAction, &QAction::triggered, this, [this, i]() {
      moveRanksMode_ = i;
      QSettings().setValue(QStringLiteral("view/moveRanksMode"), i);
      updateMoveRanks();
    });
  }
  showMoveRanks_ = moveRanksMode_ == 0;
  auto* pvAction = viewMenu->addAction(QStringLiteral("Show principal variation"));
  pvAction->setCheckable(true);
  pvAction->setChecked(QSettings().value(QStringLiteral("view/pv"), false).toBool());
  renderer_->setShowPv(pvAction->isChecked());
  connect(pvAction, &QAction::toggled, this, [this](bool enabled) {
    renderer_->setShowPv(enabled);
    QSettings().setValue(QStringLiteral("view/pv"), enabled);
  });
  auto* drawAction = viewMenu->addAction(QStringLiteral("Draw on board"));
  drawAction->setCheckable(true);
  connect(drawAction, &QAction::toggled, this, [this](bool enabled) {
    renderer_->setDrawMode(enabled);
    statusWinrate_->setText(enabled ? QStringLiteral("drawing on the board")
                                    : QStringLiteral("drawing mode off"));
  });
  viewMenu->addAction(QStringLiteral("Clear drawing"), this, [this]() {
    renderer_->clearDrawings();
  });  viewMenu->addAction(QStringLiteral("Candidate info order..."), this,
                      &MainWindow::onCandidateOrder);
  auto* commentAction = viewMenu->addAction(QStringLiteral("Comment panel"));
  commentAction->setCheckable(true);
  {
    auto* commentDock = findChild<QDockWidget*>(QStringLiteral("commentDock"));
    const bool visible =
        QSettings().value(QStringLiteral("view/commentPanel"), true).toBool();
    if (commentDock) commentDock->setVisible(visible);
    commentAction->setChecked(visible);
  }
  connect(commentAction, &QAction::toggled, this, [this](bool enabled) {
    if (auto* commentDock = findChild<QDockWidget*>(QStringLiteral("commentDock"))) {
      commentDock->setVisible(enabled);
    }
    QSettings().setValue(QStringLiteral("view/commentPanel"), enabled);
  });  auto* namesAction = viewMenu->addAction(QStringLiteral("Show player names"));
  namesAction->setCheckable(true);
  namesAction->setChecked(QSettings().value(QStringLiteral("view/playerNames"), false).toBool());
  renderer_->setShowPlayerNames(namesAction->isChecked());
  connect(namesAction, &QAction::toggled, this, [this](bool enabled) {
    renderer_->setShowPlayerNames(enabled);
    QSettings().setValue(QStringLiteral("view/playerNames"), enabled);
  });  auto* numbersAction = viewMenu->addAction(QStringLiteral("Move numbers"));
  numbersAction->setCheckable(true);
  numbersAction->setChecked(QSettings().value(QStringLiteral("view/moveNumbers"), false).toBool());
  showMoveNumbers_ = numbersAction->isChecked();
  auto* fromOneAction =
      viewMenu->addAction(QStringLiteral("Move numbers from 1 in branches"));
  fromOneAction->setCheckable(true);
  fromOneAction->setChecked(
      QSettings().value(QStringLiteral("view/moveNumbersFromOne"), false).toBool());
  branchNumbersFromOne_ = fromOneAction->isChecked();
  connect(fromOneAction, &QAction::toggled, this, [this](bool enabled) {
    branchNumbersFromOne_ = enabled;
    QSettings().setValue(QStringLiteral("view/moveNumbersFromOne"), enabled);
    updateMoveNumbers();
  });
  auto* allBranchAction = viewMenu->addAction(QStringLiteral("Show all move numbers in branch"));
  allBranchAction->setCheckable(true);
  allBranchAction->setChecked(
      QSettings().value(QStringLiteral("view/allBranchNumbers"), false).toBool());
  showAllBranchNumbers_ = allBranchAction->isChecked();
  connect(allBranchAction, &QAction::toggled, this, [this](bool enabled) {
    showAllBranchNumbers_ = enabled;
    QSettings().setValue(QStringLiteral("view/allBranchNumbers"), enabled);
    updateMoveNumbers();
  });  connect(numbersAction, &QAction::toggled, this, [this](bool enabled) {
    showMoveNumbers_ = enabled;
    QSettings().setValue(QStringLiteral("view/moveNumbers"), enabled);
    updateMoveNumbers();
  });
  auto* heatmapAction = viewMenu->addAction(QStringLiteral("Ownership heatmap"));
  heatmapAction->setCheckable(true);
  heatmapAction->setChecked(QSettings().value(QStringLiteral("view/heatmap"), false).toBool());
  heatmapEnabled_ = heatmapAction->isChecked();
  renderer_->setShowOwnershipHeatmap(heatmapEnabled_);
  connect(heatmapAction, &QAction::toggled, this, [this](bool enabled) {
    renderer_->setShowOwnershipHeatmap(enabled);
    QSettings().setValue(QStringLiteral("view/heatmap"), enabled);
  });
  viewMenu->addAction(QStringLiteral("Zoom in"), this, [this]() {
    renderer_->setZoom(renderer_->zoom() + 0.05);
  })->setShortcut(QKeySequence::ZoomIn);
  viewMenu->addAction(QStringLiteral("Zoom out"), this, [this]() {
    renderer_->setZoom(renderer_->zoom() - 0.05);
  })->setShortcut(QKeySequence::ZoomOut);

  QMenu* markupMenu = viewMenu->addMenu(QStringLiteral("Markup"));
  auto* group = new QActionGroup(this);
  group->setExclusive(true);
  const struct {
    const char* label;
    BoardRenderer::MarkupTool tool;
  } markupItems[] = {{"None", BoardRenderer::MarkupTool::None},
                     {"Triangle", BoardRenderer::MarkupTool::Triangle},
                     {"Square", BoardRenderer::MarkupTool::Square},
                     {"Cross", BoardRenderer::MarkupTool::Cross},
                     {"Circle", BoardRenderer::MarkupTool::Circle}};
  for (const auto& item : markupItems) {
    QAction* action = markupMenu->addAction(QString::fromLatin1(item.label));
    action->setCheckable(true);
    group->addAction(action);
    if (item.tool == BoardRenderer::MarkupTool::None) action->setChecked(true);
    connect(action, &QAction::triggered, this, [this, tool = item.tool]() {
      renderer_->setMarkupTool(tool);
      statusWinrate_->setText(tool == BoardRenderer::MarkupTool::None
                                  ? QStringLiteral("markup off")
                                  : QStringLiteral("markup on"));
    });
  }
  markupMenu->addSeparator();
  markupMenu->addAction(QStringLiteral("Clear markups"), this, [this]() {
    renderer_->clearMarkups();
    tree_.setMarkups(tree_.currentId(), MarkupMap{});
  });

  helpMenu->addAction(QStringLiteral("KataGo website"), this, []() {
    QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/lightvector/KataGo")));
  });  helpMenu->addAction(QStringLiteral("Manual"), this, []() {
    QDesktopServices::openUrl(
        QUrl(QStringLiteral("https://github.com/SakuraGoH/LizzieYzy-SakuraGo#readme")));
  });  helpMenu->addAction(QStringLiteral("Device info"), this, [this]() {
    const QString info =
        QStringLiteral("LizzieYzy C++ %1\nQt %2\n%3\n\nApplication: %4\nConfig: %5\nAssets: %6\nEngines: %7")
            .arg(QStringLiteral(LIZZIE_VERSION))
            .arg(QString::fromLatin1(qVersion()))
            .arg(QSysInfo::prettyProductName())
            .arg(QCoreApplication::applicationDirPath())
            .arg(AppConfig::defaultPath())
            .arg(Theme::instance().assetsDirectory())
            .arg(config_.engines.size());
    QMessageBox::information(this, QStringLiteral("Device info"), info);
  });  helpMenu->addAction(QStringLiteral("Keyboard shortcuts"), this, [this]() {
    const QStringList shortcuts = {
        QStringLiteral("Left / Right   previous / next move"),
        QStringLiteral("Up / Down   previous / next variation"),
        QStringLiteral("End / Home   jump to the end / start"),
        QStringLiteral("Ctrl+Up / Ctrl+Down   forward / back 10 moves"),
        QStringLiteral("Space   start / pause the analysis"),
        QStringLiteral("V   try a move"),
        QStringLiteral("P   pass"),
        QStringLiteral("C   show / hide coordinates"),
        QStringLiteral("M   show / hide move numbers"),
        QStringLiteral("Alt+M   show all move numbers in the branch"),
        QStringLiteral("U   show / hide the suggestion list"),
        QStringLiteral("F   show / hide AI suggestions on the board"),
        QStringLiteral("J   cycle the next-move hint"),
        QStringLiteral("G   refresh the hovered variation"),
        QStringLiteral("R   replay the hovered variation"),
        QStringLiteral("Alt+Z   toggle the floating board"),
        QStringLiteral("Ctrl+W   toggle the large winrate graph"),
        QStringLiteral("Ctrl+Alt+Up / Down   flip horizontally / vertically"),
        QStringLiteral("I   edit the game information"),
        QStringLiteral("Alt+T   show / hide the comment panel"),
        QStringLiteral("Ctrl+T   show / hide comment node colours"),
        QStringLiteral("E   GTP console"),
        QStringLiteral("N   play against the engine"),
        QStringLiteral("Enter   play the best move"),
        QStringLiteral("Ctrl+B   flash-analyse the whole game"),
        QStringLiteral("Alt+W   show / hide the winrate graph"),
        QStringLiteral("1-9   show the variation of the numbered candidate"),
        QStringLiteral("[ / ]   adjust the board margin"),
        QStringLiteral("Delete / Backspace   delete the current move"),
        QStringLiteral("Ctrl+Z   undo"),
        QStringLiteral("O   open SGF"),
        QStringLiteral("Ctrl+N / O / S   new / open / save"),
        QStringLiteral("Q   open an SGF URL"),
        QStringLiteral("Ctrl+Q   count score"),
    };
    QString text;
    for (const QString& line : shortcuts) {
      text += Lang::instance().t(line) + QLatin1Char('\n');
    }
    QMessageBox::information(this, QStringLiteral("Keyboard shortcuts"), text.trimmed());
  });
  helpMenu->addAction(QStringLiteral("Check for updates"), this, []() {
    QDesktopServices::openUrl(
        QUrl(QStringLiteral("https://github.com/SakuraGoH/LizzieYzy-SakuraGo/releases")));
  });  helpMenu->addAction(QStringLiteral("About"), this, [this]() {
    const QString text =
        Lang::instance().t(QStringLiteral("LizzieYzy C++ port")) + QLatin1Char('\n') +
        Lang::instance().t(QStringLiteral("Version")) + QLatin1Char(' ') +
        QStringLiteral(LIZZIE_VERSION) + QStringLiteral("\nGPL-3.0\n") +
        Lang::instance().t(QStringLiteral("Source:")) + QLatin1Char(' ') +
        QStringLiteral("https://github.com/SakuraGoH/LizzieYzy-SakuraGo");
    QMessageBox::about(this, QStringLiteral("About"), text);
  });

  {
    const auto findAction = [this](const QString& english) -> QAction* {
      for (QAction* action : findChildren<QAction*>()) {
        if (action->text() == english) return action;
      }
      return nullptr;
    };
    const auto add = [&findAction](QMenu* menu, const QString& english) {
      if (QAction* action = findAction(english)) menu->addAction(action);
    };
    analysisMenu->addAction(QStringLiteral("Flash analyse whole game"), this,
                            [this]() { startFlashAnalysis(1); });
    analysisMenu->addAction(QStringLiteral("Flash analyse current branch"), this,
                            [this]() { startFlashAnalysis(0); });
    analysisMenu->addAction(QStringLiteral("Flash analyse all branches"), this,
                            [this]() { startFlashAnalysis(2); });
    analysisMenu->addAction(QStringLiteral("Flash analysis settings..."), this,
                            &MainWindow::onFlashSettings);
    analysisMenu->addAction(QStringLiteral("Batch analysis..."), this,
                            &MainWindow::onBatchAnalysis);
    analysisMenu->addAction(QStringLiteral("Show estimate"), this, [this]() {
      for (QAction* action : findChildren<QAction*>()) {
        if (action->property("_lizzie_en").toString() == QStringLiteral("Show estimate")) {
          action->trigger();
          return;
        }
      }
    });
    editMenu->addAction(QStringLiteral("Undo"), this, &MainWindow::onUndo);
    editMenu->addAction(QStringLiteral("Forward"), this, &MainWindow::onForward);
    editMenu->addAction(QStringLiteral("Pass"), this, &MainWindow::onPass);
    editMenu->addAction(QStringLiteral("Delete current move"), this,
                        [this]() { onDeleteNode(tree_.currentId()); });
    editMenu->addAction(QStringLiteral("Edit comment..."), this,
                        [this]() { onEditNodeComment(tree_.currentId()); });
    editMenu->addAction(QStringLiteral("Game info..."), this, &MainWindow::onGameInfo);
    add(syncMenu, QStringLiteral("Read board..."));
    add(setupMenu, QStringLiteral("Settings..."));
    add(setupMenu, QStringLiteral("Theme..."));
    add(setupMenu, QStringLiteral("Theme settings..."));
    add(setupMenu, QStringLiteral("Engine parameters..."));
    add(setupMenu, QStringLiteral("Time settings..."));
    setupMenu->addAction(QStringLiteral("Board size..."), this,
                         &MainWindow::onBoardSizeDialog);
  }
  analysisMenu->setEnabled(true);
  analysisMenu->menuAction()->setEnabled(true);
  for (QAction* action : analysisMenu->actions()) action->setEnabled(true);
  // ---- Menu parity with the Java build (Menu.java) ----
  const auto triggerMenuAction = [this](const QString& english) {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == english || action->text() == english) {
        action->trigger();
        return;
      }
    }
  };

  QMenu* panelsMenu = viewMenu->addMenu(QStringLiteral("Panels"));
  const struct { const char* object; const char* label; } panelDocks[] = {
      {"candidateDock", "Candidates"}, {"variationDock", "Variations"},
      {"commentDock", "Comment"},      {"winrateDock", "Winrate graph"},
      {"moveDock", "Move list"}};
  for (const auto& panel : panelDocks) {
    auto* dock = findChild<QDockWidget*>(QString::fromLatin1(panel.object));
    QAction* action = panelsMenu->addAction(QString::fromLatin1(panel.label));
    action->setCheckable(true);
    action->setChecked(dock && dock->isVisible());
    const QString object = QString::fromLatin1(panel.object);
    connect(action, &QAction::toggled, this, [this, object](bool shown) {
      if (auto* target = findChild<QDockWidget*>(object)) target->setVisible(shown);
    });
  }
  auto* autoPlayMenuAction = viewMenu->addAction(QStringLiteral("Automatically play"));
  autoPlayMenuAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_A));
  connect(autoPlayMenuAction, &QAction::triggered, this,
          [triggerMenuAction]() { triggerMenuAction(QStringLiteral("Auto play (engine vs engine)")); });
  viewMenu->addAction(QStringLiteral("Main interface settings..."), this,
                      [triggerMenuAction]() { triggerMenuAction(QStringLiteral("Settings...")); });

  analysisMenu->addAction(QStringLiteral("Start / stop analysis"), this, [this]() {
    if (analyzeAction_) analyzeAction_->trigger();
  });
  analysisMenu->addAction(QStringLiteral("Tsumego..."), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Tsumego..."));
  });
  analysisMenu->addAction(QStringLiteral("Capture tsumego..."), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Capture tsumego..."));
  });
  analysisMenu->addAction(QStringLiteral("Auto analyse"), this, [this]() {
    if (analyzeAction_) analyzeAction_->trigger();
  });
  analysisMenu->addAction(QStringLiteral("Clear analysis (this move)"), this, [this]() {
    renderer_->clearAnalysis();
    if (candidates_) candidates_->clear();
    setStatus(QStringLiteral("analysis cleared"));
  });

  editMenu->addAction(QStringLiteral("Clear board"), this, &MainWindow::onNewGame);
  editMenu->addAction(QStringLiteral("Return to main branch"), this, [this]() {
    const std::vector<int> line = tree_.mainLine();
    if (line.empty()) return;
    tree_.goTo(line.back());
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
  });
  editMenu->addAction(QStringLiteral("Jump to first move"), this, [this]() {
    tree_.goTo(0);
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
  });
  editMenu->addAction(QStringLiteral("Jump to last move"), this, [this]() {
    const std::vector<int> line = tree_.mainLine();
    if (line.empty()) return;
    tree_.goTo(line.back());
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
  });
  editMenu->addAction(QStringLiteral("Delete move"), this,
                      [this]() { onDeleteNode(tree_.currentId()); });
  editMenu->addAction(QStringLiteral("Edit game info..."), this, &MainWindow::onGameInfo);
  editMenu->addAction(QStringLiteral("Board size..."), this, &MainWindow::onBoardSizeDialog);
  editMenu->addAction(QStringLiteral("Flip horizontally"), this,
                      [triggerMenuAction]() { triggerMenuAction(QStringLiteral("Flip horizontally")); });
  editMenu->addAction(QStringLiteral("Flip vertically"), this,
                      [triggerMenuAction]() { triggerMenuAction(QStringLiteral("Flip vertically")); });

  QMenu* continueMenu = gameMenu->addMenu(QStringLiteral("Continue against AI"));
  continueMenu->addAction(QStringLiteral("Continue as Black (AI White)"), this, [this]() {
    engineColor_ = Stone::White;
    playAgainstEngine_ = true;
    maybeEngineReply();
  });
  continueMenu->addAction(QStringLiteral("Continue as White (AI Black)"), this, [this]() {
    engineColor_ = Stone::Black;
    playAgainstEngine_ = true;
    maybeEngineReply();
  });
  gameMenu->addAction(QStringLiteral("Stop human vs engine"), this, [this]() {
    playAgainstEngine_ = false;
    setStatus(QStringLiteral("human vs engine stopped"));
  });
  auto* bestMoveAction = gameMenu->addAction(QStringLiteral("Play best move"), this,
                                             &MainWindow::onEngineMove);
  bestMoveAction->setShortcut(QKeySequence(Qt::Key_Comma));

  setupMenu->addAction(QStringLiteral("Manage engines..."), this, &MainWindow::onManageEngines);
  QMenu* engineRulesMenu = setupMenu->addMenu(QStringLiteral("Engine rules (KataGo)"));
  for (const RuleSet& rules : ruleSets) {
    QAction* action = engineRulesMenu->addAction(QString::fromStdString(rules.name));
    action->setCheckable(true);
    action->setChecked(QString::fromStdString(rules.name) == QString::fromStdString(ruleSet_.name));
    connect(action, &QAction::triggered, this, [this, rules]() {
      ruleSet_ = rules;
      QSettings().setValue(QStringLiteral("rules"), QString::fromStdString(rules.name));
      if (engine_ && engine_->isLoaded()) engine_->applyRules(ruleSet_);
      setStatus(QStringLiteral("rules changed"));
    });
  }
  QMenu* languageMenu2 = setupMenu->addMenu(QStringLiteral("Language"));
  languageMenu2->addAction(chineseAction);
  languageMenu2->addAction(englishAction);

  fileMenu->addAction(QStringLiteral("Force quit"), qApp, &QApplication::quit);

  // ---- Parity batch 2: file organisation, view settings, analysis, setup ----
  const auto moveMenuActions = [this](QMenu* from, QMenu* to, const QStringList& names) {
    if (!from || !to) return;
    for (QAction* action : from->actions()) {
      const QString english = action->property("_lizzie_en").toString();
      if (names.contains(english) || names.contains(action->text())) {
        from->removeAction(action);
        to->addAction(action);
      }
    }
  };
  QMenu* moreSaveMenu = fileMenu->addMenu(QStringLiteral("More save"));
  moveMenuActions(fileMenu, moreSaveMenu,
                  {QStringLiteral("Save board image..."), QStringLiteral("Save sub-board image..."),
                   QStringLiteral("Copy sub-board image"), QStringLiteral("Copy board image"),
                   QStringLiteral("Save winrate graph...")});
  fileMenu->addAction(QStringLiteral("Archive and load..."), this, [this]() {
    const QDir base(QCoreApplication::applicationDirPath());
    const QString dir =
        autoSaveDir_.isEmpty() ? base.filePath(QStringLiteral("save")) : autoSaveDir_;
    QDir().mkpath(dir);
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
  });
  fileMenu->addAction(QStringLiteral("Restore auto-saved game"), this, [this]() {
    const QStringList recent = QSettings().value(QStringLiteral("recentFiles")).toStringList();
    if (recent.isEmpty()) {
      setStatus(QStringLiteral("no auto-saved game"));
      return;
    }
    openSgfFile(recent.first());
  });

  QMenu* positionMenu = viewMenu->addMenu(QStringLiteral("Main board position"));
  positionMenu->addAction(QStringLiteral("Move left ([)"), this, [this]() {
    marginPercent_ = std::max(2, marginPercent_ - 1);
    renderer_->setMarginFactor(marginPercent_ / 100.0);
    renderer_->update();
    QSettings().setValue(QStringLiteral("view/marginPercent"), marginPercent_);
  });
  positionMenu->addAction(QStringLiteral("Move right (])"), this, [this]() {
    marginPercent_ = std::min(12, marginPercent_ + 1);
    renderer_->setMarginFactor(marginPercent_ / 100.0);
    renderer_->update();
    QSettings().setValue(QStringLiteral("view/marginPercent"), marginPercent_);
  });

  QMenu* numbersMenu = viewMenu->addMenu(QStringLiteral("Move numbers"));
  moveMenuActions(viewMenu, numbersMenu,
                  {QStringLiteral("Move numbers"),
                   QStringLiteral("Move numbers from 1 in branches"),
                   QStringLiteral("Show all move numbers in branch")});

  QMenu* suggestionMenu = viewMenu->addMenu(QStringLiteral("Suggestion info"));
  moveMenuActions(viewMenu, suggestionMenu, {QStringLiteral("Candidate info order...")});
  suggestionMenu->addAction(QStringLiteral("Replay interval..."), this, [this, triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Settings..."));
  });

  QMenu* hintMenu = viewMenu->addMenu(QStringLiteral("Next move hint"));
  const struct { const char* label; int mode; } hintModes[] = {
      {"Hint: hidden", 0}, {"Hint: circle only", 1}, {"Hint: all candidates", 2}};
  for (const auto& item : hintModes) {
    QAction* action = hintMenu->addAction(QString::fromLatin1(item.label));
    action->setCheckable(true);
    action->setChecked(hintModeIndex_ == item.mode);
    connect(action, &QAction::triggered, this, [this, mode = item.mode]() {
      hintModeIndex_ = mode;
      renderer_->setHintMode(static_cast<BoardRenderer::HintMode>(hintModeIndex_));
      renderer_->update();
      setStatus(QStringLiteral("next move hint changed"));
    });
  }

  QMenu* graphMenu = viewMenu->addMenu(QStringLiteral("Winrate graph settings"));
  const struct { const char* label; int mode; } graphModes[] = {
      {"Winrate line", 0}, {"Score lead line", 1}, {"Winrate and score", 2}};
  for (const auto& item : graphModes) {
    QAction* action = graphMenu->addAction(QString::fromLatin1(item.label));
    action->setCheckable(true);
    action->setChecked(graphLine_ == item.mode);
    connect(action, &QAction::triggered, this, [this, mode = item.mode]() {
      graphLine_ = mode;
      if (graph_) graph_->setMode(static_cast<WinrateGraph::Mode>(mode));
      QSettings().setValue(QStringLiteral("view/graphLine"), mode);
      setStatus(QStringLiteral("graph mode changed"));
    });
  }

  QMenu* layoutMenu = viewMenu->addMenu(QStringLiteral("Interface mode"));
  layoutMenu->addAction(QStringLiteral("Default mode (Alt+1)"), this, [this]() {
    const QStringList docks = {QStringLiteral("candidateDock"), QStringLiteral("variationDock"),
                               QStringLiteral("commentDock"), QStringLiteral("winrateDock"),
                               QStringLiteral("moveDock")};
    for (const QString& name : docks) {
      if (auto* dock = findChild<QDockWidget*>(name)) dock->setVisible(true);
    }
  });
  layoutMenu->addAction(QStringLiteral("Classic mode (Alt+2)"), this, [this]() {
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("commentDock")))
      dock->setVisible(false);
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("candidateDock")))
      dock->setVisible(true);
  });
  layoutMenu->addAction(QStringLiteral("Minimal mode (Alt+3)"), this, [this]() {
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("candidateDock")))
      dock->setVisible(false);
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("commentDock")))
      dock->setVisible(false);
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("moveDock")))
      dock->setVisible(false);
  });

  analysisMenu->addAction(QStringLiteral("Super hawk eye"), this, [this]() {
    heatmapEnabled_ = true;
    QSettings().setValue(QStringLiteral("view/heatmap"), true);
    renderer_->setShowOwnershipHeatmap(true);
    if (engine_ && engine_->isLoaded()) engine_->setAnalyzeOwnership(true);
    startFlashAnalysis(2);
  });
  analysisMenu->addAction(QStringLiteral("Clear Lizzie cache (global)"), this, [this]() {
    renderer_->clearAnalysis();
    if (candidates_) candidates_->clear();
    lastAnalysis_ = AnalysisInfo{};
    setStatus(QStringLiteral("Lizzie cache cleared"));
  });

  setupMenu->addAction(QStringLiteral("Initialise settings..."), this, [this]() {
    if (QMessageBox::question(this, QStringLiteral("Initialise settings"),
                              QStringLiteral("Reset all settings to defaults?")) !=
        QMessageBox::Yes) {
      return;
    }
    QSettings settings;
    settings.clear();
    settings.sync();
    setStatus(QStringLiteral("settings reset; restart to apply"));
  });
  setupMenu->addAction(QStringLiteral("Interface font size..."), this, [this]() {
    bool ok = false;
    const int size = QInputDialog::getInt(this, QStringLiteral("Interface font size"),
                                          QStringLiteral("Point size"), qApp->font().pointSize(),
                                          7, 24, 1, &ok);
    if (!ok) return;
    QFont font = qApp->font();
    font.setPointSize(size);
    qApp->setFont(font);
    QSettings().setValue(QStringLiteral("ui/fontSize"), size);
  });
  setupMenu->addAction(QStringLiteral("Interface appearance..."), this,
                       [this]() { onChooseTheme(); });

  // ---- Parity batch 3: game control, edit branches, help, engine settings ----
  const auto setActionChecked = [this](const QString& english, bool checked) {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == english || action->text() == english) {
        action->setChecked(checked);
        emit action->triggered(checked);
        return;
      }
    }
  };
  gameMenu->addAction(QStringLiteral("Set AI time..."), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Time settings..."));
  });
  gameMenu->addAction(QStringLiteral("Stop engine game"), this, [setActionChecked]() {
    setActionChecked(QStringLiteral("Auto play (engine vs engine)"), false);
  });
  gameMenu->addAction(QStringLiteral("Pause / continue engine game"), this, [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() ==
              QStringLiteral("Auto play (engine vs engine)") ||
          action->text() == QStringLiteral("Auto play (engine vs engine)")) {
        action->trigger();
        return;
      }
    }
  });
  gameMenu->addAction(QStringLiteral("Intervene engine game"), this, [setActionChecked]() {
    setActionChecked(QStringLiteral("Auto play (engine vs engine)"), false);
  });

  editMenu->addAction(QStringLiteral("Delete branch"), this, [this]() {
    onDeleteNode(tree_.currentId());
  });
  editMenu->addAction(QStringLiteral("Reset interface position"), this, [this]() {
    marginPercent_ = 6;
    renderer_->setMarginFactor(0.06);
    renderer_->update();
    QSettings().setValue(QStringLiteral("view/marginPercent"), 6);
    setStatus(QStringLiteral("interface position reset"));
  });

  helpMenu->addAction(QStringLiteral("Introduction"), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Manual"));
  });
  helpMenu->addAction(QStringLiteral("About"), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("About"));
  });

  setupMenu->addAction(QStringLiteral("Engine parameters..."), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Engine parameters..."));
  });
  setupMenu->addAction(QStringLiteral("Theme..."), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Theme..."));
  });

  analysisMenu->addAction(QStringLiteral("Batch analysis progress"), this, [this]() {
    setStatus(QStringLiteral("batch analysis progress is shown while it runs"));
  });

  // ---- Parity batch 4: board editor and delete history ----
  QMenu* editorMenu = editMenu->addMenu(QStringLiteral("Add stones"));
  auto* addBlackAction = editorMenu->addAction(QStringLiteral("Add black stones"));
  auto* addWhiteAction = editorMenu->addAction(QStringLiteral("Add white stones"));
  auto* alternateAction = editorMenu->addAction(QStringLiteral("Alternating moves"));
  auto* editorGroup = new QActionGroup(this);
  editorGroup->setExclusive(true);
  for (QAction* action : {addBlackAction, addWhiteAction}) {
    action->setCheckable(true);
    editorGroup->addAction(action);
  }
  alternateAction->setCheckable(true);
  connect(addBlackAction, &QAction::triggered, this, [this](bool on) {
    editorStone_ = on ? Stone::Black : Stone::Empty;
    setStatus(on ? QStringLiteral("click the board to add black stones")
                 : QStringLiteral("board editor off"));
  });
  connect(addWhiteAction, &QAction::triggered, this, [this](bool on) {
    editorStone_ = on ? Stone::White : Stone::Empty;
    setStatus(on ? QStringLiteral("click the board to add white stones")
                 : QStringLiteral("board editor off"));
  });
  connect(alternateAction, &QAction::toggled, this,
          [this](bool on) { alternateEditor_ = on; });

  editMenu->addAction(QStringLiteral("Undo delete"), this, [this]() {
    if (deleteUndoSgf_.isEmpty()) {
      setStatus(QStringLiteral("nothing to restore"));
      return;
    }
    applySgfText(deleteUndoSgf_);
    setStatus(QStringLiteral("delete undone"));
  });
  editMenu->addAction(QStringLiteral("Redo delete"), this, [this]() {
    if (deleteRedoSgf_.isEmpty()) {
      setStatus(QStringLiteral("nothing to redo"));
      return;
    }
    applySgfText(deleteRedoSgf_);
    setStatus(QStringLiteral("delete redone"));
  });

  // ---- Parity batch 5: toolbars, coordinates, KataGo view, sync options ----
  QMenu* toolbarsMenu = viewMenu->addMenu(QStringLiteral("Toolbars"));
  for (const QString& object : {QStringLiteral("mainToolBar"), QStringLiteral("bottomToolBar")}) {
    auto* bar = findChild<QToolBar*>(object);
    QAction* action = toolbarsMenu->addAction(
        object == QStringLiteral("mainToolBar") ? QStringLiteral("Top toolbar")
                                                : QStringLiteral("Bottom toolbar"));
    action->setCheckable(true);
    action->setChecked(bar && bar->isVisible());
    connect(action, &QAction::toggled, this, [bar](bool shown) {
      if (bar) bar->setVisible(shown);
    });
  }
  QMenu* coordsMenu2 = viewMenu->addMenu(QStringLiteral("Coordinates"));
  moveMenuActions(viewMenu, coordsMenu2, {QStringLiteral("Show coordinates")});
  QMenu* kataMenu = viewMenu->addMenu(QStringLiteral("KataGo settings"));
  kataMenu->addAction(QStringLiteral("Score display"), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Show estimate"));
  });
  kataMenu->addAction(QStringLiteral("Kata estimate"), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Show estimate"));
  });

  editMenu->addAction(QStringLiteral("Jump to next branch"), this, [this]() {
    if (!tree_.nextSibling()) return;
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
  });

  syncMenu->addAction(QStringLiteral("Read board options..."), this, [this]() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Read board options"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* recognize = new QCheckBox(QStringLiteral("Recognise the last move"), &dialog);
    recognize->setChecked(readboardLastMove_);
    auto* lastMove = new QCheckBox(QStringLiteral("Always go to the last move"), &dialog);
    lastMove->setChecked(true);
    layout->addWidget(recognize);
    layout->addWidget(lastMove);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    readboardLastMove_ = recognize->isChecked();
    QSettings().setValue(QStringLiteral("readboard/recogniseLastMove"), readboardLastMove_);
  });
  syncMenu->addAction(QStringLiteral("Yike live"), this, []() {
    QDesktopServices::openUrl(QUrl(QStringLiteral("https://www.yikeweiqi.com")));
  });
  syncMenu->addAction(QStringLiteral("Yike lobby"), this, []() {
    QDesktopServices::openUrl(QUrl(QStringLiteral("https://www.yikeweiqi.com")));
  });
  syncMenu->addAction(QStringLiteral("Fox kifu"), this, []() {
    QDesktopServices::openUrl(QUrl(QStringLiteral("https://www.foxwq.com")));
  });

  // ---- Parity batch 6: remaining original entries ----
  fileMenu->addAction(QStringLiteral("Copy main board to clipboard"), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Copy board image"));
  });
  fileMenu->addAction(QStringLiteral("Copy sub-board to clipboard"), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Copy sub-board image"));
  });
  editMenu->addAction(QStringLiteral("Set as main branch"), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Promote current line"));
  });
  analysisMenu->addAction(QStringLiteral("Pure network"), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Ownership heatmap"));
  });
  syncMenu->addAction(QStringLiteral("Read board (simple)"), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("Read board..."));
  });
  setupMenu->addAction(soundAction);
  // ---- Parity batch 7: remove non-original entries, deduplicate ----
  const auto removeMenuEntries = [](QMenu* menu, const QStringList& names) {
    if (!menu) return;
    for (QAction* action : menu->actions()) {
      const QString english = action->property("_lizzie_en").toString();
      if (names.contains(english) || names.contains(action->text())) menu->removeAction(action);
    }
  };
  removeMenuEntries(fileMenu,
                    {QStringLiteral("Clear board"), QStringLiteral("Capture tsumego..."),
                     QStringLiteral("Export report (HTML)..."),
                     QStringLiteral("Copy analysis summary"),
                     QStringLiteral("Open save folder"), QStringLiteral("Open GIB..."),
                     QStringLiteral("Open last game on start"),
                     QStringLiteral("Reload current game"), QStringLiteral("Auto-save games"),
                     QStringLiteral("Sound effects"), QStringLiteral("Theme..."),
                     QStringLiteral("Settings..."), QStringLiteral("Theme settings...")});
  removeMenuEntries(viewMenu,
                    {QStringLiteral("New independent board..."),
                     QStringLiteral("Sync position to sub-boards"),
                     QStringLiteral("Auto-sync sub-boards"), QStringLiteral("Draw on board"),
                     QStringLiteral("Clear drawing")});
  removeMenuEntries(helpMenu,
                    {QStringLiteral("KataGo website"), QStringLiteral("Keyboard shortcuts"),
                     QStringLiteral("Check for updates"), QStringLiteral("Introduction")});
  const auto keepFirst = [](QMenu* menu, const QString& name) {
    bool kept = false;
    for (QAction* action : menu->actions()) {
      const QString english = action->property("_lizzie_en").toString();
      if (english != name && action->text() != name) continue;
      if (kept) {
        menu->removeAction(action);
      } else {
        kept = true;
      }
    }
  };
  keepFirst(setupMenu, QStringLiteral("Engine parameters..."));
  keepFirst(setupMenu, QStringLiteral("Theme..."));
  keepFirst(helpMenu, QStringLiteral("About"));
  analysisMenu->addAction(QStringLiteral("Stop auto analysis"), this, [this]() {
    if (analyzeAction_) analyzeAction_->setChecked(false);
    setStatus(QStringLiteral("automatic analysis stopped"));
  });
  analysisMenu->addAction(QStringLiteral("Clear analysis (global)"), this, [this]() {
    renderer_->clearAnalysis();
    if (candidates_) candidates_->clear();
    if (graph_) graph_->clear();
    setStatus(QStringLiteral("analysis cleared"));
  });
  // ---- Parity batch 8: file labels, view cleanup, engine menu placement ----
  fileMenu->addAction(QStringLiteral("Save as..."), this, &MainWindow::onSaveSgf);
  removeMenuEntries(viewMenu,
                    {QStringLiteral("Show player names"), QStringLiteral("Zoom in"),
                     QStringLiteral("Zoom out"), QStringLiteral("Markup"),
                     QStringLiteral("Comment panel")});
  gameMenu->removeAction(engineMenu->menuAction());
  setupMenu->addMenu(engineMenu);
  gameMenu->removeAction(rulesMenu->menuAction());
  // ---- Parity batch 9: trim the game menu to the original entries ----
  removeMenuEntries(
      gameMenu,
      {QStringLiteral("Back"), QStringLiteral("Forward"),
       QStringLiteral("Play against engine"), QStringLiteral("Engine colour"),
       QStringLiteral("Resign"), QStringLiteral("Undo"), QStringLiteral("Time settings..."),
       QStringLiteral("Next variation"), QStringLiteral("Previous variation"),
       QStringLiteral("Promote current line"), QStringLiteral("Delete from here"),
       QStringLiteral("Edit comment..."), QStringLiteral("Next move hint"),
       QStringLiteral("Show estimate"), QStringLiteral("Game info..."),
       QStringLiteral("Flash analysis settings..."), QStringLiteral("Flash analyse whole game"),
       QStringLiteral("Flash analyse current branch"),
       QStringLiteral("Flash analyse all branches"), QStringLiteral("Batch analysis..."),
       QStringLiteral("Tsumego..."), QStringLiteral("Auto play (engine vs engine)"),
       QStringLiteral("Start clock")});
  for (QAction* action : gameMenu->actions()) {
    if (action->text() == QStringLiteral("Set up position...")) {
      gameMenu->removeAction(action);
      editMenu->addAction(action);
      break;
    }
  }
  for (QAction* action : viewMenu->actions()) {
    if (action->menu() && action->text() == QStringLiteral("Language")) {
      viewMenu->removeAction(action);
      break;
    }
  }
  removeMenuEntries(setupMenu, {QStringLiteral("Time settings...")});
  // ---- Parity batch 10: final deduplication ----
  removeMenuEntries(gameMenu, {QStringLiteral("Next move hint"), QStringLiteral("Hint (best move)")});
  removeMenuEntries(editMenu,
                    {QStringLiteral("Undo"), QStringLiteral("Forward"),
                     QStringLiteral("Pass"), QStringLiteral("Delete current move"),
                     QStringLiteral("Edit comment..."), QStringLiteral("Game info...")});
  removeMenuEntries(setupMenu, {QStringLiteral("Theme settings...")});
  for (QAction* action : fileMenu->actions()) {
    if (action->menu() && action->text() == QStringLiteral("Save pure SGF")) {
      fileMenu->removeAction(action);
      moreSaveMenu->addMenu(action->menu());
      break;
    }
  }
  // ---- Parity batch 11: komi, colour exchange, Fox direct ----
  fileMenu->addAction(QStringLiteral("Load komi..."), this, [this]() {
    bool ok = false;
    const double komi = QInputDialog::getDouble(this, QStringLiteral("Load komi"),
                                                QStringLiteral("Komi"), config_.komi, 0.0, 100.0,
                                                1, &ok);
    if (!ok) return;
    config_.komi = komi;
    QSettings().setValue(QStringLiteral("game/komi"), komi);
    if (engine_ && engine_->isLoaded()) engine_->setKomi(komi);
    setStatus(QStringLiteral("komi set to %1").arg(komi, 0, 'f', 1));
  });
  editMenu->addAction(QStringLiteral("Exchange colours"), this, [this]() {
    QString sgf = sgfText();
    sgf.replace(QRegularExpression(QStringLiteral("(?<![A-Z])B\\[")), QStringLiteral("ZZ["));
    sgf.replace(QRegularExpression(QStringLiteral("(?<![A-Z])W\\[")), QStringLiteral("B["));
    sgf.replace(QStringLiteral("ZZ["), QStringLiteral("W["));
    sgf.replace(QStringLiteral("AB["), QStringLiteral("ZZAB["));
    sgf.replace(QStringLiteral("AW["), QStringLiteral("AB["));
    sgf.replace(QStringLiteral("ZZAB["), QStringLiteral("AW["));
    applySgfText(sgf);
    setStatus(QStringLiteral("colours exchanged"));
  });
  syncMenu->addAction(QStringLiteral("Fox direct..."), this, &MainWindow::onFoxDialog);
  // ---- Parity batch 12: rotate the game (SGF coordinates) ----
  const auto rotateGame = [this](bool clockwise) {
    if (board_.width() != board_.height()) {
      setStatus(QStringLiteral("rotation needs a square board"));
      return;
    }
    const int n = board_.width();
    const QString sgf = sgfText();
    const QRegularExpression token(QStringLiteral("([BW])\\[([a-z]{2})\\]"));
    QString out;
    int last = 0;
    auto it = token.globalMatch(sgf);
    while (it.hasNext()) {
      const QRegularExpressionMatch match = it.next();
      out += sgf.mid(last, match.capturedStart() - last);
      const int x = match.captured(2).at(0).unicode() - 'a';
      const int y = match.captured(2).at(1).unicode() - 'a';
      const int nx = clockwise ? n - 1 - y : y;
      const int ny = clockwise ? x : n - 1 - x;
      out += match.captured(1) + QStringLiteral("[") + QChar('a' + nx) + QChar('a' + ny) +
             QStringLiteral("]");
      last = match.capturedEnd();
    }
    out += sgf.mid(last);
    applySgfText(out);
    setStatus(clockwise ? QStringLiteral("game rotated right")
                        : QStringLiteral("game rotated left"));
  };
  editMenu->addAction(QStringLiteral("Rotate right"), this,
                      [rotateGame]() { rotateGame(true); });
  editMenu->addAction(QStringLiteral("Rotate left"), this,
                      [rotateGame]() { rotateGame(false); });
  // ---- Parity batch 13: panel settings and a real hawk-eye action ----
  panelsMenu->addAction(QStringLiteral("Variation panel max width..."), this, [this]() {
    auto* dock = findChild<QDockWidget*>(QStringLiteral("variationDock"));
    if (!dock) return;
    bool ok = false;
    const int width = QInputDialog::getInt(this, QStringLiteral("Maximum width"),
                                           QStringLiteral("Pixels"), dock->maximumWidth(), 120,
                                           2000, 20, &ok);
    if (!ok) return;
    dock->setMaximumWidth(width);
    QSettings().setValue(QStringLiteral("view/variationMaxWidth"), width);
  });
  panelsMenu->addAction(QStringLiteral("Visualised panel settings..."), this, [this]() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Visualised panel settings"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* candidates = new QCheckBox(QStringLiteral("Show the candidate panel"), &dialog);
    auto* winrate = new QCheckBox(QStringLiteral("Show the winrate graph"), &dialog);
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("candidateDock")))
      candidates->setChecked(dock->isVisible());
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("winrateDock")))
      winrate->setChecked(dock->isVisible());
    layout->addWidget(candidates);
    layout->addWidget(winrate);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("candidateDock")))
      dock->setVisible(candidates->isChecked());
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("winrateDock")))
      dock->setVisible(winrate->isChecked());
  });
  gameMenu->addAction(QStringLiteral("Engine match rounds..."), this, [this]() {
    bool ok = false;
    const int rounds = QInputDialog::getInt(this, QStringLiteral("Engine match rounds"),
                                            QStringLiteral("Games per match"), matchRounds_, 1,
                                            999, 1, &ok);
    if (!ok) return;
    matchRounds_ = rounds;
    QSettings().setValue(QStringLiteral("engine/matchRounds"), rounds);
    setStatus(QStringLiteral("engine match rounds: %1").arg(rounds));
  });
  gameMenu->addAction(QStringLiteral("Automatic ladder completion"), this, [this]() {
    const int played = continueLadder();
    if (played == 0) {
      setStatus(QStringLiteral("no ladder to continue (needs 5 moves)"));
    } else {
      setStatus(QStringLiteral("ladder continued: %1 moves").arg(played));
    }
  });
  // ---- Parity batch 16: floating board modes and toolbar customisation ----
  QMenu* floatingMenu = viewMenu->addMenu(QStringLiteral("Floating board mode"));
  floatingMenu->addAction(QStringLiteral("Floating main board"), this,
                          &MainWindow::onToggleFloatBoard);
  floatingMenu->addAction(QStringLiteral("Floating sub-board"), this,
                          &MainWindow::onToggleFloatBoard);
  floatingMenu->addAction(QStringLiteral("Extra floating board"), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("New independent board..."));
  });
  floatingMenu->addAction(QStringLiteral("Dual floating boards"), this, [triggerMenuAction]() {
    triggerMenuAction(QStringLiteral("New independent board..."));
    triggerMenuAction(QStringLiteral("New independent board..."));
  });
  toolbarsMenu->addAction(QStringLiteral("Custom contents..."), this, [this]() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Toolbar contents"));
    dialog.resize(360, 520);
    auto* layout = new QVBoxLayout(&dialog);
    auto* scroll = new QScrollArea(&dialog);
    scroll->setWidgetResizable(true);
    auto* content = new QWidget(scroll);
    auto* list = new QVBoxLayout(content);
    QList<QCheckBox*> boxes;
    QStringList seen;
    for (const QString& object : {QStringLiteral("mainToolBar"), QStringLiteral("bottomToolBar")}) {
      auto* bar = findChild<QToolBar*>(object);
      if (!bar) continue;
      for (QAction* action : bar->actions()) {
        if (action->isSeparator() || action->text().isEmpty()) continue;
        if (seen.contains(action->text())) continue;
        seen << action->text();
        auto* box = new QCheckBox(action->text(), content);
        box->setChecked(action->isVisible());
        box->setProperty("actionText", action->text());
        boxes << box;
        list->addWidget(box);
      }
    }
    scroll->setWidget(content);
    layout->addWidget(scroll, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    for (QCheckBox* box : boxes) {
      const QString text = box->property("actionText").toString();
      for (QToolBar* bar : findChildren<QToolBar*>()) {
        for (QAction* action : bar->actions()) {
          if (action->text() == text) action->setVisible(box->isChecked());
        }
      }
    }
  });
  // ---- Parity batch 17: custom layout presets and mode shortcuts ----
  QMenu* customModes = viewMenu->addMenu(QStringLiteral("Custom modes"));
  const auto dockNames = [] {
    return QStringList{QStringLiteral("candidateDock"), QStringLiteral("variationDock"),
                       QStringLiteral("commentDock"), QStringLiteral("winrateDock"),
                       QStringLiteral("moveDock")};
  };
  for (int preset = 1; preset <= 2; ++preset) {
    const QString key = QStringLiteral("view/customLayout%1").arg(preset);
    customModes->addAction(QStringLiteral("Save custom mode %1").arg(preset), this,
                           [this, key, dockNames]() {
                             QStringList visible;
                             for (const QString& name : dockNames()) {
                               if (auto* dock = findChild<QDockWidget*>(name)) {
                                 if (dock->isVisible()) visible << name;
                               }
                             }
                             QSettings().setValue(key, visible);
                             setStatus(QStringLiteral("layout saved"));
                           });
    customModes->addAction(QStringLiteral("Restore custom mode %1").arg(preset), this,
                           [this, key, dockNames]() {
                             const QStringList visible =
                                 QSettings().value(key).toStringList();
                             if (visible.isEmpty()) {
                               setStatus(QStringLiteral("no saved layout"));
                               return;
                             }
                             for (const QString& name : dockNames()) {
                               if (auto* dock = findChild<QDockWidget*>(name)) {
                                 dock->setVisible(visible.contains(name));
                               }
                             }
                           });
  }
  const auto setModeShortcut = [this](const QString& english, const QKeySequence& key) {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == english ||
          action->text() == english) {
        if (action->shortcut().isEmpty()) action->setShortcut(key);
        return;
      }
    }
  };
  setModeShortcut(QStringLiteral("Default mode (Alt+1)"), QKeySequence(Qt::ALT | Qt::Key_1));
  setModeShortcut(QStringLiteral("Classic mode (Alt+2)"), QKeySequence(Qt::ALT | Qt::Key_2));
  setModeShortcut(QStringLiteral("Minimal mode (Alt+3)"), QKeySequence(Qt::ALT | Qt::Key_3));
  setModeShortcut(QStringLiteral("Dual floating boards"), QKeySequence(Qt::ALT | Qt::Key_7));
  // ---- Parity batch 18: sub-board settings and policy view ----
  viewMenu->addAction(QStringLiteral("Sub-board settings..."), this, [this]() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Sub-board settings"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* variations = new QCheckBox(QStringLiteral("Show variations"), &dialog);
    variations->setChecked(
        QSettings().value(QStringLiteral("view/subVariations"), true).toBool());
    auto* suggestions = new QCheckBox(QStringLiteral("Show suggestions"), &dialog);
    suggestions->setChecked(
        QSettings().value(QStringLiteral("view/subSuggestions"), true).toBool());
    layout->addWidget(variations);
    layout->addWidget(suggestions);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    QSettings().setValue(QStringLiteral("view/subVariations"), variations->isChecked());
    QSettings().setValue(QStringLiteral("view/subSuggestions"), suggestions->isChecked());
    if (floatBoard_ && floatBoard_->renderer()) {
      floatBoard_->renderer()->setShowPv(variations->isChecked());
      floatBoard_->renderer()->setShowSuggestions(suggestions->isChecked());
    }
  });
  analysisMenu->addAction(QStringLiteral("Show policy"), this, [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() ==
          QStringLiteral("Ownership heatmap")) {
        action->trigger();
        return;
      }
    }
  });
  auto* orderedBar = new QMenuBar(this);
  orderedBar->setNativeMenuBar(false);
  orderedBar->addMenu(fileMenu);
  orderedBar->addMenu(viewMenu);
  orderedBar->addMenu(gameMenu);
  orderedBar->addMenu(analysisMenu);
  orderedBar->addMenu(editMenu);
  orderedBar->addMenu(syncMenu);
  orderedBar->addMenu(helpMenu);
  orderedBar->addMenu(setupMenu);
  setMenuBar(orderedBar);
  menuBar()->setStyleSheet(QStringLiteral(
      "QMenuBar::item { color: #202020; }"
      "QMenuBar::item:disabled { color: #202020; }"
      "QMenuBar::item:selected { color: #000000; background: #dce8f5; }"));
}

void MainWindow::createBottomBar() {
  QToolBar* bar = addToolBar(QStringLiteral("Bottom"));
  bar->setObjectName(QStringLiteral("bottomToolBar"));
  bar->setMovable(false);
  bar->setToolButtonStyle(Qt::ToolButtonTextOnly);
  addToolBar(Qt::BottomToolBarArea, bar);

  const auto click = [this](const QString& english) {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == english) {
        action->trigger();
        return;
      }
    }
  };
  const auto add = [bar](const QString& text, auto handler) {
    bar->addAction(text, handler);
  };

  add(QStringLiteral("《"), [this]() {
    if (!tree_.back()) return;
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
    updateStatus();
  });
  add(QStringLiteral("》"), [this]() {
    if (!tree_.forward()) return;
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
    updateStatus();
  });
  add(QStringLiteral("Open"), [this]() { onOpenSgf(); });
  add(QStringLiteral("Save"), [this]() { onSaveSgf(); });
  add(QStringLiteral("Clear board"), [this]() { onNewGame(); });
  add(QStringLiteral("Final score"), [this]() { onShowScore(); });
  add(QStringLiteral("Go to move"), [this]() {
    bool ok = false;
    const int target = QInputDialog::getInt(this, QStringLiteral("Go to move"),
                                            QStringLiteral("Move number:"), tree_.moveNumber(), 0,
                                            tree_.mainLine().size(), 1, &ok);
    if (!ok) return;
    const std::vector<int> line = tree_.mainLine();
    if (target >= 0 && target < static_cast<int>(line.size())) onNodeSelected(line[target]);
  });
  add(QStringLiteral("Back 10"), [this]() {
    for (int i = 0; i < 10; ++i) {
      if (!tree_.back()) break;
    }
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
    updateStatus();
  });
  add(QStringLiteral("Forward 10"), [this]() {
    for (int i = 0; i < 10; ++i) {
      if (!tree_.forward()) break;
    }
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
    updateStatus();
  });
  add(QStringLiteral("Back 1"), [this]() {
    if (!tree_.back()) return;
    applyTreeToBoard();
    syncEnginePosition();
    refreshTreeViews();
    restartAnalysisIfNeeded();
    updateStatus();
  });
  add(QStringLiteral("Forward 1"), [this]() { onForward(); });
  add(QStringLiteral("Analyze"), [this]() {
    if (analyzeAction_) analyzeAction_->trigger();
  });
  add(QStringLiteral("Stop engine"), [this]() { onStopEngine(); });
  add(QStringLiteral("Estimate"), [&click]() { click(QStringLiteral("Show estimate")); });
  add(QStringLiteral("Own net"), [&click]() { click(QStringLiteral("Ownership heatmap")); });
  add(QStringLiteral("Back to main"), [this]() {
    const std::vector<int> line = tree_.mainLine();
    const int depth = static_cast<int>(tree_.pathTo(tree_.currentId()).size()) - 1;
    if (depth >= 0 && depth < static_cast<int>(line.size())) onNodeSelected(line[depth]);
  });
  add(QStringLiteral("Set main"), [this]() { onPromoteNode(tree_.currentId()); });
  add(QStringLiteral("Batch analysis"), [this]() { onBatchAnalysis(); });
  add(QStringLiteral("Refresh"), [this]() { renderer_->update(); });
  add(QStringLiteral("Try play"), [this]() {
    tryPlayMode_ = !tryPlayMode_;
    setStatus(tryPlayMode_ ? QStringLiteral("try play on") : QStringLiteral("try play off"));
  });
  add(QStringLiteral("Candidates"), [this]() {
    if (auto* dock = findChild<QDockWidget*>(QStringLiteral("candidateDock"))) {
      dock->setVisible(!dock->isVisible());
    }
  });
  add(QStringLiteral("Move numbers"), [&click]() { click(QStringLiteral("Move numbers")); });
  add(QStringLiteral("Coordinates"), [&click]() { click(QStringLiteral("Show coordinates")); });
  add(QStringLiteral("Auto play"), [&click]() { click(QStringLiteral("Auto play")); });
}
class DropDownComboBox : public QComboBox {
 public:
  using QComboBox::QComboBox;
  void showPopup() override {
    QComboBox::showPopup();
    if (QWidget* popup = view()->window()) {
      popup->move(mapToGlobal(QPoint(0, height())));
    }
  }
};

void MainWindow::createToolBar() {
  QToolBar* toolbar = addToolBar(QStringLiteral("Main"));
  toolbar->setObjectName(QStringLiteral("mainToolBar"));
  toolbar->setMovable(false);
  const QString assets = Theme::instance().assetsDirectory();
  const auto icon = [&assets](const QString& name) {
    return assets.isEmpty() ? QIcon() : QIcon(QDir(assets).filePath(name));
  };
  toolbar->addAction(icon(QStringLiteral("newFile.png")), QStringLiteral("New"), this,
                     &MainWindow::onNewGameDialog);
  toolbar->addAction(icon(QStringLiteral("pass.png")), QStringLiteral("Pass"), this,
                     &MainWindow::onPass);
  toolbar->addAction(icon(QStringLiteral("backmain.png")), QStringLiteral("Undo"), this,
                     &MainWindow::onUndo);
  toolbar->addAction(icon(QStringLiteral("right.png")), QStringLiteral("Forward"), this,
                     &MainWindow::onForward);
  toolbar->addAction(QStringLiteral("Resign"), this, [this]() { onResign(); });
  toolbar->addSeparator();
  engineCombo_ = new DropDownComboBox(toolbar);
  engineCombo_->setMinimumWidth(160);
  toolbar->addWidget(engineCombo_);
  toolbar->addAction(icon(QStringLiteral("open.png")), QStringLiteral("Open SGF"), this,
                     &MainWindow::onOpenSgf);
  toolbar->addAction(icon(QStringLiteral("save.png")), QStringLiteral("Save SGF"), this,
                     &MainWindow::onSaveSgf);
  toolbar->addSeparator();
  toolbar->addAction(icon(QStringLiteral("run.png")), QStringLiteral("Start"), this,
                     &MainWindow::onStartSelectedEngine);
  toolbar->addAction(analyzeAction_);
  toolbar->addAction(icon(QStringLiteral("toplay.png")), QStringLiteral("Engine move"), this,
                     &MainWindow::onEngineMove);
  toolbar->addAction(QStringLiteral("Stop engine"), this, &MainWindow::onStopEngine);
  toolbar->addAction(icon(QStringLiteral("settings.png")), QStringLiteral("Theme"), this,
                     &MainWindow::onChooseTheme);

  // Original toolbar row, on its own line so every control stays visible.
  addToolBarBreak(Qt::TopToolBarArea);
  QToolBar* originalToolBar = addToolBar(QStringLiteral("Original"));
  originalToolBar->setObjectName(QStringLiteral("originalToolBar"));
  originalToolBar->setMovable(false);
  originalToolBar->addAction(QStringLiteral("New game"), this, &MainWindow::onNewGameDialog);
  originalToolBar->addAction(QStringLiteral("Pause"), this, [this]() {
    if (analyzeAction_) analyzeAction_->setChecked(false);
    setStatus(QStringLiteral("paused"));
  });
  originalToolBar->addSeparator();
  originalToolBar->addWidget(new QLabel(QStringLiteral("Komi:"), originalToolBar));
  auto* komiSpin = new QDoubleSpinBox(originalToolBar);
  komiSpin->setRange(0.0, 100.0);
  komiSpin->setSingleStep(0.5);
  komiSpin->setValue(config_.komi);
  komiSpin->setMinimumWidth(64);
  connect(komiSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
          [this](double value) {
            config_.komi = value;
            QSettings().setValue(QStringLiteral("game/komi"), value);
            if (engine_ && engine_->isLoaded()) engine_->setKomi(value);
          });
  originalToolBar->addWidget(komiSpin);
  originalToolBar->addSeparator();
  const auto addEngineKnob = [originalToolBar](const QString& label, const QString& key) {
    auto* box = new QCheckBox(label, originalToolBar);
    box->setChecked(QSettings().value(key + QStringLiteral("/enabled"), false).toBool());
    auto* spin = new QSpinBox(originalToolBar);
    spin->setRange(0, 100);
    spin->setValue(QSettings().value(key + QStringLiteral("/value"), 0).toInt());
    spin->setMinimumWidth(46);
    QObject::connect(box, &QCheckBox::toggled, [key](bool on) {
      QSettings().setValue(key + QStringLiteral("/enabled"), on);
    });
    QObject::connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), [key](int value) {
      QSettings().setValue(key + QStringLiteral("/value"), value);
    });
    originalToolBar->addWidget(box);
    originalToolBar->addWidget(spin);
  };
  addEngineKnob(QStringLiteral("Aggression"), QStringLiteral("engine/aggression"));
  addEngineKnob(QStringLiteral("Breadth"), QStringLiteral("engine/breadth"));
  originalToolBar->addSeparator();
  originalToolBar->addWidget(new QLabel(QStringLiteral("Moves:"), originalToolBar));
  auto* blackSuggestions = new QCheckBox(QStringLiteral("Black"), originalToolBar);
  auto* whiteSuggestions = new QCheckBox(QStringLiteral("White"), originalToolBar);
  blackSuggestions->setChecked(true);
  whiteSuggestions->setChecked(true);
  connect(blackSuggestions, &QCheckBox::toggled, this, [this](bool on) {
    renderer_->setShowSuggestionsFor(Stone::Black, on);
  });
  connect(whiteSuggestions, &QCheckBox::toggled, this, [this](bool on) {
    renderer_->setShowSuggestionsFor(Stone::White, on);
  });
  originalToolBar->addWidget(blackSuggestions);
  originalToolBar->addWidget(whiteSuggestions);
  originalToolBar->addSeparator();
  originalToolBar->addAction(QStringLiteral("Rules"), this, [this]() {
    const QStringList names = {QStringLiteral("Chinese"), QStringLiteral("Japanese"),
                               QStringLiteral("Korean"), QStringLiteral("AGA")};
    bool ok = false;
    const QString name = QInputDialog::getItem(this, QStringLiteral("Rules"),
                                               QStringLiteral("Rule set"), names, 0, false, &ok);
    if (!ok) return;
    if (name == QStringLiteral("Japanese")) {
      ruleSet_ = RuleSet::japanese();
    } else if (name == QStringLiteral("Korean")) {
      ruleSet_ = RuleSet::korean();
    } else if (name == QStringLiteral("AGA")) {
      ruleSet_ = RuleSet::aga();
    } else {
      ruleSet_ = RuleSet::chinese();
    }
    QSettings().setValue(QStringLiteral("rules"), name);
    if (engine_ && engine_->isLoaded()) engine_->applyRules(ruleSet_);
    setStatus(QStringLiteral("rules: %1").arg(name));
  });
  originalToolBar->addAction(QStringLiteral("Tsumego"), this, [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Tsumego...") ||
          action->text() == QStringLiteral("Tsumego...")) {
        action->trigger();
        return;
      }
    }
  });
  originalToolBar->addAction(QStringLiteral("Parameters"), this, [this]() {
    for (QAction* action : findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() ==
              QStringLiteral("Engine parameters...") ||
          action->text() == QStringLiteral("Engine parameters...")) {
        action->trigger();
        return;
      }
    }
  });
  originalToolBar->addAction(QStringLiteral("Board"), this, &MainWindow::onBoardSizeDialog);
  originalToolBar->addAction(QStringLiteral("Save"), this, &MainWindow::onSaveSgf);
}

void MainWindow::onNewGame() {
  tree_.reset();
  applyTreeToBoard();
  if (graph_) graph_->clear();
  renderer_->clearAnalysis();
  if (candidates_) candidates_->clear();
  if (engine_) {
    engine_->clearBoard();
    engine_->setBoardSize(tree_.width(), tree_.height());
    engine_->setKomi(7.5);
    engine_->applyRules(ruleSet_);
  }
  restartAnalysisIfNeeded();
  updateStatus();
}

void MainWindow::updateMoveRanks() {
  std::map<std::pair<int, int>, std::pair<QString, QColor>> ranks;
  showMoveRanks_ = moveRanksMode_ == 0 || moveRanksMode_ == 2 ||
                     (moveRanksMode_ == 1 && (playAgainstEngine_ || autoPlayMode_));
  if (showMoveRanks_) {
    const std::vector<int> path = tree_.pathTo(tree_.currentId());
    const int rankMoves = QSettings().value(QStringLiteral("view/rankMoves"), 0).toInt();
    const int firstIndex =
        rankMoves > 0 ? std::max(1, static_cast<int>(path.size()) - rankMoves) : 1;
    for (std::size_t i = static_cast<std::size_t>(firstIndex); i < path.size(); ++i) {
      const GameTree::Node& node = tree_.node(path[i]);
      if (node.pass || node.parent < 0) continue;
      const double previous = tree_.winrate(path[i - 1]);
      const double current = tree_.winrate(path[i]);
      if (previous < 0.0 || current < 0.0) continue;
      const double drop =
          node.color == Stone::Black ? previous - current : current - previous;
      const double threshold = std::max(1.0, winrateThreshold_);
      const double previousScore = tree_.score(path[i - 1]);
      const double currentScore = tree_.score(path[i]);
      const double scoreDrop = (previousScore >= 0.0 && currentScore >= 0.0)
                                   ? std::abs(currentScore - previousScore)
                                   : -1.0;
      int level = 0;
      if (drop >= threshold) {
        level = 4;
      } else if (drop >= threshold * 0.8) {
        level = 3;
      } else if (drop >= threshold * 0.5) {
        level = 2;
      } else if (drop >= threshold * 0.2) {
        level = 1;
      }
      // A large score swing is treated as a blunder even when the winrate barely moves.
      if (scoreThreshold_ > 0.0 && scoreDrop >= scoreThreshold_ && level < 3) level = 3;
      if (scoreThreshold_ > 0.0 && scoreDrop >= scoreThreshold_ * 2.0 && level < 4) level = 4;
      static const QColor colours[] = {QColor(59, 130, 246), QColor(34, 197, 94),
                                       QColor(234, 179, 8), QColor(249, 115, 22),
                                       QColor(220, 38, 38)};
      static const char* labels[] = {"A", "B", "C", "D", "E"};
      const QString label = QString::fromLatin1(labels[level]);
      const QColor colour = colours[level];
      ranks[{node.x, node.y}] = {label, colour};
    }
  }
  renderer_->setShowMoveRanks(showMoveRanks_);
  renderer_->setMoveRanks(ranks);
}

void MainWindow::updateMoveNumbers() {
  std::map<std::pair<int, int>, int> numbers;
  if (showMoveNumbers_) {
    const std::vector<int> path = tree_.pathTo(tree_.currentId());
    for (const int id : path) {
      const GameTree::Node& node = tree_.node(id);
      if (node.parent < 0 || node.pass) continue;
      numbers[{node.x, node.y}] = node.data.moveNumber;
    }
  }
  renderer_->setShowMoveNumbers(showMoveNumbers_);
  renderer_->setMoveNumbers(numbers);
}

void MainWindow::maybeEngineReply() {
  if (!playAgainstEngine_ || !engine_ || !engine_->isLoaded()) return;
  const Stone turn = tree_.blacksTurn() ? Stone::Black : Stone::White;
  if (turn != engineColor_) return;
  QTimer::singleShot(200, this, [this]() {
    if (!playAgainstEngine_ || !engine_ || !engine_->isLoaded()) return;
    const Stone next = tree_.blacksTurn() ? Stone::Black : Stone::White;
    if (next == engineColor_) engine_->genmove(engineColor_);
  });
}

void MainWindow::checkGameEnd() {
  const GameTree::Node& current = tree_.node(tree_.currentId());
  if (!current.pass || current.parent <= 0) return;
  if (!tree_.node(current.parent).pass) return;
  const ScoreResult score = scoreBoard(board_, config_.komi, ruleSet_.scoring);
  info_.result = score.resultString();
  statusWinrate_->setText(
      QStringLiteral("game over: %1").arg(QString::fromStdString(info_.result)));
  saveAutoSgf();
}


void MainWindow::onFlatten() {
  if (tree_.moveNumber() == 0) {
    setStatus(QStringLiteral("nothing to flatten"));
    return;
  }
  tree_.setRootData(board_.data());
  applyTreeToBoard();
  syncEnginePosition();
  restartAnalysisIfNeeded();
  refreshTreeViews();
  statusWinrate_->setText(
      QStringLiteral("flattened at move %1 (history cleared)").arg(tree_.moveNumber()));
}

int MainWindow::continueLadder() {
  int played = 0;
  while (played < 100) {
    const std::vector<int> path = tree_.pathTo(tree_.currentId());
    if (path.size() < 6) break;
    std::vector<std::pair<int, int>> moves;
    for (std::size_t i = path.size() - 5; i < path.size(); ++i) {
      const auto& node = tree_.node(path[i]);
      if (node.x < 0 || node.y < 0) return played;
      moves.emplace_back(node.x, node.y);
    }
    const int dx = moves[0].first - moves[4].first;
    const int dy = moves[0].second - moves[4].second;
    if (std::abs(dx) != 1 || std::abs(dy) != 1) break;
    const int x = moves[3].first + dx;
    const int y = moves[3].second + dy;
    if (!board_.isValid(x, y) || board_.at(x, y) != Stone::Empty) break;
    if (!board_.isValid(x + dx, y) || board_.at(x + dx, y) != Stone::Empty) break;
    if (!board_.isValid(x, y + dy) || board_.at(x, y + dy) != Stone::Empty) break;
    tree_.play(x, y, board_.blacksTurn() ? Stone::Black : Stone::White);
    applyTreeToBoard();
    ++played;
  }
  if (played > 0) {
    syncEnginePosition();
    restartAnalysisIfNeeded();
    updateStatus();
  }
  return played;
}

void MainWindow::onResign() {
  const bool black = tree_.blacksTurn();
  info_.result = black ? "W+R" : "B+R";
  statusWinrate_->setText(
      QStringLiteral("game over: %1 (resign)").arg(QString::fromStdString(info_.result)));
  saveAutoSgf();
}

void MainWindow::onPass() {
  const Stone color = tree_.blacksTurn() ? Stone::Black : Stone::White;
  tree_.pass(color);
  applyTreeToBoard();
  if (engine_) {
    engine_->playPass(color);
  }
  if (engine_ && engine_->isLoaded() && timeControl_.enabled()) {
    engine_->setTimeLeft(color, color == Stone::Black ? blackSeconds_ : whiteSeconds_,
                         timeControl_.byoCount);
  }
  checkGameEnd();
  restartAnalysisIfNeeded();
  updateStatus();
}

void MainWindow::onUndo() {
  if (tree_.back()) {
    applyTreeToBoard();
    syncEnginePosition();
    restartAnalysisIfNeeded();
    updateStatus();
  }
}

void MainWindow::onClearBoard() {
  tree_.reset();
  applyTreeToBoard();
  if (graph_) graph_->clear();
  renderer_->clearAnalysis();
  if (candidates_) candidates_->clear();
  if (engine_) engine_->clearBoard();
  restartAnalysisIfNeeded();
  updateStatus();
}

void MainWindow::appendEngineLog(const QString& line) {
  engineLog_ << line;
  while (engineLog_.size() > 4000) engineLog_.removeFirst();
  if (consoleDialog_) consoleDialog_->appendLine(line);
}

void MainWindow::onStopEngine() {
  analyzing_ = false;
  if (analyzeAction_) analyzeAction_->setChecked(false);
  if (engine_) {
    engine_->stop();
    engine_.reset();
  }
  if (consoleDialog_) consoleDialog_->setEngine(nullptr);
  if (statusEngine_) statusEngine_->setText(QStringLiteral("no engine"));
  setStatus(QStringLiteral("engine stopped"));
}

void MainWindow::onBoardSizeDialog() {
  QDialog dialog(this);
  dialog.setWindowTitle(QStringLiteral("Board size"));
  auto* layout = new QVBoxLayout(&dialog);
  auto* form = new QFormLayout();
  layout->addLayout(form);
  auto* width = new QSpinBox(&dialog);
  width->setRange(3, 25);
  width->setValue(tree_.width());
  auto* height = new QSpinBox(&dialog);
  height->setRange(3, 25);
  height->setValue(tree_.height());
  form->addRow(QStringLiteral("Width"), width);
  form->addRow(QStringLiteral("Height"), height);
  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  if (dialog.exec() != QDialog::Accepted) return;
  const int w = width->value();
  const int h = height->value();
  if (w < 3 || h < 3) return;
  if (engine_) engine_->stop();
  tree_.setSize(w, h);
  applyTreeToBoard();
  if (graph_) graph_->clear();
  if (candidates_) candidates_->clear();
  renderer_->clearAnalysis();
  syncEnginePosition();
  restartAnalysisIfNeeded();
  updateStatus();
  setStatus(QStringLiteral("board size: %1 x %2").arg(w).arg(h));
}

void MainWindow::onLoadEngine() {
  QSettings settings;
  const QString saved = settings.value(QStringLiteral("engine/command")).toString();
  bool ok = false;
  const QString command = QInputDialog::getText(
      this, QStringLiteral("Load engine"),
      QStringLiteral("Engine command line:"), QLineEdit::Normal, saved, &ok);
  if (!ok || command.trimmed().isEmpty()) return;

  if (!startEngine(command.trimmed(), board_.width(), board_.height(), 7.5)) {
    QMessageBox::warning(this, QStringLiteral("Engine"), QStringLiteral("Failed to start engine."));
    return;
  }
  settings.setValue(QStringLiteral("engine/command"), command.trimmed());
}

void MainWindow::onStartSelectedEngine() {
  const int index = engineCombo_ ? engineCombo_->currentIndex() : -1;
  if (index < 0 || index >= config_.engines.size()) {
    onLoadEngine();
    return;
  }
  const EngineEntry& entry = config_.engines.at(index);
  if (!startEngine(entry.command, entry.width, entry.height, entry.komi)) {
    QMessageBox::warning(this, QStringLiteral("Engine"), QStringLiteral("Failed to start engine."));
    return;
  }
  statusEngine_->setText(QStringLiteral("starting %1...").arg(entry.name));
}

void MainWindow::onEngineMatch() {
  if (config_.engines.size() < 2) {
    QMessageBox::information(
        this, QStringLiteral("Engine match"),
        QStringLiteral("config.txt needs at least two engines."));
    return;
  }
  EngineMatchDialog dialog(config_.engines, this);
  if (dialog.exec() != QDialog::Accepted) return;
  if (dialog.blackIndex() == dialog.whiteIndex()) {
    QMessageBox::warning(this, QStringLiteral("Engine match"),
                         QStringLiteral("Black and white engine must differ."));
    return;
  }

  const EngineEntry& black = config_.engines.at(dialog.blackIndex());
  const EngineEntry& white = config_.engines.at(dialog.whiteIndex());
  matchBlackName_ = black.name;
  matchWhiteName_ = white.name;
  matchBlackCommand_ = black.command;
  matchWhiteCommand_ = white.command;
  matchWidth_ = dialog.boardWidth();
  matchHeight_ = dialog.boardHeight();
  matchKomi_ = dialog.komi();
  matchMaxMoves_ = dialog.maxMoves();
  matchesPlayed_ = 0;
  startMatchRound();
}

void MainWindow::startMatchRound() {
  tree_.setSize(matchWidth_, matchHeight_);
  applyTreeToBoard();
  renderer_->clearAnalysis();
  if (candidates_) candidates_->clear();
  if (graph_) graph_->clear();

  if (engine_) {
    engine_->stop();
    engine_.reset();
  }
  match_ = std::make_unique<EngineMatch>(this);
  connect(match_.get(), &EngineMatch::moveMade, this, &MainWindow::onMatchMove);
  connect(match_.get(), &EngineMatch::finished, this, &MainWindow::onMatchFinished);
  statusEngine_->setText(QStringLiteral("match %1/%2: %3 vs %4")
                             .arg(matchesPlayed_ + 1)
                             .arg(matchRounds_)
                             .arg(matchBlackName_, matchWhiteName_));
  if (!match_->start(matchBlackCommand_, matchWhiteCommand_, matchWidth_, matchHeight_,
                     matchKomi_, matchMaxMoves_)) {
    QMessageBox::warning(this, QStringLiteral("Engine match"),
                         QStringLiteral("Failed to start the engines."));
    match_.reset();
  }
}

void MainWindow::onFoxDialog() {
  if (!foxDialog_) {
    foxDialog_ = new FoxDialog(fox_, this);
    connect(foxDialog_, &FoxDialog::startRequested, this, [this](quint16 port) {
      if (!fox_->listen(port)) {
        if (foxDialog_) foxDialog_->appendLog(QStringLiteral("failed to listen on port %1").arg(port));
      } else if (foxDialog_) {
        foxDialog_->appendLog(QStringLiteral("listening on %1").arg(fox_->port()));
      }
    });
    connect(foxDialog_, &FoxDialog::stopRequested, this, [this]() {
      fox_->close();
      if (foxDialog_) foxDialog_->appendLog(QStringLiteral("stopped"));
    });
    connect(foxDialog_, &FoxDialog::autoPlayChanged, this,
            [this](bool enabled) { foxAutoPlay_ = enabled; });
    connect(foxDialog_, &QObject::destroyed, this, [this]() { foxDialog_ = nullptr; });
  }
  foxDialog_->show();
  foxDialog_->raise();
  foxDialog_->refreshState();
}

void MainWindow::onFoxAiTurn(Stone color) {
  foxTurn_ = color;
  if (!foxAutoPlay_) {
    setStatus(QStringLiteral("fox: AI turn (auto-play off) - press Engine move"));
    return;
  }
  if (!engine_ || !engine_->isLoaded()) {
    setStatus(QStringLiteral("fox: no engine loaded"));
    foxTurn_ = Stone::Empty;
    return;
  }
  engine_->genmove(color);
  statusEngine_->setText(QStringLiteral("fox: engine thinking (%1)")
                             .arg(color == Stone::Black ? QStringLiteral("B") : QStringLiteral("W")));
}

void MainWindow::onMoveSelected(int moveNumber) {
  const std::vector<int> path = tree_.pathTo(tree_.currentId());
  if (moveNumber < 0 || moveNumber >= static_cast<int>(path.size())) return;
  if (!tree_.goTo(path[static_cast<std::size_t>(moveNumber)])) return;
  applyTreeToBoard();
  syncEnginePosition();
  if (moveList_) moveList_->selectMove(moveNumber);
  restartAnalysisIfNeeded();
  updateStatus();
}

void MainWindow::onToggleFloatBoard() {
  if (!floatBoard_) {
    floatBoard_ = new FloatBoardDialog(&board_, this);
    floatBoard_->setWindowFlag(Qt::WindowStaysOnTopHint, true);
  }
  if (floatBoard_->isVisible()) {
    floatBoard_->hide();
    return;
  }
  floatBoard_->renderer()->setBoard(&board_);
  if (!lastAnalysis_.moves.empty()) floatBoard_->renderer()->setAnalysis(lastAnalysis_);
  floatBoard_->show();
  floatBoard_->raise();
}

void MainWindow::onEnginePk() {
  if (config_.engines.size() < 2) {
    QMessageBox::information(this, QStringLiteral("Engine PK"),
                             QStringLiteral("config.txt needs at least two engines."));
    return;
  }
  EnginePkDialog dialog(config_.engines, this);
  dialog.exec();
}

void MainWindow::onTimeSettings() {
  QDialog dialog(this);
  dialog.setWindowTitle(QStringLiteral("Time settings"));
  auto* layout = new QVBoxLayout(&dialog);
  auto* form = new QFormLayout();
  layout->addLayout(form);

  auto* systemBox = new QComboBox(&dialog);
  systemBox->addItem(QStringLiteral("No time control"), 0);
  systemBox->addItem(QStringLiteral("Byo-yomi"), 1);
  systemBox->addItem(QStringLiteral("Fischer"), 2);
  systemBox->addItem(QStringLiteral("Absolute"), 3);
  systemBox->setCurrentIndex(
      std::clamp(static_cast<int>(timeControl_.effectiveSystem()), 0, 3));

  auto* mainMinutes = new QSpinBox(&dialog);
  mainMinutes->setRange(0, 600);
  mainMinutes->setSuffix(QStringLiteral(" min"));
  mainMinutes->setValue(timeControl_.mainTimeSec / 60);

  auto* byoSeconds = new QSpinBox(&dialog);
  byoSeconds->setRange(0, 600);
  byoSeconds->setSuffix(QStringLiteral(" s"));
  byoSeconds->setValue(timeControl_.byoTimeSec);

  auto* byoCount = new QSpinBox(&dialog);
  byoCount->setRange(0, 20);
  byoCount->setValue(timeControl_.byoCount);

  auto* incrementSeconds = new QSpinBox(&dialog);
  incrementSeconds->setRange(0, 600);
  incrementSeconds->setSuffix(QStringLiteral(" s"));
  incrementSeconds->setValue(timeControl_.incrementSec);

  form->addRow(QStringLiteral("Time control"), systemBox);
  form->addRow(QStringLiteral("Main time"), mainMinutes);
  form->addRow(QStringLiteral("Byo-yomi time"), byoSeconds);
  form->addRow(QStringLiteral("Byo-yomi periods"), byoCount);
  form->addRow(QStringLiteral("Increment"), incrementSeconds);

  const auto syncEnabled = [=](int index) {
    mainMinutes->setEnabled(index != 0);
    byoSeconds->setEnabled(index == 1);
    byoCount->setEnabled(index == 1);
    incrementSeconds->setEnabled(index == 2);
  };
  connect(systemBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, syncEnabled);
  syncEnabled(systemBox->currentIndex());

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

  if (dialog.exec() != QDialog::Accepted) return;
  timeControl_ = TimeControl{};
  const int system = systemBox->currentIndex();
  if (system == 1) {
    timeControl_.system = TimeControl::System::ByoYomi;
    timeControl_.mainTimeSec = mainMinutes->value() * 60;
    timeControl_.byoTimeSec = byoSeconds->value();
    timeControl_.byoCount = byoCount->value();
  } else if (system == 2) {
    timeControl_.system = TimeControl::System::Fischer;
    timeControl_.mainTimeSec = mainMinutes->value() * 60;
    timeControl_.incrementSec = incrementSeconds->value();
  } else if (system == 3) {
    timeControl_.system = TimeControl::System::Absolute;
    timeControl_.mainTimeSec = mainMinutes->value() * 60;
  }
  if (engine_ && engine_->isLoaded()) engine_->setTimeSettings(timeControl_);
  blackSeconds_ = timeControl_.mainTimeSec;
  whiteSeconds_ = timeControl_.mainTimeSec;
  updateClockLabel();
}

void MainWindow::onShowScore() {
  const ScoreResult score = scoreBoard(board_, config_.komi, ruleSet_.scoring);
  const QString text =
      QStringLiteral("%1\n\nBlack: %2 territory + %3 stones = %4\n"
                     "White: %5 territory + %6 stones + %7 komi = %8\nNeutral: %9 points\n"
                     "Captures: black %10, white %11")
          .arg(QString::fromStdString(score.resultString()))
          .arg(score.blackTerritory)
          .arg(score.blackAlive)
          .arg(score.blackScore(), 0, 'f', 1)
          .arg(score.whiteTerritory)
          .arg(score.whiteAlive)
          .arg(score.komi, 0, 'f', 1)
          .arg(score.whiteScore(), 0, 'f', 1)
          .arg(score.neutralPoints)
          .arg(score.blackCaptures)
          .arg(score.whiteCaptures);
  QMessageBox::information(this, QStringLiteral("Score"), text);
}

void MainWindow::applyEngineParameters() {
  if (!engine_ || !engine_->isLoaded()) return;
  const QSettings settings;
  const int visits = settings.value(QStringLiteral("engine/maxVisits"), 0).toInt();
  const int playouts = settings.value(QStringLiteral("engine/maxPlayouts"), 0).toInt();
  const double time = settings.value(QStringLiteral("engine/maxTime"), 0.0).toDouble();
  const bool ponder = settings.value(QStringLiteral("engine/ponder"), true).toBool();
  if (visits > 0) engine_->sendRaw(QStringLiteral("kata-set-param maxVisits %1").arg(visits));
  if (playouts > 0) {
    engine_->sendRaw(QStringLiteral("kata-set-param maxPlayouts %1").arg(playouts));
  }
  if (time > 0.0) engine_->sendRaw(QStringLiteral("kata-set-param maxTime %1").arg(time));
  engine_->sendRaw(QStringLiteral("kata-set-param ponderingEnabled %1")
                       .arg(ponder ? QStringLiteral("true") : QStringLiteral("false")));
}

void MainWindow::showFirstUse() {
  const QString assets = Theme::instance().assetsDirectory();
  QStringList themes;
  if (!assets.isEmpty()) {
    const QStringList entries =
        QDir(assets).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString& entry : entries) {
      if (QFile::exists(QDir(assets).filePath(entry + QStringLiteral("/theme.txt")))) {
        themes << entry;
      }
    }
  }
  FirstUseDialog dialog(themes, this);
  if (dialog.exec() != QDialog::Accepted) return;
  const FirstUseDialog::Result result = dialog.result();
  if (!result.command.isEmpty()) {
    EngineEntry entry;
    entry.name = QStringLiteral("KataGo");
    entry.command = result.command;
    entry.width = 19;
    entry.height = 19;
    entry.komi = 7.5;
    entry.isDefault = true;
    config_.engines.append(entry);
    config_.saveTo(AppConfig::defaultPath());
    if (engineCombo_) {
      engineCombo_->clear();
      for (const EngineEntry& item : config_.engines) {
        engineCombo_->addItem(item.name.isEmpty() ? item.command : item.name);
      }
      engineCombo_->setCurrentIndex(config_.defaultEngineIndex());
    // Switching the engine in the toolbar starts it right away (引擎快速切换).
    connect(engineCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int index) {
              if (engineSwitchInProgress_) return;
              if (index < 0 || index >= config_.engines.size()) return;
              if (!engine_ || !engine_->isLoaded()) return;
              const QString command = config_.engines.at(index).command.trimmed();
              if (command.isEmpty() || command == currentEngineCommand_) return;
              engineSwitchInProgress_ = true;
              startEngine(command, tree_.width(), tree_.height(), config_.komi);
              engineSwitchInProgress_ = false;
            });
      engineCombo_->setEnabled(true);
    }
    setStatus(QStringLiteral("engine configured"));
  }
  if (!result.theme.isEmpty() && !assets.isEmpty()) {
    Theme::instance().load(QDir(assets).filePath(result.theme));
    config_.theme = result.theme;
    renderer_->update();
  }
}

void MainWindow::onFlashSettings() {
  QDialog dialog(this);
  dialog.setWindowTitle(QStringLiteral("Flash analysis settings"));
  auto* layout = new QVBoxLayout(&dialog);
  auto* form = new QFormLayout();
  layout->addLayout(form);
  auto* command = new QLineEdit(flashCommand_, &dialog);
  auto* visits = new QSpinBox(&dialog);
  visits->setRange(0, 1000000);
  visits->setSingleStep(100);
  visits->setValue(flashMaxVisits_);
  auto* rules = new QComboBox(&dialog);
  rules->addItem(QStringLiteral("Chinese"));
  rules->addItem(QStringLiteral("Japanese"));
  rules->addItem(QStringLiteral("Korean"));
  rules->addItem(QStringLiteral("AGA"));
  rules->setCurrentIndex(std::clamp(flashRule_, 0, 3));
  auto* autoExit = new QCheckBox(QStringLiteral("Exit the engine after the analysis"), &dialog);
  autoExit->setChecked(flashAutoExit_);
  auto* preload = new QCheckBox(QStringLiteral("Preload the engine at startup"), &dialog);
  preload->setChecked(flashPreload_);
  auto* override = new QCheckBox(QStringLiteral("Always overwrite existing analysis"), &dialog);
  override->setChecked(flashOverride_);
  form->addRow(QStringLiteral("Analysis engine command"), command);
  form->addRow(QStringLiteral("Max visits"), visits);
  form->addRow(QStringLiteral("Rules"), rules);
  layout->addWidget(autoExit);
  layout->addWidget(preload);
  layout->addWidget(override);
  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  if (dialog.exec() != QDialog::Accepted) return;
  flashCommand_ = command->text().trimmed();
  flashMaxVisits_ = visits->value();
  flashRule_ = rules->currentIndex();
  flashAutoExit_ = autoExit->isChecked();
  flashPreload_ = preload->isChecked();
  flashOverride_ = override->isChecked();
  QSettings().setValue(QStringLiteral("flash/command"), flashCommand_);
  QSettings().setValue(QStringLiteral("flash/maxVisits"), flashMaxVisits_);
  QSettings().setValue(QStringLiteral("flash/rules"), flashRule_);
  QSettings().setValue(QStringLiteral("flash/autoExit"), flashAutoExit_);
  QSettings().setValue(QStringLiteral("flash/preload"), flashPreload_);
  QSettings().setValue(QStringLiteral("flash/override"), flashOverride_);
  setStatus(QStringLiteral("flash analysis settings saved"));
}

void MainWindow::startFlashAnalysis(int mode) {
  if (!engine_ || !engine_->isLoaded()) {
    setStatus(QStringLiteral("flash analysis needs a loaded engine"));
    return;
  }
  if (tree_.moveNumber() == 0) {
    setStatus(QStringLiteral("nothing to analyse"));
    return;
  }
  ruleSet_ = flashRule_ == 1   ? RuleSet::japanese()
             : flashRule_ == 2 ? RuleSet::korean()
             : flashRule_ == 3 ? RuleSet::aga()
                               : RuleSet::chinese();
  engine_->applyRules(ruleSet_);
  if (flashMaxVisits_ > 0) {
    engine_->sendRaw(QStringLiteral("kata-set-param maxVisits %1").arg(flashMaxVisits_));
  }
  batch_ = std::make_unique<BatchAnalysis>(engine_.get(), &tree_, this);
  batch_->setSkipAnalyzed(!flashOverride_);
  connect(batch_.get(), &BatchAnalysis::progress, this, [this](int index, int total) {
    setStatus(QStringLiteral("flash analysis %1/%2").arg(index + 1).arg(total));
  });
  connect(batch_.get(), &BatchAnalysis::finished, this, [this](int analyzed) {
    setStatus(QStringLiteral("flash analysis finished (%1 positions)").arg(analyzed));
    if (flashAutoExit_ && engine_) {
      engine_->stop();
    }
    if (graph_) graph_->update();
  });
  setStatus(QStringLiteral("flash analysis starting..."));
  if (mode == 2) {
    batch_->startAll(1000);
  } else {
    batch_->start(1000, mode == 1);
  }
}

void MainWindow::onBatchAnalysis() {
  if (!engine_ || !engine_->isLoaded()) {
    QMessageBox::information(this, QStringLiteral("Batch analysis"),
                             QStringLiteral("Load an engine first."));
    return;
  }
  bool ok = false;
  const QStringList modes{QStringLiteral("Main line"),
                          QStringLiteral("Current branch (all variations)")};
  const QString mode = QInputDialog::getItem(this, QStringLiteral("Batch analysis"),
                                             QStringLiteral("Scope:"), modes, 0, false, &ok);
  if (!ok) return;
  const int seconds = QInputDialog::getInt(this, QStringLiteral("Batch analysis"),
                                           QStringLiteral("Seconds per move:"), 2, 1, 60, 1, &ok);
  if (!ok) return;
  ruleSet_ = flashRule_ == 1   ? RuleSet::japanese()
             : flashRule_ == 2 ? RuleSet::korean()
             : flashRule_ == 3 ? RuleSet::aga()
                               : RuleSet::chinese();
  engine_->applyRules(ruleSet_);
  if (flashMaxVisits_ > 0) {
    engine_->sendRaw(QStringLiteral("kata-set-param maxVisits %1").arg(flashMaxVisits_));
  }
  batch_ = std::make_unique<BatchAnalysis>(engine_.get(), &tree_, this);
  batch_->setSkipAnalyzed(!flashOverride_);
  connect(batch_.get(), &BatchAnalysis::progress, this, [this](int index, int total) {
    statusWinrate_->setText(Lang::instance().t(QStringLiteral("batch analysis %1/%2")).arg(index).arg(total));
  });
  connect(batch_.get(), &BatchAnalysis::finished, this, [this](int analyzed) {
    statusWinrate_->setText(
        QStringLiteral("batch analysis finished (%1 positions)").arg(analyzed));
    if (moveList_) moveList_->refresh();
    if (variation_) variation_->refresh();
    if (graph_) {
      const std::vector<int> line = tree_.mainLine();
      for (std::size_t i = 1; i < line.size(); ++i) {
        const double winrate = tree_.winrate(line[i]);
        if (winrate >= 0.0) graph_->setWinrate(static_cast<int>(i), winrate);
      }
    }
  });
  batch_->start(seconds * 1000, mode == modes.first());
  setStatus(QStringLiteral("batch analysis starting..."));
}

void MainWindow::playStoneSound(Stone color) {
  if (!soundEnabled_) return;
  const QString appDir = QCoreApplication::applicationDirPath();
  const QString dir = QDir(appDir).filePath(QStringLiteral("sound"));
  if (Sound::available(dir)) Sound::playStone(dir, color == Stone::Black);
}

void MainWindow::onExportReport() {
  const QString path = QFileDialog::getSaveFileName(
      this, QStringLiteral("Export report"), QStringLiteral("report.html"),
      QStringLiteral("HTML (*.html)"));
  if (path.isEmpty()) return;
  if (exportReportTo(path)) {
    statusWinrate_->setText(Lang::instance().t(QStringLiteral("report saved to %1")).arg(QFileInfo(path).fileName()));
  }
}


bool MainWindow::exportReportTo(const QString& path) const {
  QByteArray image;
  {
    QBuffer buffer(&image);
    buffer.open(QIODevice::WriteOnly);
    renderer_->grab().save(&buffer, "PNG");
  }

  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
  QTextStream out(&file);
  out << "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>LizzieYzy report</title>";
  out << "<style>body{font-family:sans-serif;margin:24px}table{border-collapse:collapse}"
         "td,th{border:1px solid #ccc;padding:4px 8px}</style></head><body>";
  out << "<h1>" << QString::fromStdString(info_.playerBlack) << " vs "
      << QString::fromStdString(info_.playerWhite) << "</h1>";
  out << "<p>Komi " << config_.komi << " &middot; " << tree_.moveNumber() << " moves";
  if (!info_.result.empty()) out << " &middot; result " << QString::fromStdString(info_.result);
  out << "</p>";
  out << "<img src=\"data:image/png;base64," << QString::fromLatin1(image.toBase64()) << "\">";
  out << "<table><tr><th>#</th><th>Move</th><th>Winrate (B)</th><th>Comment</th></tr>";
  for (const int id : tree_.pathTo(tree_.currentId())) {
    const GameTree::Node& node = tree_.node(id);
    if (node.parent < 0) continue;
    QString move = node.pass ? QStringLiteral("pass")
                             : lizzie::pointToGtp(node.x, node.y, tree_.height());
    if (node.color == Stone::White) move = QStringLiteral("W ") + move;
    else move = QStringLiteral("B ") + move;
    const double winrate = node.winrate;
    out << "<tr><td>" << node.data.moveNumber << "</td><td>" << move << "</td><td>"
        << (winrate >= 0.0 ? QString::number(winrate, 'f', 1) + "%" : QString("-")) << "</td><td>"
        << QString::fromStdString(node.comment) << "</td></tr>";
  }
  out << "</table></body></html>";
  return true;
}

QString MainWindow::saveAutoSgf() {
  if (!autoSave_ || tree_.moveNumber() == 0) return QString();
  const QDir base(QCoreApplication::applicationDirPath());
  QDir dir(autoSaveDir_.isEmpty() ? base.filePath(QStringLiteral("save")) : autoSaveDir_);
  if (!dir.exists() && !QDir().mkpath(dir.absolutePath())) return QString();
  const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_hhmmss"));
  const QString path = dir.filePath(QStringLiteral("game_%1.sgf").arg(stamp));
  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return QString();
  file.write(sgfText().toUtf8());
  statusWinrate_->setText(Lang::instance().t(QStringLiteral("auto-saved %1")).arg(QFileInfo(path).fileName()));
  return path;
}

void MainWindow::onGameInfo() {
  QDialog dialog(this);
  dialog.setWindowTitle(QStringLiteral("Game info"));
  auto* layout = new QVBoxLayout(&dialog);
  auto* form = new QFormLayout();
  layout->addLayout(form);

  auto* black = new QLineEdit(QString::fromStdString(info_.playerBlack), &dialog);
  auto* white = new QLineEdit(QString::fromStdString(info_.playerWhite), &dialog);
  auto* date = new QLineEdit(QString::fromStdString(info_.date), &dialog);
  auto* event = new QLineEdit(QString::fromStdString(info_.event), &dialog);
  auto* result = new QLineEdit(QString::fromStdString(info_.result), &dialog);
  auto* komi = new QDoubleSpinBox(&dialog);
  komi->setRange(0.0, 400.0);
  komi->setDecimals(1);
  komi->setSingleStep(0.5);
  komi->setValue(info_.komi);

  form->addRow(QStringLiteral("Black"), black);
  form->addRow(QStringLiteral("White"), white);
  form->addRow(QStringLiteral("Date"), date);
  form->addRow(QStringLiteral("Event"), event);
  form->addRow(QStringLiteral("Result"), result);
  form->addRow(QStringLiteral("Komi"), komi);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

  if (dialog.exec() != QDialog::Accepted) return;
  info_.playerBlack = black->text().toStdString();
  info_.playerWhite = white->text().toStdString();
  info_.date = date->text().toStdString();
  info_.event = event->text().toStdString();
  info_.result = result->text().toStdString();
  info_.komi = komi->value();
  config_.komi = info_.komi;
  if (engine_ && engine_->isLoaded()) engine_->setKomi(info_.komi);
  updateStatus();
}

void MainWindow::onToggleClock() {
  if (!clockRunning_ && !timeControl_.enabled()) {
    setStatus(QStringLiteral("set a time control first"));
    return;
  }
  clockRunning_ = !clockRunning_;
  if (clockRunning_ && blackSeconds_ == 0 && whiteSeconds_ == 0) {
    blackSeconds_ = timeControl_.mainTimeSec;
    whiteSeconds_ = timeControl_.mainTimeSec;
  }
  if (clockRunning_) {
    clockTimer_->start();
  } else {
    clockTimer_->stop();
  }
  updateClockLabel();
}

void MainWindow::onClockTick() {
  if (!clockRunning_) return;
  int& seconds = tree_.blacksTurn() ? blackSeconds_ : whiteSeconds_;
  --seconds;
  if (seconds < 0) {
    if (timeControl_.byoCount > 0 && timeControl_.byoTimeSec > 0) {
      seconds = timeControl_.byoTimeSec;
    } else {
      seconds = 0;
      clockRunning_ = false;
      clockTimer_->stop();
      setStatus(QStringLiteral("time out"));
    }
  }
  updateClockLabel();
  if (engine_ && engine_->isLoaded() && seconds % 5 == 0) {
    engine_->setTimeLeft(tree_.blacksTurn() ? Stone::Black : Stone::White, seconds,
                         timeControl_.byoCount);
  }
}

void MainWindow::updateClockLabel() {
  if (!statusTime_) return;
  if (!timeControl_.enabled() && !clockRunning_) {
    statusTime_->setText(Lang::instance().t(QStringLiteral("time: none")));
    return;
  }
  const auto format = [](int total) {
    return QStringLiteral("%1:%2")
        .arg(total / 60, 2, 10, QLatin1Char('0'))
        .arg(total % 60, 2, 10, QLatin1Char('0'));
  };
  statusTime_->setText(
      QStringLiteral("B %1 / W %2").arg(format(blackSeconds_), format(whiteSeconds_)));
}
void MainWindow::onForward() {
  if (!tree_.forward()) return;
  applyTreeToBoard();
  syncEnginePosition();
  restartAnalysisIfNeeded();
  updateStatus();
}

void MainWindow::onManageEngines() {
  const QString path = AppConfig::defaultPath();
  EngineManagerDialog dialog(config_.engines, this);
  if (dialog.exec() != QDialog::Accepted) return;
  config_.engines = dialog.engines();
  if (!config_.saveTo(path)) {
    QMessageBox::warning(this, QStringLiteral("Engines"),
                         QStringLiteral("Cannot write config.txt."));
    return;
  }
  if (engineCombo_) {
    engineCombo_->clear();
    for (const EngineEntry& entry : config_.engines) {
      engineCombo_->addItem(entry.name.isEmpty() ? entry.command : entry.name);
    }
    engineCombo_->setCurrentIndex(config_.defaultEngineIndex());
    // Switching the engine in the toolbar starts it right away (引擎快速切换).
    connect(engineCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int index) {
              if (engineSwitchInProgress_) return;
              if (index < 0 || index >= config_.engines.size()) return;
              if (!engine_ || !engine_->isLoaded()) return;
              const QString command = config_.engines.at(index).command.trimmed();
              if (command.isEmpty() || command == currentEngineCommand_) return;
              engineSwitchInProgress_ = true;
              startEngine(command, tree_.width(), tree_.height(), config_.komi);
              engineSwitchInProgress_ = false;
            });
    engineCombo_->setEnabled(!config_.engines.isEmpty());
  }
  statusWinrate_->setText(Lang::instance().t(QStringLiteral("saved %1 engines")).arg(config_.engines.size()));
}

void MainWindow::openSgfFile(const QString& path) {
  if (path.isEmpty()) return;
  openSgfPath(path);
}

void MainWindow::closeEvent(QCloseEvent* event) {
  saveAutoSgf();
  QSettings settings;
  settings.setValue(QStringLiteral("window/geometry"), saveGeometry());
  settings.setValue(QStringLiteral("window/state"), saveState());
  settings.setValue(QStringLiteral("window/state"), saveState());
  settings.setValue(QStringLiteral("view/zoom"), renderer_->zoom());
  QMainWindow::closeEvent(event);
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {  if (event->mimeData()->hasUrls()) {
    for (const QUrl& url : event->mimeData()->urls()) {
      if (url.toLocalFile().endsWith(QStringLiteral(".sgf"), Qt::CaseInsensitive)) {
        event->acceptProposedAction();
        return;
      }
    }
  }
}

void MainWindow::dropEvent(QDropEvent* event) {
  for (const QUrl& url : event->mimeData()->urls()) {
    const QString path = url.toLocalFile();
    if (path.endsWith(QStringLiteral(".sgf"), Qt::CaseInsensitive)) {
      openSgfPath(path);
      event->acceptProposedAction();
      return;
    }
  }
}

void MainWindow::onChooseTheme() {
  const QString assets = Theme::instance().assetsDirectory();
  if (assets.isEmpty()) {
    QMessageBox::information(this, QStringLiteral("Theme"),
                             QStringLiteral("No theme directory configured."));
    return;
  }
  QStringList themes;
  const QStringList entries =
      QDir(assets).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
  for (const QString& entry : entries) {
    if (QFile::exists(QDir(assets).filePath(entry + QStringLiteral("/theme.txt")))) {
      themes << entry;
    }
  }
  if (themes.isEmpty()) {
    QMessageBox::information(this, QStringLiteral("Theme"),
                             QStringLiteral("No themes found next to the executable."));
    return;
  }
  const QString current = QFileInfo(Theme::instance().directory).fileName();
  bool ok = false;
  const QString choice = QInputDialog::getItem(this, QStringLiteral("Theme"),
                                               QStringLiteral("Theme:"), themes,
                                               themes.indexOf(current), false, &ok);
  if (!ok || choice.isEmpty() || choice == current) return;

  Theme::instance().load(QDir(assets).filePath(choice));
  config_.theme = choice;
  config_.saveTo(AppConfig::defaultPath());
  const QString uiFont = Theme::instance().uiFontName;
  if (!uiFont.isEmpty() && uiFont != QStringLiteral("Lizzie Default")) {
    qApp->setFont(QFont(uiFont, qApp->font().pointSize()));
  }
  renderer_->update();
  statusWinrate_->setText(Lang::instance().t(QStringLiteral("theme: %1")).arg(choice));
}

void MainWindow::onOpenSgf() {
  const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Open SGF"), {},
                                                    QStringLiteral("SGF files (*.sgf);;All files (*)"));
  if (path.isEmpty()) return;
  openSgfPath(path);
}

void MainWindow::onOpenGib() {
  const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Open GIB"), {},
                                                    QStringLiteral("GIB files (*.gib);;All files (*)"));
  if (path.isEmpty()) return;
  openGibPath(path);
}

void MainWindow::setLanguageForTest(const QString& code) {
  Lang::instance().setLanguage(Lang::languageFromCode(code));
  Lang::instance().localize(this);
}

QString MainWindow::menuFileTextForTest() const {
  const QMenuBar* bar = menuBar();
  if (!bar || bar->actions().isEmpty()) return QString();
  return bar->actions().first()->text();
}

bool MainWindow::openGibForTest(const QString& path) {
  openGibPath(path);
  return tree_.moveNumber() > 0;
}

void MainWindow::openGibPath(const QString& path) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) {
    QMessageBox::warning(this, QStringLiteral("GIB"), QStringLiteral("Cannot read the file."));
    return;
  }
  const GibGame game = parseGib(file.readAll().toStdString());
  if (game.moves.empty()) {
    QMessageBox::warning(this, QStringLiteral("GIB"), QStringLiteral("No moves found."));
    return;
  }
  tree_.setSize(game.size, game.size);
  for (const SgfMove& move : game.moves) {
    if (move.pass) {
      tree_.pass(move.color);
    } else {
      tree_.play(move.x, move.y, move.color);
    }
  }
  info_.playerBlack = game.blackPlayer;
  info_.playerWhite = game.whitePlayer;
  info_.komi = game.komi;
  config_.komi = game.komi;
  sgfPath_ = path;
  applyTreeToBoard();
  syncEnginePosition();
  renderer_->clearAnalysis();
  if (candidates_) candidates_->clear();
  if (graph_) graph_->clear();
  statusWinrate_->setText(Lang::instance().t(QStringLiteral("loaded GIB: %1 moves")).arg(tree_.moveNumber()));
  setWindowTitle(QStringLiteral("LizzieYzy C++ - %1").arg(QFileInfo(path).fileName()));
  rememberRecent(path);
}

void MainWindow::updateRecentMenu() {
  if (!recentMenu_) return;
  recentMenu_->clear();
  const QStringList recent = QSettings().value(QStringLiteral("recentFiles")).toStringList();
  if (recent.isEmpty()) {
    QAction* none = recentMenu_->addAction(QStringLiteral("(none)"));
    none->setEnabled(false);
    return;
  }
  for (const QString& path : recent) {
    recentMenu_->addAction(QFileInfo(path).fileName(), this,
                           [this, path]() { openSgfPath(path); });
  }
}

bool MainWindow::applySgfText(const QString& text) {
  const SgfTree sgf = parseSgfTree(text.toStdString());
  if (sgf.children.empty() && sgf.size < 2 && sgf.setupBlack.empty()) return false;
  if (engine_) {
    engine_->stop();
    engine_.reset();
  }
  tree_.setSize(sgf.size, sgf.size);
  if (!sgf.setupBlack.empty()) {
    Board scratch(sgf.size, sgf.size);
    for (const auto& point : sgf.setupBlack) {
      scratch.setStone(point.first, point.second, Stone::Black);
    }
    BoardData data = scratch.data();
    data.blackToPlay = false;
    data.lastX = -1;
    data.lastY = -1;
    data.lastColor = Stone::Empty;
    data.moveNumber = 0;
    tree_.setRootData(data);
  }
  // Walk the SGF tree: replay each node, attach comments, then visit children.
  std::function<void(const SgfTreeNode&)> visit = [&](const SgfTreeNode& node) {
    if (node.color != Stone::Empty) {
      if (node.pass) {
        tree_.pass(node.color);
      } else {
        tree_.play(node.x, node.y, node.color);
      }
    }
    const int id = tree_.currentId();
    if (!node.comment.empty()) tree_.setComment(id, node.comment);
    if (!node.markups.empty()) tree_.setMarkups(id, node.markups);
    for (const SgfTreeNode& child : node.children) {
      visit(child);
      tree_.goTo(id);
    }
  };
  for (const SgfTreeNode& child : sgf.children) {
    visit(child);
    tree_.goTo(0);
  }
  // Leave the board on the last move of the main line.
  while (!tree_.children(tree_.currentId()).empty()) {
    if (!tree_.forward(0)) break;
  }
  info_.playerBlack = sgf.playerBlack;
  info_.playerWhite = sgf.playerWhite;
  info_.date = sgf.date;
  info_.event = sgf.event;
  info_.result = sgf.result;
  info_.komi = sgf.komi;
  applyTreeToBoard();
  syncEnginePosition();
  renderer_->clearAnalysis();
  if (candidates_) candidates_->clear();
  if (graph_) graph_->clear();
  statusWinrate_->setText(Lang::instance().t(QStringLiteral("loaded %1 moves")).arg(board_.moveNumber()));
  return true;
}

void MainWindow::openSgfPath(const QString& path) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) {
    QMessageBox::warning(this, QStringLiteral("SGF"), QStringLiteral("Cannot read the file."));
    return;
  }
  if (!applySgfText(QString::fromUtf8(file.readAll()))) {
    QMessageBox::warning(this, QStringLiteral("SGF"), QStringLiteral("No moves found."));
    return;
  }
  sgfPath_ = path;
  setWindowTitle(QStringLiteral("LizzieYzy C++ - %1").arg(QFileInfo(path).fileName()));
  rememberRecent(path);
}

void MainWindow::rememberRecent(const QString& path) {
  QSettings settings;
  QStringList recent = settings.value(QStringLiteral("recentFiles")).toStringList();
  recent.removeAll(path);
  recent.prepend(path);
  while (recent.size() > 10) recent.removeLast();
  settings.setValue(QStringLiteral("recentFiles"), recent);
  updateRecentMenu();
}

QString MainWindow::sgfText() const {
  SgfTree sgfOut;
  sgfOut.size = tree_.width();
  sgfOut.komi = config_.komi;
  sgfOut.playerBlack = info_.playerBlack;
  sgfOut.playerWhite = info_.playerWhite;
  sgfOut.date = info_.date;
  sgfOut.event = info_.event;
  sgfOut.result = info_.result;
  const BoardData& rootData = tree_.node(0).data;
  if (!rootData.blackToPlay) {
    for (int y = 0; y < tree_.height(); ++y) {
      for (int x = 0; x < tree_.width(); ++x) {
        const std::size_t index = static_cast<std::size_t>(y * tree_.width() + x);
        if (index < rootData.stones.size() && rootData.stones[index] == Stone::Black) {
          sgfOut.setupBlack.push_back({x, y});
        }
      }
    }
  }
  std::function<SgfTreeNode(int)> convert = [&](int id) {
    const GameTree::Node& node = tree_.node(id);
    SgfTreeNode out;
    out.color = node.color;
    out.x = node.x;
    out.y = node.y;
    out.pass = node.pass;
    out.comment = node.comment;
    out.markups = node.markups;
    for (const int child : node.children) out.children.push_back(convert(child));
    return out;
  };
  for (const int child : tree_.children(0)) sgfOut.children.push_back(convert(child));
  return QString::fromStdString(writeSgfTree(sgfOut));
}

void MainWindow::onSaveSgf() {
  const QString suggested = sgfPath_.isEmpty()
                                ? QStringLiteral("game.sgf")
                                : QFileInfo(sgfPath_).fileName();
  const QString path = QFileDialog::getSaveFileName(
      this, QStringLiteral("Save SGF"), suggested, QStringLiteral("SGF files (*.sgf)"));
  if (path.isEmpty()) return;
  const std::string text = sgfText().toStdString();
  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    QMessageBox::warning(this, QStringLiteral("SGF"), QStringLiteral("Cannot write the file."));
    return;
  }
  file.write(QByteArray::fromStdString(text));
  sgfPath_ = path;
  rememberRecent(path);
  statusWinrate_->setText(Lang::instance().t(QStringLiteral("saved %1")).arg(QFileInfo(path).fileName()));
}

void MainWindow::onMatchMove(int number, Stone color, const QString& move) {
  if (move.compare(QStringLiteral("pass"), Qt::CaseInsensitive) == 0) {
    tree_.pass(color);
  } else if (const auto coord = lizzie::gtpToPoint(move, tree_.width(), tree_.height())) {
    tree_.play(coord->x(), coord->y(), color);
  }
  applyTreeToBoard();
  updateStatus();
  statusWinrate_->setText(Lang::instance().t(QStringLiteral("move %1  %2 %3"))
                              .arg(number)
                              .arg(color == Stone::Black ? QStringLiteral("B") : QStringLiteral("W"))
                              .arg(move));
}

void MainWindow::onMatchFinished(const QString& result) {
  saveAutoSgf();
  ++matchesPlayed_;
  if (matchesPlayed_ < matchRounds_) {
    statusEngine_->setText(QStringLiteral("match %1/%2 finished: %3")
                               .arg(matchesPlayed_)
                               .arg(matchRounds_)
                               .arg(result));
    QTimer::singleShot(300, this, [this]() { startMatchRound(); });
    return;
  }
  statusEngine_->setText(QStringLiteral("match finished: %1").arg(result));
  QMessageBox::information(this, QStringLiteral("Engine match"),
                           QStringLiteral("Finished: %1").arg(result));
}

bool MainWindow::startEngine(const QString& command, int width, int height, double komi) {
  if (command.trimmed().isEmpty()) return false;
  engine_ = std::make_unique<Leelaz>(this);
  engine_->setAnalyzeOwnership(heatmapEnabled_);
  connect(engine_.get(), &Leelaz::logLine, this,
          [this](const QString& line) { appendEngineLog(line); });
  if (consoleDialog_) consoleDialog_->setEngine(engine_.get());
  connect(engine_.get(), &Leelaz::analysis, this, &MainWindow::onAnalysis);
  connect(engine_.get(), &Leelaz::genmoveReady, this, &MainWindow::onGenmove);
  connect(engine_.get(), &Leelaz::stopped, this, [this]() {
    analyzing_ = false;
    if (analyzeAction_) analyzeAction_->setChecked(false);
    statusEngine_->setText(QStringLiteral("engine exited"));
  });
  connect(engine_.get(), &Leelaz::ready, this, [this, width, height, komi]() {
    statusEngine_->setText(
        QStringLiteral("%1 %2").arg(engine_->engineName(), engine_->engineVersion()));
    if (width >= 2 && height >= 2 && (width != tree_.width() || height != tree_.height())) {
      tree_.setSize(width, height);
      applyTreeToBoard();
    }
    engine_->setBoardSize(tree_.width(), tree_.height());
    engine_->setKomi(komi);
    engine_->applyRules(ruleSet_);
    if (timeControl_.enabled()) engine_->setTimeSettings(timeControl_);
    applyEngineParameters();
    if (config_.playPonder) {
      // Let the window breathe right after the model loads before starting analysis.
      QTimer::singleShot(350, this, [this]() {
        if (!engine_ || !engine_->isLoaded() || !config_.playPonder) return;
        analyzing_ = true;
        if (analyzeAction_) analyzeAction_->setChecked(true);
        restartAnalysisIfNeeded();
      });
    } else {
      restartAnalysisIfNeeded();
    }
  });

  if (!engine_->start(command.trimmed())) {
    engine_.reset();
    QMessageBox::warning(
        this, QStringLiteral("Engine"),
        QStringLiteral("Failed to start the engine:\n%1\n\nCheck the command in the engine "
                       "manager or the model paths.")
            .arg(command));
    return false;
  }
  statusEngine_->setText(QStringLiteral("starting engine..."));
  return true;
}

void MainWindow::onNewGameDialog() {
  QDialog dialog(this);
  dialog.setWindowTitle(QStringLiteral("New game"));
  auto* layout = new QVBoxLayout(&dialog);
  auto* form = new QFormLayout();
  layout->addLayout(form);

  auto* sizeBox = new QComboBox(&dialog);
  for (int size : {9, 11, 13, 19}) sizeBox->addItem(QString::number(size), size);
  sizeBox->addItem(QStringLiteral("Custom"), 0);
  auto* customWidth = new QSpinBox(&dialog);
  customWidth->setRange(2, 25);
  customWidth->setValue(board_.width());
  customWidth->setEnabled(false);
  auto* customHeight = new QSpinBox(&dialog);
  customHeight->setRange(2, 25);
  customHeight->setValue(board_.height());
  customHeight->setEnabled(false);

  sizeBox->setCurrentIndex(sizeBox->findData(board_.width() == board_.height() ? board_.width() : 0));
  if (sizeBox->currentIndex() < 0) sizeBox->setCurrentIndex(2);

  auto* komiBox = new QDoubleSpinBox(&dialog);
  komiBox->setRange(0.0, 400.0);
  komiBox->setSingleStep(0.5);
  komiBox->setDecimals(1);
  komiBox->setValue(config_.komi);

  auto* handicapBox = new QSpinBox(&dialog);
  handicapBox->setRange(0, 9);

  auto* colorBox = new QComboBox(&dialog);
  colorBox->addItem(QStringLiteral("Black"));
  colorBox->addItem(QStringLiteral("White"));

  form->addRow(QStringLiteral("Board size"), sizeBox);
  form->addRow(QStringLiteral("Width"), customWidth);
  form->addRow(QStringLiteral("Height"), customHeight);
  form->addRow(QStringLiteral("Komi"), komiBox);
  form->addRow(QStringLiteral("Handicap"), handicapBox);
  connect(handicapBox, QOverload<int>::of(&QSpinBox::valueChanged), komiBox,
          [komiBox](int value) { komiBox->setValue(value > 0 ? 0.5 : 7.5); });
  form->addRow(QStringLiteral("Human colour"), colorBox);

  auto* timeBox = new QComboBox(&dialog);
  timeBox->addItem(QStringLiteral("No time control"), 0);
  timeBox->addItem(QStringLiteral("Byo-yomi"), 1);
  timeBox->addItem(QStringLiteral("Fischer"), 2);
  timeBox->addItem(QStringLiteral("Absolute"), 3);
  timeBox->setCurrentIndex(
      std::clamp(static_cast<int>(timeControl_.effectiveSystem()), 0, 3));
  auto* mainTime = new QSpinBox(&dialog);
  mainTime->setRange(0, 600);
  mainTime->setSuffix(QStringLiteral(" min"));
  mainTime->setValue(timeControl_.mainTimeSec / 60);
  auto* byoTime = new QSpinBox(&dialog);
  byoTime->setRange(0, 600);
  byoTime->setSuffix(QStringLiteral(" s"));
  byoTime->setValue(timeControl_.byoTimeSec);
  auto* byoPeriods = new QSpinBox(&dialog);
  byoPeriods->setRange(0, 20);
  byoPeriods->setValue(timeControl_.byoCount);
  auto* incrementTime = new QSpinBox(&dialog);
  incrementTime->setRange(0, 600);
  incrementTime->setSuffix(QStringLiteral(" s"));
  incrementTime->setValue(timeControl_.incrementSec);
  form->addRow(QStringLiteral("Time control"), timeBox);
  form->addRow(QStringLiteral("Main time"), mainTime);
  form->addRow(QStringLiteral("Byo-yomi time"), byoTime);
  form->addRow(QStringLiteral("Byo-yomi periods"), byoPeriods);
  form->addRow(QStringLiteral("Increment"), incrementTime);
  const auto syncTimeFields = [=](int index) {
    mainTime->setEnabled(index != 0);
    byoTime->setEnabled(index == 1);
    byoPeriods->setEnabled(index == 1);
    incrementTime->setEnabled(index == 2);
  };
  connect(timeBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, syncTimeFields);
  syncTimeFields(timeBox->currentIndex());


  connect(sizeBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
          [sizeBox, customWidth, customHeight](int) {
            const bool custom = sizeBox->currentData().toInt() == 0;
            customWidth->setEnabled(custom);
            customHeight->setEnabled(custom);
          });

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

  if (dialog.exec() != QDialog::Accepted) return;

  const int preset = sizeBox->currentData().toInt();
  const int width = preset == 0 ? customWidth->value() : preset;
  const int height = preset == 0 ? customHeight->value() : preset;
  const double komi = komiBox->value();

  if (graph_) graph_->clear();
  if (engine_) {
    engine_->stop();
    engine_.reset();
  }
  const int handicap = handicapBox->value();
  tree_.setSize(width, height);
  if (handicap > 0) {
    Board scratch(width, height);
    for (const auto& point : handicapPoints(handicap, width, height)) {
      scratch.setStone(point.first, point.second, Stone::Black);
    }
    BoardData data = scratch.data();
    data.blackToPlay = false;
    data.lastX = -1;
    data.lastY = -1;
    data.lastColor = Stone::Empty;
    data.moveNumber = 0;
    tree_.setRootData(data);
  }
  applyTreeToBoard();
  renderer_->clearAnalysis();
  if (candidates_) candidates_->clear();
  if (komiBox->value() != config_.komi) config_.komi = komi;
  renderer_->update();
  statusWinrate_->clear();
  updateStatus();
}

void MainWindow::onToggleAnalyze() {
  if (!engine_) {
    QMessageBox::information(this, QStringLiteral("Engine"),
                             QStringLiteral("Load an engine first."));
    analyzeAction_->setChecked(false);
    return;
  }
  analyzing_ = analyzeAction_->isChecked();
  if (analyzing_) {
    engine_->beginAnalyze(board_.blacksTurn() ? Stone::Black : Stone::White, analyzeIntervalMs_);
  } else {
    engine_->stopAnalyze();
  }
}

void MainWindow::onEngineMove() {
  if (!engine_) {
    QMessageBox::information(this, QStringLiteral("Engine"),
                             QStringLiteral("Load an engine first."));
    return;
  }
  if (foxTurn_ != Stone::Empty) {
    engine_->genmove(foxTurn_);
    return;
  }
  engine_->genmove(board_.blacksTurn() ? Stone::Black : Stone::White);
}

void MainWindow::setTryPlayForTest(bool enabled) {
  tryPlayMode_ = enabled;
  if (!enabled) {
    applyTreeToBoard();
    syncEnginePosition();
  }
}

void MainWindow::onMovePlayed(int x, int y, Stone color) {
  if (tryPlayMode_) {
    if (board_.at(x, y) != Stone::Empty) return;
    if (!board_.place(x, y, color)) return;
    renderer_->update();
    syncEnginePosition();
    return;
  }
  tree_.play(x, y, color);
  applyTreeToBoard();
  playStoneSound(color);
  if (engine_) {
    engine_->play(color, coordinateFromPoint(x, y));
  }
  maybeEngineReply();
  if (engine_ && engine_->isLoaded() && timeControl_.enabled()) {
    engine_->setTimeLeft(color, color == Stone::Black ? blackSeconds_ : whiteSeconds_,
                         timeControl_.byoCount);
  }
  restartAnalysisIfNeeded();
  updateStatus();
}

void MainWindow::onAnalysis(const AnalysisInfo& info) {
  pendingAnalysis_ = info;
  if (analysisPending_) return;
  analysisPending_ = true;
  QTimer::singleShot(30, this, [this]() {
    analysisPending_ = false;
    applyAnalysis(pendingAnalysis_);
  });
}

void MainWindow::applyAnalysis(const AnalysisInfo& info) {
  renderer_->setAnalysis(info);
  if (candidates_) candidates_->setAnalysis(info);
  lastAnalysis_ = info;
  if (floatBoard_ && floatBoard_->isVisible()) {
    floatBoard_->renderer()->setAnalysis(info);
  }
  if (!info.moves.empty()) {
    const MoveInfo& best = info.moves.front();
    if (statusLead_) {
      const double lead = board_.blacksTurn() ? best.scoreMean : -best.scoreMean;
      statusLead_->setText(QStringLiteral("%1+%2")
                               .arg(lead >= 0 ? QStringLiteral("B") : QStringLiteral("W"))
                               .arg(std::abs(lead), 0, 'f', 1));
    }
    if (graph_) {
      const double black =
          board_.blacksTurn() ? best.winrate * 100.0 : (1.0 - best.winrate) * 100.0;
      graph_->setWinrate(board_.moveNumber(), black);
      const double previous = tree_.winrate(tree_.currentId());
      if (previous < 0.0 || std::abs(previous - black) > 0.1) {
        tree_.setWinrate(tree_.currentId(), black);
        if (moveList_) moveList_->refresh();
        if (variation_) variation_->refresh();
      }
    }
    statusWinrate_->setText(Lang::instance().t(QStringLiteral("%1 %2%  visits %3"))
                                .arg(best.move)
                                .arg(best.winrate * 100.0, 0, 'f', 2)
                                .arg(best.visits));
  }
}

void MainWindow::onGenmove(const QString& move) {
  if (foxTurn_ != Stone::Empty && fox_ && fox_->isConnected()) {
    fox_->sendPlay(foxTurn_, move);
    foxTurn_ = Stone::Empty;
    return;
  }
  const auto coord = lizzie::gtpToPoint(move, board_.width(), board_.height());
  const Stone color = tree_.blacksTurn() ? Stone::Black : Stone::White;
  if (coord) {
    tree_.play(coord->x(), coord->y(), color);
    applyTreeToBoard();
    playStoneSound(color);
    restartAnalysisIfNeeded();
  } else if (move.compare(QStringLiteral("pass"), Qt::CaseInsensitive) == 0) {
    tree_.pass(color);
    applyTreeToBoard();
    checkGameEnd();
  } else if (move.compare(QStringLiteral("resign"), Qt::CaseInsensitive) == 0) {
    setStatus(QStringLiteral("engine resigned"));
  }
  updateStatus();
  if (autoPlayMode_ && engine_ && engine_->isLoaded()) {
    const GameTree::Node& current = tree_.node(tree_.currentId());
    const bool bothPassed =
        current.pass && current.parent > 0 && tree_.node(current.parent).pass;
    if (bothPassed) {
      autoPlayMode_ = false;
      setStatus(QStringLiteral("auto play finished (two passes)"));
      return;
    }
    QTimer::singleShot(autoPlayDelayMs_, this, [this]() {
      if (autoPlayMode_ && engine_ && engine_->isLoaded()) {
        engine_->genmove(tree_.blacksTurn() ? Stone::Black : Stone::White);
      }
    });
  }
}

void MainWindow::restartAnalysisIfNeeded() {
  if (!engine_ || !analyzing_) return;
  engine_->stopAnalyze();
  engine_->beginAnalyze(board_.blacksTurn() ? Stone::Black : Stone::White, analyzeIntervalMs_);
}

void MainWindow::setStatus(const QString& english) {
  if (statusWinrate_) statusWinrate_->setText(Lang::instance().t(english));
}

bool MainWindow::isGomokuWin(int x, int y, Stone color) const {
  if (!board_.isValid(x, y) || board_.at(x, y) != color) return false;
  static const int dirs[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
  for (const auto& dir : dirs) {
    int count = 1;
    for (const int sign : {1, -1}) {
      int cx = x + dir[0] * sign;
      int cy = y + dir[1] * sign;
      while (board_.isValid(cx, cy) && board_.at(cx, cy) == color) {
        ++count;
        cx += dir[0] * sign;
        cy += dir[1] * sign;
      }
    }
    if (count >= 5) return true;
  }
  return false;
}

void MainWindow::onCandidateOrder() {
  QDialog dialog(this);
  dialog.setWindowTitle(QStringLiteral("Candidate info order"));
  auto* layout = new QVBoxLayout(&dialog);
  auto* list = new QListWidget(&dialog);
  const QStringList names = {QStringLiteral("Move"), QStringLiteral("Winrate"),
                             QStringLiteral("Score"), QStringLiteral("Visits"),
                             QStringLiteral("PV")};
  QVector<int> order = candidates_ ? candidates_->columnOrder() : QVector<int>{0, 1, 2, 3, 4};
  for (const int column : order) list->addItem(names.at(column));
  layout->addWidget(list);
  auto* row = new QHBoxLayout();
  auto* up = new QPushButton(QStringLiteral("Move up"), &dialog);
  auto* down = new QPushButton(QStringLiteral("Move down"), &dialog);
  row->addWidget(up);
  row->addWidget(down);
  layout->addLayout(row);
  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  connect(up, &QPushButton::clicked, &dialog, [list]() {
    const int rowIndex = list->currentRow();
    if (rowIndex <= 0) return;
    QListWidgetItem* item = list->takeItem(rowIndex);
    list->insertItem(rowIndex - 1, item);
    list->setCurrentRow(rowIndex - 1);
  });
  connect(down, &QPushButton::clicked, &dialog, [list]() {
    const int rowIndex = list->currentRow();
    if (rowIndex < 0 || rowIndex >= list->count() - 1) return;
    QListWidgetItem* item = list->takeItem(rowIndex);
    list->insertItem(rowIndex + 1, item);
    list->setCurrentRow(rowIndex + 1);
  });
  if (dialog.exec() != QDialog::Accepted) return;
  QVector<int> newOrder;
  for (int i = 0; i < list->count(); ++i) {
    const int index = names.indexOf(list->item(i)->text());
    if (index >= 0) newOrder << index;
  }
  if (newOrder.size() != 5) return;
  if (candidates_) candidates_->setColumnOrder(newOrder);
  QStringList stored;
  for (const int column : newOrder) stored << QString::number(column);
  QSettings().setValue(QStringLiteral("view/candidateOrder"), stored.join(QLatin1Char(',')));
}

void MainWindow::updateStatus() {
  if (moveList_) moveList_->refresh();
  if (statusInfo_) {
    const BoardData& data = tree_.currentData();
    statusInfo_->setText(Lang::instance().t(QStringLiteral("komi %1  moves %2  B%3/W%4"))
                             .arg(config_.komi, 0, 'f', 1)
                             .arg(tree_.moveNumber())
                             .arg(data.blackCaptures)
                             .arg(data.whiteCaptures));
  }
}

bool MainWindow::pasteForTest(const QString& text) { return applySgfText(text); }

void MainWindow::passForTest() { onPass(); }

QString MainWindow::resultForTest() const { return QString::fromStdString(info_.result); }

QString MainWindow::analysisSummaryForTest() const {
  QString text;
  for (std::size_t i = 0; i < lastAnalysis_.moves.size(); ++i) {
    const MoveInfo& move = lastAnalysis_.moves[i];
    text += QStringLiteral("#%1 %2 %3% visits %4\n")
                .arg(static_cast<int>(i) + 1)
                .arg(move.move)
                .arg(move.winrate * 100.0, 0, 'f', 1)
                .arg(move.visits);
  }
  return text;
}

QString MainWindow::pureSgfForTest() const { return sgfTextPure(); }

QString MainWindow::pureBranchForTest() const {
  return sgfTextPureForPath(tree_.pathTo(tree_.currentId()));
}

void MainWindow::setAutoSaveForTest(bool enabled, const QString& dir) {
  autoSave_ = enabled;
  autoSaveDir_ = dir;
}

QString MainWindow::autoSaveForTest() { return saveAutoSgf(); }

void MainWindow::undoForTest() { onUndo(); }

bool MainWindow::startEngineForTest(const QString& command) {
  return startEngine(command, tree_.width(), tree_.height(), config_.komi);
}

bool MainWindow::engineLoadedForTest() const { return engine_ && engine_->isLoaded(); }

void MainWindow::sendEngineRawForTest(const QString& command) {
  if (engine_) engine_->sendRaw(command);
}

QString MainWindow::engineStatusForTest() const {
  return statusEngine_ ? statusEngine_->text() : QString();
}

void MainWindow::engineMoveForTest() { onEngineMove(); }

bool MainWindow::startFoxForTest() { return fox_ && fox_->listen(0); }

quint16 MainWindow::foxPortForTest() const { return fox_ ? fox_->port() : 0; }

void MainWindow::flattenForTest() { onFlatten(); }


QString MainWindow::sgfTextPure() const { return sgfTextPureForPath(tree_.mainLine()); }

QString MainWindow::sgfTextPureForPath(const std::vector<int>& path, bool includeComments) const {
  SgfTree out;
  out.size = tree_.width();
  out.komi = config_.komi;
  out.playerBlack = info_.playerBlack;
  out.playerWhite = info_.playerWhite;
  out.date = info_.date;
  out.event = info_.event;
  out.result = info_.result;
  for (std::size_t i = 1; i < path.size(); ++i) {
    const GameTree::Node& node = tree_.node(path[i]);
    SgfTreeNode move;
    move.color = node.color;
    move.x = node.x;
    move.y = node.y;
    move.pass = node.pass;
    out.children.push_back(move);
  }
  // The linear writer expects nested nodes; use the tree writer on a flat chain.
  SgfTree chain;
  chain.size = out.size;
  chain.komi = out.komi;
  chain.playerBlack = out.playerBlack;
  chain.playerWhite = out.playerWhite;
  chain.date = out.date;
  chain.event = out.event;
  chain.result = out.result;
  if (!out.children.empty()) {
    SgfTreeNode root = out.children.front();
    SgfTreeNode* tail = &root;
    for (std::size_t i = 1; i < out.children.size(); ++i) {
      tail->children.push_back(out.children[i]);
      tail = &tail->children.back();
    }
    chain.children.push_back(root);
  }
  return QString::fromStdString(writeSgfTree(chain));
}

QString MainWindow::analysisSummary() const {
  QString summary = QStringLiteral("LizzieYzy C++ analysis\n");
  const int count = std::min<int>(5, static_cast<int>(lastAnalysis_.moves.size()));
  for (int i = 0; i < count; ++i) {
    const MoveInfo& move = lastAnalysis_.moves[static_cast<std::size_t>(i)];
    QString pv;
    for (const QString& token : move.pv) {
      if (!pv.isEmpty()) pv += QLatin1Char(' ');
      pv += token;
    }
    summary += QStringLiteral("#%1 %2  %3%  score %4  visits %5  pv %6\n")
                   .arg(i + 1)
                   .arg(move.move)
                   .arg(move.winrate * 100.0, 0, 'f', 2)
                   .arg(move.scoreMean, 0, 'f', 2)
                   .arg(move.visits)
                   .arg(pv);
  }
  return summary;
}



void MainWindow::setHandicapPositionForTest(int count) {
  tree_.setSize(19, 19);
  Board scratch(19, 19);
  for (const auto& point : handicapPoints(count, 19, 19)) {
    scratch.setStone(point.first, point.second, Stone::Black);
  }
  BoardData data = scratch.data();
  data.blackToPlay = false;
  data.lastX = -1;
  data.lastY = -1;
  data.lastColor = Stone::Empty;
  data.moveNumber = 0;
  tree_.setRootData(data);
  applyTreeToBoard();
  syncEnginePosition();
}

void MainWindow::setFoxAutoPlayForTest(bool enabled) { foxAutoPlay_ = enabled; }

void MainWindow::stopAnalysisForTest() {
  if (engine_) engine_->stopAnalyze();
}

void MainWindow::setAutoPlayForTest(bool enabled) {
  autoPlayMode_ = enabled;
  if (enabled && engine_ && engine_->isLoaded()) {
    engine_->genmove(tree_.blacksTurn() ? Stone::Black : Stone::White);
  }
}

void MainWindow::setPlayAgainstEngineForTest(bool enabled) {
  playAgainstEngine_ = enabled;
  engineColor_ = Stone::White;
  maybeEngineReply();
}

void MainWindow::beginAnalysisForTest() {
  if (engine_ && engine_->isLoaded()) {
    engine_->beginAnalyze(tree_.blacksTurn() ? Stone::Black : Stone::White, 100);
  }
}

int MainWindow::candidateRowCountForTest() const {
  if (!candidates_) return -1;
  const auto* table = candidates_->findChild<QTableWidget*>();
  return table ? table->rowCount() : -1;
}

void MainWindow::forwardForTest() { onForward(); }

QString MainWindow::currentSgfForTest() const { return sgfText(); }

void MainWindow::showMoveRanksForTest() {
  showMoveRanks_ = true;
  updateMoveRanks();
}

void MainWindow::showMoveNumbersForTest() {
  showMoveNumbers_ = true;
  updateMoveNumbers();
}

void MainWindow::showEstimateForTest() {
  showEstimate_ = true;
  renderer_->setTerritory(territoryMap(board_));
}

void MainWindow::refreshMoveListForTest() {
  if (moveList_) moveList_->refresh();
}

void MainWindow::playForTest(int x, int y, Stone color) { onMovePlayed(x, y, color); }

void MainWindow::setFakeAnalysisForTest() {
  AnalysisInfo info;
  const char* moves[] = {"Q16", "D4", "Q4", "D16", "K10"};
  const double winrates[] = {0.612, 0.607, 0.598, 0.590, 0.581};
  const int visits[] = {2681, 2104, 1520, 984, 611};
  for (int i = 0; i < 5; ++i) {
    MoveInfo m;
    m.move = QString::fromLatin1(moves[i]);
    m.winrate = winrates[i];
    m.scoreMean = 3.4 - 0.8 * i;
    m.visits = visits[i];
    m.pv.push_back(m.move);
    info.moves.push_back(m);
  }
  if (!info.moves.empty()) {
    info.moves[0].pv = {QStringLiteral("D10"), QStringLiteral("Q10"), QStringLiteral("D14"),
                        QStringLiteral("Q14"), QStringLiteral("K16")};
  }
  info.hasOwnership = true;
  info.ownership.assign(static_cast<std::size_t>(board_.width() * board_.height()), 0.24f);
  lastAnalysis_ = info;
  renderer_->setAnalysis(info);
  if (candidates_) candidates_->setAnalysis(info);
  tree_.setComment(tree_.currentId(), "Sample comment: candidate K10 is worth about 58%.");
  if (commentView_) {
    commentView_->setPlainText(QString::fromStdString(tree_.comment(tree_.currentId())));
  }
  statusWinrate_->setText(Lang::instance().t(QStringLiteral("Q16 61.2%  visits 2681 (sample)")));
  if (statusLead_) statusLead_->setText(QStringLiteral("B+3.4"));
  if (graph_) {
    const double values[] = {50.0, 52.5, 51.0, 55.0, 58.0, 60.0, 59.0, 61.2};
    for (int i = 1; i <= 8; ++i) graph_->setWinrate(i, values[i - 1]);
  }
  const std::vector<int> path = tree_.pathTo(tree_.currentId());
  const double pathWinrates[] = {50.0, 35.0, 37.0, 50.0, 52.0};
  for (std::size_t i = 0; i < path.size() && i < 5; ++i) {
    tree_.setWinrate(path[i], pathWinrates[i]);
  }
  if (moveList_) moveList_->refresh();
  if (variation_) variation_->refresh();
}

}  // namespace lizzie::ui