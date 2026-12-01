#include "ui/main_window.h"

#include <QAction>
#include <QApplication>
#include <QInputDialog>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QDockWidget>
#include <QStatusBar>
#include <QToolBar>

#include "engine/leelaz.h"
#include "ui/board_renderer.h"
#include "ui/winrate_graph.h"

namespace lizzie::ui {

namespace {

std::optional<QPoint> gtpToCoord(const QString& move, int width, int height) {
  if (move.size() < 2) return std::nullopt;
  const QChar letter = move.at(0).toUpper();
  if (letter < QLatin1Char('A') || letter > QLatin1Char('Z')) return std::nullopt;
  int x = letter.unicode() - 'A';
  if (letter > QLatin1Char('I')) --x;
  bool ok = false;
  const int number = move.mid(1).toInt(&ok);
  if (!ok) return std::nullopt;
  const int y = height - number;
  if (x < 0 || x >= width || y < 0 || y >= height) return std::nullopt;
  return QPoint(x, y);
}

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
  renderer_ = new BoardRenderer(this);
  renderer_->setBoard(&board_);
  setCentralWidget(renderer_);
  resize(820, 900);
  setWindowTitle(QStringLiteral("LizzieYzy C++"));

  connect(renderer_, &BoardRenderer::movePlayed, this, &MainWindow::onMovePlayed);

  statusEngine_ = new QLabel(QStringLiteral("no engine"), this);
  statusWinrate_ = new QLabel(QString(), this);
  statusBar()->addWidget(statusEngine_, 1);
  statusBar()->addPermanentWidget(statusWinrate_);

  createActions();
  createMenus();
  createToolBar();

