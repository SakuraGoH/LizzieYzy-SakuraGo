#include "ui/readboard_dialog.h"

#include "ui/lang.h"

#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "engine/readboard_client.h"

namespace lizzie::ui {

ReadBoardDialog::ReadBoardDialog(ReadBoardClient* client, QWidget* parent)
    : QDialog(parent), client_(client) {
  setWindowTitle(QStringLiteral("Read board"));
  resize(620, 480);

  auto* layout = new QVBoxLayout(this);
  status_ = new QLabel(QStringLiteral("starting readboard..."), this);
  toggle_ = new QPushButton(QStringLiteral("Stop"), this);
  layout->addWidget(status_);
  layout->addWidget(toggle_);

  log_ = new QPlainTextEdit(this);
  log_->setReadOnly(true);
  log_->setMaximumBlockCount(2000);
  layout->addWidget(log_, 1);

  connect(toggle_, &QPushButton::clicked, this, [this]() { emit disconnectRequested(); });
}

void ReadBoardDialog::appendLog(const QString& line) { log_->appendPlainText(line); }

void ReadBoardDialog::setServerMode(quint16 port) {
  status_->setText(Lang::instance().t(QStringLiteral("waiting for readboard.exe")) +
                   QStringLiteral(" (%1)").arg(port));
  toggle_->setText(Lang::instance().t(QStringLiteral("Stop")));
}

void ReadBoardDialog::setStatus(const QString& text) {
  status_->setText(Lang::instance().t(text));
}

}  // namespace lizzie::ui
