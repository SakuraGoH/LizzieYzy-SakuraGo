#include "ui/analysis_batch_dialog.h"

#include "ui/lang.h"

#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include <functional>

#include "core/sgf.h"
#include "engine/batch_analysis.h"
#include "engine/leelaz.h"

namespace lizzie::ui {

AnalysisBatchDialog::AnalysisBatchDialog(Leelaz* engine, QWidget* parent)
    : QDialog(parent), engine_(engine) {
  setWindowTitle(QStringLiteral("Batch analysis (multiple SGF)"));
  resize(720, 560);

  auto* layout = new QVBoxLayout(this);
  auto* row = new QHBoxLayout();
  auto* addButton = new QPushButton(QStringLiteral("Add SGF files..."), this);
  auto* clearButton = new QPushButton(QStringLiteral("Clear"), this);
  seconds_ = new QSpinBox(this);
  seconds_->setRange(1, 60);
  seconds_->setValue(1);
  seconds_->setSuffix(QStringLiteral(" s/move"));
  auto* startButton = new QPushButton(QStringLiteral("Start"), this);
  auto* stopButton = new QPushButton(QStringLiteral("Stop"), this);
  auto* exportButton = new QPushButton(QStringLiteral("Export CSV..."), this);
  row->addWidget(addButton);
  row->addWidget(clearButton);
  row->addWidget(seconds_);
  row->addStretch();
  row->addWidget(startButton);
  row->addWidget(stopButton);
  row->addWidget(exportButton);
  layout->addLayout(row);

  fileList_ = new QListWidget(this);
  fileList_->setMaximumHeight(110);
  layout->addWidget(fileList_);

  results_ = new QTableWidget(this);
  results_->setColumnCount(4);
  results_->setHorizontalHeaderLabels({QStringLiteral("File"), QStringLiteral("Moves"),
                                       QStringLiteral("Analyzed"), QStringLiteral("Avg winrate")});
  results_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
  layout->addWidget(results_, 1);

  progress_ = new QLabel(Lang::instance().t(QStringLiteral("idle")), this);
  layout->addWidget(progress_);
  log_ = new QPlainTextEdit(this);
  log_->setReadOnly(true);
  log_->setMaximumHeight(110);
  layout->addWidget(log_);

  connect(addButton, &QPushButton::clicked, this, &AnalysisBatchDialog::addFiles);
  connect(clearButton, &QPushButton::clicked, this, [this]() {
    files_.clear();
    fileList_->clear();
    results_->setRowCount(0);
  });
  connect(startButton, &QPushButton::clicked, this, [this]() {
    if (!engine_ || !engine_->isLoaded()) {
      log_->appendPlainText(QStringLiteral("start an engine first"));
      return;
    }
    if (files_.isEmpty()) {
      log_->appendPlainText(QStringLiteral("add at least one SGF"));
      return;
    }
    index_ = 0;
    secondsPerMove_ = seconds_->value();
    results_->setRowCount(0);
    startNextFile();
  });
  connect(stopButton, &QPushButton::clicked, this, &AnalysisBatchDialog::stop);
  connect(exportButton, &QPushButton::clicked, this, &AnalysisBatchDialog::exportCsv);
}

AnalysisBatchDialog::~AnalysisBatchDialog() { stop(); }

void AnalysisBatchDialog::addFiles() {
  const QStringList paths = QFileDialog::getOpenFileNames(
      this, QStringLiteral("Add SGF files"), {}, QStringLiteral("SGF files (*.sgf)"));
  for (const QString& path : paths) {
    if (files_.contains(path)) continue;
    files_ << path;
    fileList_->addItem(QFileInfo(path).fileName());
  }
}

void AnalysisBatchDialog::startNextFile() {
  if (index_ >= files_.size()) {
    progress_->setText(Lang::instance().t(QStringLiteral("finished")));
    return;
  }
  const QString path = files_.at(index_);
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) {
    log_->appendPlainText(QStringLiteral("cannot read %1").arg(path));
    ++index_;
    startNextFile();
    return;
  }
  const SgfTree sgf = parseSgfTree(file.readAll().toStdString());
  tree_.setSize(sgf.size, sgf.size);
  std::function<void(const SgfTreeNode&)> visit = [&](const SgfTreeNode& node) {
    if (node.color != Stone::Empty) {
      if (node.pass) {
        tree_.pass(node.color);
      } else {
        tree_.play(node.x, node.y, node.color);
      }
    }
    const int id = tree_.currentId();
    for (const SgfTreeNode& child : node.children) {
      visit(child);
      tree_.goTo(id);
    }
  };
  for (const SgfTreeNode& child : sgf.children) {
    visit(child);
    tree_.goTo(0);
  }

