#include "ui/fox_dialog.h"

#include "ui/lang.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "engine/fox_bridge.h"

namespace lizzie::ui {

FoxDialog::FoxDialog(FoxBridge* bridge, QWidget* parent) : QDialog(parent), bridge_(bridge) {
  setWindowTitle(QStringLiteral("Fox direct"));
  auto* layout = new QVBoxLayout(this);
  auto* form = new QFormLayout();
  layout->addLayout(form);

  port_ = new QSpinBox(this);
  port_->setRange(1024, 65535);
  port_->setValue(6001);
  form->addRow(QStringLiteral("Listen port"), port_);

  status_ = new QLabel(this);
  form->addRow(QStringLiteral("Status"), status_);

  indicator_ = new QLabel(QStringLiteral("●"), this);
  indicator_->setStyleSheet(QStringLiteral("color: #888888;"));
  form->addRow(QStringLiteral("Link"), indicator_);

  autoPlay_ = new QCheckBox(QStringLiteral("Auto-play AI moves"), this);
  autoPlay_->setChecked(true);
  form->addRow(QString(), autoPlay_);
  connect(autoPlay_, &QCheckBox::toggled, this,
          [this](bool enabled) { emit autoPlayChanged(enabled); });

  toggle_ = new QPushButton(this);
  layout->addWidget(toggle_);

  log_ = new QPlainTextEdit(this);
  log_->setReadOnly(true);
  log_->setMinimumHeight(160);
  layout->addWidget(log_);

  connect(toggle_, &QPushButton::clicked, this, [this]() {
    if (bridge_ && bridge_->port() != 0) {
      emit stopRequested();
    } else {
      emit startRequested(static_cast<quint16>(port_->value()));
    }
    refreshState();
  });
  connect(port_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { refreshState(); });
  refreshState();
}

void FoxDialog::appendLog(const QString& line) {
  if (log_) log_->appendPlainText(line);
}

void FoxDialog::refreshState() {
  const bool running = bridge_ && bridge_->port() != 0;
  const bool connected = bridge_ && bridge_->isConnected();
  if (status_) {
    status_->setText(running ? (connected ? QStringLiteral("client connected")
                                          : QStringLiteral("listening"))
                             : QStringLiteral("stopped"));
  }
  if (indicator_) {
    indicator_->setStyleSheet(connected ? QStringLiteral("color: #35c759;")
                                        : (running ? QStringLiteral("color: #f0a020;")
                                                   : QStringLiteral("color: #888888;")));
  }
  if (toggle_) toggle_->setText(running ? QStringLiteral("Stop") : QStringLiteral("Start"));
  if (port_) port_->setEnabled(!running);
}

}  // namespace lizzie::ui
