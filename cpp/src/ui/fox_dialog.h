#pragma once

#include <QDialog>

class QCheckBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace lizzie {
class FoxBridge;
}

namespace lizzie::ui {

/** Small control window for the Fox direct connection (port + status + log). */
class FoxDialog : public QDialog {
  Q_OBJECT

 public:
  FoxDialog(lizzie::FoxBridge* bridge, QWidget* parent = nullptr);

  void appendLog(const QString& line);
  void refreshState();

 signals:
  void autoPlayChanged(bool enabled);
  void startRequested(quint16 port);
  void stopRequested();

 private:
  lizzie::FoxBridge* bridge_ = nullptr;
  QSpinBox* port_ = nullptr;
  QPushButton* toggle_ = nullptr;
  QLabel* status_ = nullptr;
  QLabel* indicator_ = nullptr;
  QCheckBox* autoPlay_ = nullptr;
  QPlainTextEdit* log_ = nullptr;
};

}  // namespace lizzie::ui
