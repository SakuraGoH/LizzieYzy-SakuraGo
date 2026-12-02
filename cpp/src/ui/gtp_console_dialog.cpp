#include "ui/gtp_console_dialog.h"

#include "ui/lang.h"

#include <QHBoxLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QCloseEvent>
#include <QTimer>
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

  flushTimer_ = new QTimer(this);
  flushTimer_->setSingleShot(true);
  flushTimer_->setInterval(120);
  connect(flushTimer_, &QTimer::timeout, this, [this]() {
    if (pending_.isEmpty()) return;
    const QString text = pending_;
    pending_.clear();
    log_->appendPlainText(text);
  });
}

void GtpConsoleDialog::appendLine(const QString& line) {
  // Keep the log readable: drop engine diagnostics that are not GTP traffic.
  if (line.startsWith(QStringLiteral("LOG ")) || line.contains(QStringLiteral("finishing,")) ||
      line.contains(QStringLiteral("processed ")) || line.contains(QStringLiteral("batches"))) {
    return;
  }
  // Batch the engine traffic: appending every line synchronously stalls the UI.
  if (line.size() > 500) {
    pending_ += line.left(500) + QStringLiteral(" ...\n");
  } else {
    pending_ += line + QLatin1Char('\n');
  }
  if (pending_.size() > 65536) pending_ = pending_.right(32768);
  if (flushTimer_ && !flushTimer_->isActive()) flushTimer_->start();
}

void GtpConsoleDialog::closeEvent(QCloseEvent* event) {
  // Keep the dialog (and its history) alive; closing only hides it.
  event->ignore();
  hide();
}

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
