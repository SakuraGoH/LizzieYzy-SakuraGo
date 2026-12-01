#include "ui/main_window.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QDockWidget>
#include <QFormLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QSpinBox>
#include <QStatusBar>
#include <QVBoxLayout>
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

  bool configOk = false;
  config_ = AppConfig::load(AppConfig::defaultPath(), &configOk);
  if (configOk && !config_.engines.isEmpty()) {
    for (const EngineEntry& entry : config_.engines) {
      engineCombo_->addItem(entry.name.isEmpty() ? entry.command : entry.name);
    }
    engineCombo_->setCurrentIndex(config_.defaultEngineIndex());
    if (config_.boardWidth >= 2 && config_.boardHeight >= 2) {
      board_ = Board(config_.boardWidth, config_.boardHeight);
      renderer_->setBoard(&board_);
    }
    statusEngine_->setText(QStringLiteral("config: %1 engines").arg(config_.engines.size()));
  } else {
    engineCombo_->addItem(QStringLiteral("(no config.txt)"));
    engineCombo_->setEnabled(false);
  }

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
  fileMenu->addAction(QStringLiteral("New game..."), this, &MainWindow::onNewGameDialog);
  fileMenu->addAction(QStringLiteral("Clear board"), this, &MainWindow::onNewGame);
  fileMenu->addSeparator();
  fileMenu->addAction(QStringLiteral("Quit"), qApp, &QApplication::quit);

  QMenu* gameMenu = menuBar()->addMenu(QStringLiteral("&Game"));
  gameMenu->addAction(QStringLiteral("Pass"), this, &MainWindow::onPass);
  gameMenu->addAction(QStringLiteral("Undo"), this, &MainWindow::onUndo);

  QMenu* engineMenu = menuBar()->addMenu(QStringLiteral("&Engine"));
  engineMenu->addAction(QStringLiteral("Start selected engine"), this,
                        &MainWindow::onStartSelectedEngine);
  engineMenu->addAction(QStringLiteral("Load engine..."), this, &MainWindow::onLoadEngine);
  engineMenu->addAction(analyzeAction_);
  engineMenu->addAction(QStringLiteral("Play move for side to move"), this,
                        &MainWindow::onEngineMove);

  QMenu* helpMenu = menuBar()->addMenu(QStringLiteral("&Help"));
  helpMenu->addAction(QStringLiteral("About"), this, [this]() {
    QMessageBox::about(this, QStringLiteral("About"),
                       QStringLiteral("LizzieYzy C++ port\nPhase 2: rules, renderer, GTP engine, "
                                      "engine match, Fox protocol."));
  });
}

void MainWindow::createToolBar() {
  QToolBar* toolbar = addToolBar(QStringLiteral("Main"));
  toolbar->setMovable(false);
  toolbar->addAction(QStringLiteral("New"), this, &MainWindow::onNewGameDialog);
  toolbar->addAction(QStringLiteral("Pass"), this, &MainWindow::onPass);
  toolbar->addAction(QStringLiteral("Undo"), this, &MainWindow::onUndo);
  toolbar->addSeparator();
  engineCombo_ = new QComboBox(toolbar);
  engineCombo_->setMinimumWidth(160);
  toolbar->addWidget(engineCombo_);
  toolbar->addAction(QStringLiteral("Start"), this, &MainWindow::onStartSelectedEngine);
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

bool MainWindow::startEngine(const QString& command, int width, int height, double komi) {
  if (command.trimmed().isEmpty()) return false;
  engine_ = std::make_unique<Leelaz>(this);
  connect(engine_.get(), &Leelaz::analysis, this, &MainWindow::onAnalysis);
  connect(engine_.get(), &Leelaz::genmoveReady, this, &MainWindow::onGenmove);
  connect(engine_.get(), &Leelaz::ready, this, [this, width, height, komi]() {
    statusEngine_->setText(
        QStringLiteral("%1 %2").arg(engine_->engineName(), engine_->engineVersion()));
    if (width >= 2 && height >= 2 && (width != board_.width() || height != board_.height())) {
      board_ = Board(width, height);
      renderer_->setBoard(&board_);
    }
    engine_->setBoardSize(board_.width(), board_.height());
    engine_->setKomi(komi);
    engine_->applyRules(RuleSet::chinese());
    restartAnalysisIfNeeded();
  });

  if (!engine_->start(command.trimmed())) {
    engine_.reset();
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
  for (int size : {9, 13, 19}) sizeBox->addItem(QString::number(size), size);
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
  form->addRow(QStringLiteral("Human colour"), colorBox);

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

  board_ = Board(width, height);
  renderer_->setBoard(&board_);
  renderer_->clearAnalysis();
  if (graph_) graph_->clear();
  if (engine_) {
    engine_->stop();
    engine_.reset();
  }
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
