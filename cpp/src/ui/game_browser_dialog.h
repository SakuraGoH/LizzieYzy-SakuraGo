#pragma once

#include <QDialog>
#include <QStringList>

class QLabel;
class QLineEdit;
class QListWidget;

namespace lizzie::ui {

/** Browse a folder of SGF/GIB records with a small metadata preview. */
class GameBrowserDialog : public QDialog {
  Q_OBJECT

 public:
  explicit GameBrowserDialog(const QString& directory, QWidget* parent = nullptr);

 signals:
  void recordSelected(const QString& path);

 private:
  void scan();
  void previewCurrent();
  void openCurrent();

  QString directory_;
  QLineEdit* dirEdit_ = nullptr;
  QListWidget* list_ = nullptr;
  QLabel* preview_ = nullptr;
};

}  // namespace lizzie::ui