  progress_->setText(Lang::instance().t(QStringLiteral("analyzing %1 (%2/%3)"))
                         .arg(QFileInfo(path).fileName())
                         .arg(index_ + 1)
                         .arg(files_.size()));
  batch_ = new BatchAnalysis(engine_, &tree_, this);
  connect(batch_, &BatchAnalysis::finished, this, &AnalysisBatchDialog::onFileFinished);
  batch_->start(secondsPerMove_ * 1000, true);
}

void AnalysisBatchDialog::onFileFinished(int analyzed) {
  const int row = results_->rowCount();
  results_->insertRow(row);
  const QString name = QFileInfo(files_.at(index_)).fileName();
  double total = 0.0;
  int count = 0;
  for (const int id : tree_.mainLine()) {
    const double winrate = tree_.winrate(id);
    if (winrate >= 0.0) {
      total += winrate;
      ++count;
    }
  }
  results_->setItem(row, 0, new QTableWidgetItem(name));
  results_->setItem(row, 1, new QTableWidgetItem(QString::number(tree_.moveNumber())));
  results_->setItem(row, 2, new QTableWidgetItem(QString::number(analyzed)));
  results_->setItem(row, 3,
                    new QTableWidgetItem(count > 0
                                             ? QStringLiteral("%1%").arg(total / count, 0, 'f', 1)
                                             : QStringLiteral("-")));
  log_->appendPlainText(QStringLiteral("finished %1").arg(name));

  if (batch_) {
    batch_->stop();
    batch_->deleteLater();
    batch_ = nullptr;
  }
  ++index_;
  startNextFile();
}

void AnalysisBatchDialog::exportCsv() {
  if (results_->rowCount() == 0) {
    log_->appendPlainText(QStringLiteral("nothing to export"));
    return;
  }
  const QString path = QFileDialog::getSaveFileName(
      this, QStringLiteral("Export batch analysis"), QStringLiteral("batch_analysis.csv"),
      QStringLiteral("CSV (*.csv)"));
  if (path.isEmpty()) return;
  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    log_->appendPlainText(QStringLiteral("cannot write %1").arg(path));
    return;
  }
  auto escape = [](const QString& text) {
    QString escaped = text;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    if (escaped.contains(QLatin1Char(',')) || escaped.contains(QLatin1Char('"'))) {
      escaped = QLatin1Char('"') + escaped + QLatin1Char('"');
    }
    return escaped;
  };
  QStringList header;
  for (int column = 0; column < results_->columnCount(); ++column) {
    header << escape(results_->horizontalHeaderItem(column)->text());
  }
  file.write((header.join(QLatin1Char(',')) + QLatin1Char('\n')).toUtf8());
  for (int row = 0; row < results_->rowCount(); ++row) {
    QStringList values;
    for (int column = 0; column < results_->columnCount(); ++column) {
      const QTableWidgetItem* item = results_->item(row, column);
      values << escape(item ? item->text() : QString());
    }
    file.write((values.join(QLatin1Char(',')) + QLatin1Char('\n')).toUtf8());
  }
  log_->appendPlainText(
      QStringLiteral("exported %1 rows to %2").arg(results_->rowCount()).arg(path));
}

void AnalysisBatchDialog::stop() {
  if (batch_) {
    batch_->stop();
    batch_->deleteLater();
    batch_ = nullptr;
  }
  if (engine_) engine_->stopAnalyze();
}

}  // namespace lizzie::ui
