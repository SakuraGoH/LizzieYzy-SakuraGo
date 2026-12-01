#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <deque>
#include <functional>

class QProcess;

namespace lizzie {

/**
 * GTP engine process (counterpart of the Java `Leelaz` transport layer).
 *
 * Owns the child process, line-buffers stdout and lets callers post commands.
 * Analysis lines ("info ...") are forwarded through `output`; responses
 * ("= ..." / "? ...") additionally complete the pending callback.
 */
class GtpEngine : public QObject {
  Q_OBJECT

 public:
  explicit GtpEngine(QObject* parent = nullptr);
  ~GtpEngine() override;

  bool start(const QString& commandLine, const QString& workingDirectory = QString());
  void stop();
  bool isRunning() const;

  void send(const QString& command);
  void command(const QString& cmd, std::function<void(const QString&)> onReply);

  /** Split a shell-ish command line honouring double quotes (Windows paths). */
  static QStringList splitCommandLine(const QString& commandLine);

 signals:
  void output(const QString& line);
  void errorOutput(const QString& line);
  void processStarted();
  void processFinished(int exitCode);

 private:
  void handleStdout();
  void handleStderr();
  void dispatchLine(const QString& line);

  QProcess* process_ = nullptr;
  QString buffer_;
  // One slot per command, consumed in order (GTP answers one command at a time).
  std::deque<std::function<void(const QString&)>> pending_;
};

}  // namespace lizzie
