#include "ui/tsumego_dialog.h"

#include "ui/lang.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

#include <random>

namespace lizzie::ui {

TsumegoDialog::TsumegoDialog(const QString& directory, QWidget* parent)
    : QDialog(parent),
      directory_(directory),
      progress_(QDir(directory).filePath(QStringLiteral("progress.json"))) {
  progress_.load();
  if (!directory_.isEmpty() && !QDir(directory_).exists()) {
    QDir().mkpath(directory_);
  }
  setWindowTitle(QStringLiteral("Tsumego"));
  resize(680, 560);

  auto* layout = new QVBoxLayout(this);
  auto* row = new QHBoxLayout();
  dirEdit_ = new QLineEdit(directory_, this);
  dirEdit_->setPlaceholderText(QStringLiteral("Problem folder (sgf or images)"));
  auto* browse = new QPushButton(QStringLiteral("Browse..."), this);
  auto* refresh = new QPushButton(QStringLiteral("Refresh"), this);
  row->addWidget(dirEdit_);
  row->addWidget(browse);
  row->addWidget(refresh);
  layout->addLayout(row);

  auto* body = new QHBoxLayout();
  list_ = new QListWidget(this);
  preview_ = new QLabel(this);
  preview_->setMinimumWidth(260);
  preview_->setAlignment(Qt::AlignCenter);
  body->addWidget(list_, 1);
  body->addWidget(preview_, 1);
  layout->addLayout(body, 1);

  auto* actions = new QHBoxLayout();
  auto* solvedButton = new QPushButton(QStringLiteral("Mark solved"), this);
  auto* unsolvedButton = new QPushButton(QStringLiteral("Clear mark"), this);
  auto* randomButton = new QPushButton(QStringLiteral("Random problem"), this);
  actions->addWidget(solvedButton);
  actions->addWidget(unsolvedButton);
  auto* openButton = new QPushButton(QStringLiteral("Open in main board"), this);
  actions->addWidget(randomButton);
  actions->addStretch();
  actions->addWidget(openButton);
  layout->addLayout(actions);
  stats_ = new QLabel(QStringLiteral("scanning..."), this);
  layout->addWidget(stats_);

  connect(browse, &QPushButton::clicked, this, [this]() {
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("Problem folder"));
    if (!dir.isEmpty()) {
      dirEdit_->setText(dir);
      scan();
    }
  });
  connect(refresh, &QPushButton::clicked, this, &TsumegoDialog::scan);
  connect(list_, &QListWidget::currentRowChanged, this, [this](int) { previewCurrent(); });
  connect(list_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*) { openCurrent(); });
  connect(solvedButton, &QPushButton::clicked, this, [this]() { markSolved(true); });
  connect(unsolvedButton, &QPushButton::clicked, this, [this]() { markSolved(false); });
  connect(randomButton, &QPushButton::clicked, this, &TsumegoDialog::pickRandom);
  connect(openButton, &QPushButton::clicked, this, &TsumegoDialog::openCurrent);

  scan();
}

void TsumegoDialog::scan() {
  directory_ = dirEdit_->text().trimmed();
  list_->clear();
  preview_->clear();
  const QDir dir(directory_);
  if (!dir.exists()) return;
  if (stats_) stats_->setText(QStringLiteral("empty folder"));
  const QStringList files =
      dir.entryList({"*.sgf", "*.gib", "*.png", "*.jpg"}, QDir::Files, QDir::Name);
  int solved = 0;
  for (const QString& file : files) {
    const bool isSolved = progress_.isSolved(file);
    if (isSolved) ++solved;
    list_->addItem((isSolved ? QStringLiteral("✓ ") : QStringLiteral("   ")) + file);
  }
  if (stats_) {
    stats_->setText(Lang::instance().t(QStringLiteral("%1 problems, %2 solved")).arg(files.size()).arg(solved));
  }
}

void TsumegoDialog::previewCurrent() {
  const QListWidgetItem* item = list_->currentItem();
  if (!item) {
    preview_->clear();
    return;
  }
  QString name = item->text();
  if (name.startsWith(QStringLiteral("✓ "))) name = name.mid(2);
  if (name.startsWith(QStringLiteral("   "))) name = name.mid(3);
  const QString path = QDir(directory_).filePath(name);
  if (path.endsWith(QStringLiteral(".sgf"), Qt::CaseInsensitive) ||
      path.endsWith(QStringLiteral(".gib"), Qt::CaseInsensitive)) {
    preview_->setText(QStringLiteral("Record: %1").arg(QFileInfo(path).fileName()));
    return;
  }
  const QPixmap pixmap(path);
  if (pixmap.isNull()) {
    preview_->setText(QStringLiteral("cannot load image"));
  } else {
    preview_->setPixmap(pixmap.scaled(preview_->size(), Qt::KeepAspectRatio,
                                      Qt::SmoothTransformation));
  }
}

void TsumegoDialog::openCurrent() {
  const QListWidgetItem* item = list_->currentItem();
  if (!item) return;
  QString name = item->text();
  if (name.startsWith(QStringLiteral("✓ "))) name = name.mid(2);
  if (name.startsWith(QStringLiteral("   "))) name = name.mid(3);
  const QString path = QDir(directory_).filePath(name);
  if (path.endsWith(QStringLiteral(".sgf"), Qt::CaseInsensitive)) {
    emit sgfSelected(path);
    accept();
  } else {
    preview_->setText(QStringLiteral("Only SGF records can be loaded on the board."));
  }
}

void TsumegoDialog::markSolved(bool solved) {
  const QListWidgetItem* item = list_->currentItem();
  if (!item) return;
  QString name = item->text();
  if (name.startsWith(QStringLiteral("✓ "))) name = name.mid(2);
  const QString plain = name;
  progress_.setSolved(plain, solved);
  progress_.save();
  scan();
  for (int i = 0; i < list_->count(); ++i) {
    QString text = list_->item(i)->text();
    if (text.startsWith(QStringLiteral("   "))) text = text.mid(3);
    if (text == plain) {
      list_->setCurrentRow(i);
      break;
    }
  }
}

void TsumegoDialog::pickRandom() {
  if (list_->count() == 0) return;
  std::random_device device;
  std::mt19937 generator(device());
  std::uniform_int_distribution<int> distribution(0, list_->count() - 1);
  list_->setCurrentRow(distribution(generator));
}

}  // namespace lizzie::ui
