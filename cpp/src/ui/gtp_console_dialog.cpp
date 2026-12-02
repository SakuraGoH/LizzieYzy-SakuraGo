#include "ui/gtp_console_dialog.h"

#include "ui/lang.h"

#include <QHBoxLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "engine/leelaz.h"

namespace lizzie::ui {

GtpConsoleDialog::GtpConsoleDialog(Leelaz* engine, QWidget* parent)
    : QDialog(parent), engine_(engine) {
  setWindowTitle(QStringLiteral("GTP console"));
  resize(680, 460);

  auto* layout = new QVBoxLayout(this);
  log_ = new QPlainTextEdit(this);
  log_->setReadOnly(true);
  log_->setMaximumBlockCount(4000);
  layout->addWidget(log_);

  auto* row = new QHBoxLayout();
  input_ = new QLineEdit(this);
  input_->setPlaceholderText(QStringLiteral("GTP command, e.g. genmove b"));
  send_ = new QPushButton(QStringLiteral("Send"), this);
  row->addWidget(input_);
  row->addWidget(send_);
  layout->addLayout(row);

  connect(send_, &QPushButton::clicked, this, &GtpConsoleDialog::sendCommand);
  connect(input_, &QLineEdit::returnPressed, this, &GtpConsoleDialog::sendCommand);
}

void GtpConsoleDialog::appendLine(const QString& line) { log_->appendPlainText(line); }

void GtpConsoleDialog::sendCommand() {
  const QString command = input_->text().trimmed();
  if (command.isEmpty()) return;
  if (engine_ && engine_->isLoaded()) {
    log_->appendPlainText(QStringLiteral("> ") + command);
    engine_->sendRaw(command);
  } else {
    log_->appendPlainText(Lang::instance().t(QStringLiteral("! engine is not running")));
  }
  input_->clear();
}

}  // namespace lizzie::ui