  auto* dock = new QDockWidget(QStringLiteral("Winrate"), this);
  dock->setObjectName(QStringLiteral("winrateDock"));
  dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
  graph_ = new WinrateGraph(dock);
  dock->setWidget(graph_);
  addDockWidget(Qt::RightDockWidgetArea, dock);
}

MainWindow::~MainWindow() = default;

QString MainWindow::coordinateFromPoint(int x, int y) const {
  // A..H, J..T (I is skipped by Go convention).
  int letterIndex = x;
  if (x >= 8) ++letterIndex;
  return QString(QChar('A' + letterIndex)) + QString::number(board_.height() - y);
}

void MainWindow::createActions() {
  analyzeAction_ = new QAction(QStringLiteral("Analyze"), this);
  analyzeAction_->setCheckable(true);
  connect(analyzeAction_, &QAction::triggered, this, &MainWindow::onToggleAnalyze);
}

void MainWindow::createMenus() {
  QMenu* fileMenu = menuBar()->addMenu(QStringLiteral("&File"));
  fileMenu->addAction(QStringLiteral("New game"), this, &MainWindow::onNewGame);
  fileMenu->addSeparator();
  fileMenu->addAction(QStringLiteral("Quit"), qApp, &QApplication::quit);

  QMenu* gameMenu = menuBar()->addMenu(QStringLiteral("&Game"));
  gameMenu->addAction(QStringLiteral("Pass"), this, &MainWindow::onPass);
  gameMenu->addAction(QStringLiteral("Undo"), this, &MainWindow::onUndo);
  gameMenu->addAction(QStringLiteral("Clear board"), this, &MainWindow::onClearBoard);

  QMenu* engineMenu = menuBar()->addMenu(QStringLiteral("&Engine"));
  engineMenu->addAction(QStringLiteral("Load engine..."), this, &MainWindow::onLoadEngine);
  engineMenu->addAction(analyzeAction_);
  engineMenu->addAction(QStringLiteral("Play move for side to move"), this,
                        &MainWindow::onEngineMove);

  QMenu* helpMenu = menuBar()->addMenu(QStringLiteral("&Help"));
  helpMenu->addAction(QStringLiteral("About"), this, [this]() {
    QMessageBox::about(this, QStringLiteral("About"),
                       QStringLiteral("LizzieYzy C++ port\nPhase 1: rules, renderer, GTP engine."));
  });
}

void MainWindow::createToolBar() {
  QToolBar* toolbar = addToolBar(QStringLiteral("Main"));
  toolbar->setMovable(false);
  toolbar->addAction(QStringLiteral("New"), this, &MainWindow::onNewGame);
  toolbar->addAction(QStringLiteral("Pass"), this, &MainWindow::onPass);
  toolbar->addAction(QStringLiteral("Undo"), this, &MainWindow::onUndo);
  toolbar->addSeparator();
  toolbar->addAction(QStringLiteral("Load engine"), this, &MainWindow::onLoadEngine);
  toolbar->addAction(analyzeAction_);
  toolbar->addAction(QStringLiteral("Engine move"), this, &MainWindow::onEngineMove);
}

void MainWindow::onNewGame() {
  board_.clear();
  if (graph_) graph_->clear();
  renderer_->clearAnalysis();
  renderer_->update();
  if (engine_) {
    engine_->clearBoard();
    engine_->setBoardSize(board_.width(), board_.height());
    engine_->setKomi(7.5);
    engine_->applyRules(RuleSet::chinese());
  }
  restartAnalysisIfNeeded();
  updateStatus();
}

void MainWindow::onPass() {
  board_.pass(board_.blacksTurn() ? Stone::Black : Stone::White);
  if (engine_) engine_->playPass(board_.blacksTurn() ? Stone::White : Stone::Black);
  renderer_->update();
  restartAnalysisIfNeeded();
}

void MainWindow::onUndo() {
  if (board_.undo()) {
    if (engine_) {
      engine_->clearBoard();
      engine_->setBoardSize(board_.width(), board_.height());
      engine_->setKomi(7.5);
      for (int i = 1; i <= board_.history().head(); ++i) {
        const BoardData& d = board_.history().nodeAt(i);
        if (d.hasLastMove()) engine_->play(d.lastColor, coordinateFromPoint(d.lastX, d.lastY));
      }
    }
    renderer_->update();
    restartAnalysisIfNeeded();
    updateStatus();
  }
}

void MainWindow::onClearBoard() {
  board_.clear();
  if (graph_) graph_->clear();
  renderer_->clearAnalysis();
  renderer_->update();
  if (engine_) engine_->clearBoard();
  restartAnalysisIfNeeded();
  updateStatus();
}

void MainWindow::onLoadEngine() {
  QSettings settings;
  const QString saved = settings.value(QStringLiteral("engine/command")).toString();
  bool ok = false;
  const QString command = QInputDialog::getText(
      this, QStringLiteral("Load engine"),
      QStringLiteral("Engine command line:"), QLineEdit::Normal, saved, &ok);
  if (!ok || command.trimmed().isEmpty()) return;

  engine_ = std::make_unique<Leelaz>(this);
  connect(engine_.get(), &Leelaz::analysis, this, &MainWindow::onAnalysis);
  connect(engine_.get(), &Leelaz::genmoveReady, this, &MainWindow::onGenmove);
  connect(engine_.get(), &Leelaz::ready, this, [this]() {
    statusEngine_->setText(QStringLiteral("%1 %2").arg(engine_->engineName(), engine_->engineVersion()));
    engine_->setBoardSize(board_.width(), board_.height());
    engine_->setKomi(7.5);
    engine_->applyRules(RuleSet::chinese());
    restartAnalysisIfNeeded();
  });

  if (!engine_->start(command.trimmed())) {
    QMessageBox::warning(this, QStringLiteral("Engine"), QStringLiteral("Failed to start engine."));
    engine_.reset();
    return;
  }
  settings.setValue(QStringLiteral("engine/command"), command.trimmed());
  statusEngine_->setText(QStringLiteral("starting engine..."));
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
    engine_->beginAnalyze(board_.blacksTurn() ? Stone::Black : Stone::White, 100);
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
  engine_->genmove(board_.blacksTurn() ? Stone::Black : Stone::White);
}

void MainWindow::onMovePlayed(int x, int y, Stone color) {
  if (engine_) engine_->play(color, coordinateFromPoint(x, y));
  restartAnalysisIfNeeded();
  updateStatus();
}

void MainWindow::onAnalysis(const AnalysisInfo& info) {
  renderer_->setAnalysis(info);
  if (!info.moves.empty()) {
    const MoveInfo& best = info.moves.front();
    if (graph_) {
      const double black =
          board_.blacksTurn() ? best.winrate * 100.0 : (1.0 - best.winrate) * 100.0;
      graph_->setWinrate(board_.moveNumber(), black);
    }
    statusWinrate_->setText(QStringLiteral("%1 %2%  visits %3")
                                .arg(best.move)
                                .arg(best.winrate * 100.0, 0, 'f', 1)
                                .arg(best.visits));
  }
}

void MainWindow::onGenmove(const QString& move) {
  const auto coord = gtpToCoord(move, board_.width(), board_.height());
  const Stone color = board_.blacksTurn() ? Stone::Black : Stone::White;
  if (coord) {
    board_.place(coord->x(), coord->y(), color);
    renderer_->update();
    restartAnalysisIfNeeded();
  } else if (move.compare(QStringLiteral("pass"), Qt::CaseInsensitive) == 0) {
    board_.pass(color);
    renderer_->update();
  } else if (move.compare(QStringLiteral("resign"), Qt::CaseInsensitive) == 0) {
    statusWinrate_->setText(QStringLiteral("engine resigned"));
  }
  updateStatus();
}

void MainWindow::restartAnalysisIfNeeded() {
  if (!engine_ || !analyzing_) return;
  engine_->stopAnalyze();
  engine_->beginAnalyze(board_.blacksTurn() ? Stone::Black : Stone::White, 100);
}

void MainWindow::updateStatus() {
  if (!engine_) statusEngine_->setText(QStringLiteral("no engine"));
}

void MainWindow::setFakeAnalysisForTest() {
  AnalysisInfo info;
  const char* moves[] = {"Q16", "D4", "Q4", "D16", "K10"};
  const double winrates[] = {0.612, 0.607, 0.598, 0.590, 0.581};
  const int visits[] = {2681, 2104, 1520, 984, 611};
  for (int i = 0; i < 5; ++i) {
    MoveInfo m;
    m.move = QString::fromLatin1(moves[i]);
    m.winrate = winrates[i];
    m.visits = visits[i];
    m.pv.push_back(m.move);
    info.moves.push_back(m);
  }
  renderer_->setAnalysis(info);
  statusWinrate_->setText(QStringLiteral("Q16 61.2%  visits 2681 (sample)"));
  if (graph_) {
    const double values[] = {50.0, 52.5, 51.0, 55.0, 58.0, 60.0, 59.0, 61.2};
    for (int i = 1; i <= 8; ++i) graph_->setWinrate(i, values[i - 1]);
  }
}

}  // namespace lizzie::ui
