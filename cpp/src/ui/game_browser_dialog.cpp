#include "ui/game_browser_dialog.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QSet>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/gib.h"
#include "core/sgf.h"

namespace lizzie::ui {

GameBrowserDialog::GameBrowserDialog(const QString& directory, QWidget* parent)
    : QDialog(parent), directory_(directory) {
  setWindowTitle(QStringLiteral("Browse records"));
  resize(720, 520);

  auto* layout = new QVBoxLayout(this);
  auto* row = new QHBoxLayout();
  dirEdit_ = new QLineEdit(directory_, this);
  auto* browse = new QPushButton(QStringLiteral("Browse..."), this);
  auto* refresh = new QPushButton(QStringLiteral("Refresh"), this);
  row->addWidget(dirEdit_);
  row->addWidget(browse);
  row->addWidget(refresh);
  layout->addLayout(row);

  auto* body = new QHBoxLayout();
  list_ = new QListWidget(this);
  preview_ = new QLabel(this);
  preview_->setMinimumWidth(280);
  preview_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
  preview_->setWordWrap(true);
  body->addWidget(list_, 1);
  body->addWidget(preview_, 1);
  layout->addLayout(body, 1);

  auto* actions = new QHBoxLayout();
  auto* open = new QPushButton(QStringLiteral("Open in main board"), this);
  actions->addStretch();
  actions->addWidget(open);
  layout->addLayout(actions);

  connect(browse, &QPushButton::clicked, this, [this]() {
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("Record folder"));
    if (!dir.isEmpty()) {
      dirEdit_->setText(dir);
      scan();
    }
  });
  connect(refresh, &QPushButton::clicked, this, &GameBrowserDialog::scan);
  connect(list_, &QListWidget::currentRowChanged, this, [this](int) { previewCurrent(); });
  connect(list_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*) { openCurrent(); });
  connect(open, &QPushButton::clicked, this, &GameBrowserDialog::openCurrent);

  scan();
}

void GameBrowserDialog::scan() {
  directory_ = dirEdit_->text().trimmed();
  list_->clear();
  preview_->clear();
  const QDir dir(directory_);
  if (!dir.exists()) return;
  // Qt matches name filters case-insensitively on Windows, so the upper-case
  // variants would list the same files twice; deduplicate the result.
  const QStringList files =
      dir.entryList({"*.sgf", "*.SGF", "*.gib", "*.GIB"}, QDir::Files, QDir::Name);
  QSet<QString> seen;
  for (const QString& file : files) {
    if (seen.contains(file)) continue;
    seen.insert(file);
    list_->addItem(file);
  }
}

void GameBrowserDialog::previewCurrent() {
  const QListWidgetItem* item = list_->currentItem();
  if (!item) {
    preview_->clear();
    return;
  }
  const QString path = QDir(directory_).filePath(item->text());
  QString text;
  if (path.endsWith(QStringLiteral(".gib"), Qt::CaseInsensitive)) {
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
      const GibGame game = parseGib(file.readAll().toStdString());
      text = QStringLiteral("Black: %1\nWhite: %2\nKomi: %3\nMoves: %4")
                 .arg(QString::fromStdString(game.blackPlayer))
                 .arg(QString::fromStdString(game.whitePlayer))
                 .arg(game.komi)
                 .arg(game.moves.size());
    } else {
      text = QStringLiteral("cannot read the record");
    }
  } else {
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
      const QByteArray data = file.readAll();
      const SgfGame game = parseSgf(data.toStdString());
      const SgfTree tree = parseSgfTree(data.toStdString());
      text = QStringLiteral("Black: %1\nWhite: %2\nKomi: %3\nMoves: %4")
                 .arg(QString::fromStdString(game.playerBlack))
                 .arg(QString::fromStdString(game.playerWhite))
                 .arg(game.komi)
                 .arg(game.moves.size());
      if (!tree.result.empty()) {
        text += QStringLiteral("\nResult: %1").arg(QString::fromStdString(tree.result));
      }
      if (!tree.event.empty()) {
        text += QStringLiteral("\nEvent: %1").arg(QString::fromStdString(tree.event));
      }
    } else {
      text = QStringLiteral("cannot read the record");
    }
  }
  preview_->setText(text);
}

void GameBrowserDialog::openCurrent() {
  const QListWidgetItem* item = list_->currentItem();
  if (!item) return;
  emit recordSelected(QDir(directory_).filePath(item->text()));
  accept();
}

}  // namespace lizzie::ui
