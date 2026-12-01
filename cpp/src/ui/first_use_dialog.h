#pragma once

#include <QDialog>

class QComboBox;
class QLineEdit;

namespace lizzie::ui {

/** Minimal first-run assistant: pick the engine binaries and a theme. */
class FirstUseDialog : public QDialog {
  Q_OBJECT

 public:
  struct Result {
    QString command;
    QString theme;
  };

  explicit FirstUseDialog(const QStringList& themes, QWidget* parent = nullptr);

  Result result() const;

 private:
  void browseExe();
  void browseModel();
  void browseConfig();

  QLineEdit* exe_ = nullptr;
  QLineEdit* model_ = nullptr;
  QLineEdit* config_ = nullptr;
  QComboBox* theme_ = nullptr;
};

}  // namespace lizzie::ui
