#pragma once

#include <QDialog>

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace lizzie {
class ReadBoardClient;
}

namespace lizzie::ui {

/** Connect to the external readboard tool and show its protocol log. */
class ReadBoardDialog : public QDialog {
  Q_OBJECT

 public:
  explicit ReadBoardDialog(lizzie::ReadBoardClient* client, QWidget* parent = nullptr);

  void appendLog(const QString& line);
  void setServerMode(quint16 port);
  void setStatus(const QString& text);

 signals:
  void connectRequested(const QString& host, quint16 port);
  void disconnectRequested();

 private:
  lizzie::ReadBoardClient* client_ = nullptr;
  QLineEdit* host_ = nullptr;
  QSpinBox* port_ = nullptr;
  QPushButton* toggle_ = nullptr;
  QLabel* status_ = nullptr;
  QPlainTextEdit* log_ = nullptr;
};

}  // namespace lizzie::ui
