#include "ui/engine_pk_dialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "engine/engine_pk.h"

namespace lizzie::ui {

EnginePkDialog::EnginePkDialog(const QVector<EngineEntry>& engines, QWidget* parent)
    : QDialog(parent), engines_(engines) {
  setWindowTitle(QStringLiteral("Engine PK"));
  resize(620, 520);

  auto* layout = new QVBoxLayout(this);
  auto* form = new QFormLayout();
  layout->addLayout(form);

  first_ = new QComboBox(this);
  second_ = new QComboBox(this);
  for (const EngineEntry& entry : engines_) {
    first_->addItem(entry.name.isEmpty() ? entry.command : entry.name);
    second_->addItem(entry.name.isEmpty() ? entry.command : entry.name);
  }
  if (second_->count() > 1) second_->setCurrentIndex(1);

  size_ = new QComboBox(this);
  for (int size : {9, 13, 19}) size_->addItem(QString::number(size), size);
  size_->setCurrentIndex(2);

  komi_ = new QDoubleSpinBox(this);
  komi_->setRange(0.0, 400.0);
  komi_->setDecimals(1);
  komi_->setSingleStep(0.5);
  komi_->setValue(7.5);

  games_ = new QSpinBox(this);
  games_->setRange(1, 200);
  games_->setValue(2);

  maxMoves_ = new QSpinBox(this);
  maxMoves_->setRange(10, 2000);
  maxMoves_->setValue(300);

  form->addRow(QStringLiteral("Engine A"), first_);
  form->addRow(QStringLiteral("Engine B"), second_);
  form->addRow(QStringLiteral("Board size"), size_);
  form->addRow(QStringLiteral("Komi"), komi_);
  form->addRow(QStringLiteral("Games"), games_);
  form->addRow(QStringLiteral("Max moves"), maxMoves_);

  startButton_ = new QPushButton(QStringLiteral("Start"), this);
  layout->addWidget(startButton_);
  summary_ = new QLabel(QStringLiteral("idle"), this);
  layout->addWidget(summary_);
  log_ = new QPlainTextEdit(this);
  log_->setReadOnly(true);
  layout->addWidget(log_);

  auto* box = new QDialogButtonBox(QDialogButtonBox::Close, this);
  layout->addWidget(box);
  connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
  connect(startButton_, &QPushButton::clicked, this, [this]() {
    if (pk_ && pk_->isRunning()) {
      stopPk();
    } else {
      startPk();
    }
  });
}

EnginePkDialog::~EnginePkDialog() { stopPk(); }

void EnginePkDialog::startPk() {
  if (engines_.size() < 2) {
    log_->appendPlainText(QStringLiteral("need at least two engines"));
    return;
  }
  const int firstIndex = first_->currentIndex();
  const int secondIndex = second_->currentIndex();
  if (firstIndex == secondIndex) {
    log_->appendPlainText(QStringLiteral("engine A and B must differ"));
    return;
  }

  stopPk();
  pk_ = new EnginePk(this);
  connect(pk_, &EnginePk::gameStarted, this, [this](int index, bool firstIsBlack) {
    log_->appendPlainText(QStringLiteral("game %1: %2 plays black")
                              .arg(index + 1)
                              .arg(firstIsBlack ? QStringLiteral("A") : QStringLiteral("B")));
    summary_->setText(QStringLiteral("playing game %1").arg(index + 1));
  });
  connect(pk_, &EnginePk::gameFinished, this,
          [this](int index, const QString& result, bool firstWon) {
            log_->appendPlainText(QStringLiteral("game %1: %2 -> %3 wins")
                                      .arg(index + 1)
                                      .arg(result, firstWon ? QStringLiteral("A")
                                                            : QStringLiteral("B")));
          });
  connect(pk_, &EnginePk::finished, this, [this](int firstWins, int secondWins, int draws) {
    summary_->setText(QStringLiteral("A %1 - %2 B  (draws %3)")
                          .arg(firstWins)
                          .arg(secondWins)
                          .arg(draws));
    log_->appendPlainText(QStringLiteral("PK finished"));
    startButton_->setText(QStringLiteral("Start"));
  });

  EnginePk::Options options;
  options.firstCommand = engines_.at(firstIndex).command;
  options.secondCommand = engines_.at(secondIndex).command;
  options.width = size_->currentData().toInt();
  options.height = options.width;
  options.komi = komi_->value();
  options.games = games_->value();
  options.maxMoves = maxMoves_->value();
  pk_->start(options);
  startButton_->setText(QStringLiteral("Stop"));
  summary_->setText(QStringLiteral("starting..."));
}

void EnginePkDialog::stopPk() {
  if (pk_) {
    pk_->stop();
    pk_->deleteLater();
    pk_ = nullptr;
  }
  if (startButton_) startButton_->setText(QStringLiteral("Start"));
}

}  // namespace lizzie::ui
