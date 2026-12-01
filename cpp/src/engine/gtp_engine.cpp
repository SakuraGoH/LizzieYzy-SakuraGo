#include "engine/gtp_engine.h"

#include <QProcess>
#include <QStringList>

namespace lizzie {

GtpEngine::GtpEngine(QObject* parent) : QObject(parent) {}

GtpEngine::~GtpEngine() { stop(); }

QStringList GtpEngine::splitCommandLine(const QString& commandLine) {
  QStringList parts;
  QString current;
  bool inQuotes = false;
  for (const QChar ch : commandLine) {
    if (ch == QLatin1Char('"')) {
      inQuotes = !inQuotes;
      continue;
    }
    if (ch.isSpace() && !inQuotes) {
      if (!current.isEmpty()) {
        parts << current;
        current.clear();
      }
      continue;
    }
    current.append(ch);
  }
  if (!current.isEmpty()) parts << current;
  return parts;
}

bool GtpEngine::start(const QString& commandLine, const QString& workingDirectory) {
  stop();
  const QStringList parts = splitCommandLine(commandLine);
  if (parts.isEmpty()) return false;

  process_ = new QProcess(this);
  if (!workingDirectory.isEmpty()) process_->setWorkingDirectory(workingDirectory);
  process_->setProgram(parts.first());
  if (parts.size() > 1) process_->setArguments(parts.mid(1));
  process_->setProcessChannelMode(QProcess::SeparateChannels);

  connect(process_, &QProcess::readyReadStandardOutput, this, &GtpEngine::handleStdout);
  connect(process_, &QProcess::readyReadStandardError, this, &GtpEngine::handleStderr);
  connect(process_, &QProcess::started, this, &GtpEngine::processStarted);
  connect(process_, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus) {
    emit processFinished(exitCode);
  });

  process_->start();
  process_->waitForStarted(30000);
  return process_->state() != QProcess::NotRunning;
}

void GtpEngine::stop() {
  if (!process_) return;
  if (process_->state() != QProcess::NotRunning) {
    process_->write("quit\n");
    process_->closeWriteChannel();
    if (!process_->waitForFinished(1500)) {
      process_->kill();
      process_->waitForFinished(1500);
    }
  }
  process_->deleteLater();
  process_ = nullptr;
  buffer_.clear();
  pending_.clear();
}

bool GtpEngine::isRunning() const {
  return process_ && process_->state() == QProcess::Running;
}

void GtpEngine::send(const QString& command) {
  if (!isRunning()) return;
  pending_.push_back(nullptr);  // setup commands still answer, keep the FIFO aligned
  process_->write(command.toUtf8());
  process_->write("\n");
  process_->waitForBytesWritten(50);
}

void GtpEngine::command(const QString& cmd, std::function<void(const QString&)> onReply) {
  if (!isRunning()) return;
  pending_.push_back(std::move(onReply));
  process_->write(cmd.toUtf8());
  process_->write("\n");
  process_->waitForBytesWritten(50);
}

void GtpEngine::handleStdout() {
  if (!process_) return;
  buffer_ += QString::fromUtf8(process_->readAllStandardOutput());
  int newline = buffer_.indexOf(QLatin1Char('\n'));
  while (newline >= 0) {
    QString line = buffer_.left(newline);
    buffer_.remove(0, newline + 1);
    if (line.endsWith(QLatin1Char('\r'))) line.chop(1);
    if (!line.isEmpty()) dispatchLine(line);
    newline = buffer_.indexOf(QLatin1Char('\n'));
  }
}

void GtpEngine::handleStderr() {
  if (!process_) return;
  const QString text = QString::fromUtf8(process_->readAllStandardError());
  for (const QString& line : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
    emit errorOutput(line);
  }
}

void GtpEngine::dispatchLine(const QString& line) {
  emit output(line);
  if (line.startsWith(QLatin1Char('=')) || line.startsWith(QLatin1Char('?'))) {
    if (!pending_.empty()) {
      auto reply = std::move(pending_.front());
      pending_.pop_front();
      if (reply) reply(line);
    }
  }
}

}  // namespace lizzie
