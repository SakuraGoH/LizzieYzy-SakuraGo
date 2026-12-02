#pragma once

#include <QDialog>

class QLineEdit;
class QPlainTextEdit;
class QPushButton;

namespace lizzie {
class Leelaz;
}

namespace lizzie::ui {

/** Raw GTP console: shows engine traffic and lets you send commands. */
class GtpConsoleDialog : public QDialog {
  Q_OBJECT

 public:
  explicit GtpConsoleDialog(lizzie::Leelaz* engine, QWidget* parent = nullptr);

  void appendLine(const QString& line);
  void setEngine(Leelaz* engine) { engine_ = engine; }

 private:
  void sendCommand();

  lizzie::Leelaz* engine_ = nullptr;
  QPlainTextEdit* log_ = nullptr;
  QLineEdit* input_ = nullptr;
  QPushButton* send_ = nullptr;
};

}  // namespace lizzie::ui
