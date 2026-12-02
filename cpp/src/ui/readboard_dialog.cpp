#include "ui/readboard_dialog.h"

#include "ui/lang.h"

#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "engine/readboard_client.h"

namespace lizzie::ui {

ReadBoardDialog::ReadBoardDialog(ReadBoardClient* client, QWidget* parent)
    : QDialog(parent), client_(client) {
  setWindowTitle(QStringLiteral("Read board"));
  resize(620, 480);

  auto* layout = new QVBoxLayout(this);
  auto* form = new QFormLayout();
  layout->addLayout(form);

  host_ = new QLineEdit(QStringLiteral("127.0.0.1"), this);
  port_ = new QSpinBox(this);
  port_->setRange(1024, 65535);
  port_->setValue(9000);
  status_ = new QLabel(QStringLiteral("disconnected"), this);
  toggle_ = new QPushButton(QStringLiteral("Connect"), this);

  form->addRow(QStringLiteral("Host"), host_);
  form->addRow(QStringLiteral("Port"), port_);
  form->addRow(QStringLiteral("Status"), status_);
  layout->addWidget(toggle_);

  log_ = new QPlainTextEdit(this);
  log_->setReadOnly(true);
  log_->setMaximumBlockCount(2000);
  layout->addWidget(log_, 1);

  connect(toggle_, &QPushButton::clicked, this, [this]() {
    if (client_ && client_->isConnected()) {
      emit disconnectRequested();
    } else {
      emit connectRequested(host_->text().trimmed(), static_cast<quint16>(port_->value()));
    }
  });
}

void ReadBoardDialog::appendLog(const QString& line) { log_->appendPlainText(line); }

void ReadBoardDialog::setServerMode(quint16 port) {
  host_->setEnabled(false);
  port_->setEnabled(false);
  port_->setValue(port);
  status_->setText(QStringLiteral("waiting for readboard.exe"));
  toggle_->setText(Lang::instance().t(QStringLiteral("Stop")));
}

void ReadBoardDialog::setStatus(const QString& text) {
  status_->setText(Lang::instance().t(text));
  toggle_->setText(Lang::instance().t(client_ && client_->isConnected()
                                          ? QStringLiteral("Disconnect")
                                          : QStringLiteral("Connect")));
}

}  // namespace lizzie::ui
