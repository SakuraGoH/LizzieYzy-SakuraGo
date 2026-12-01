#include "ui/first_use_dialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <functional>

namespace lizzie::ui {

namespace {

QLineEdit* addPathRow(QFormLayout* form, const QString& label, const QString& placeholder,
                      QWidget* parent, const std::function<void()>& browse) {
  auto* row = new QHBoxLayout();
  auto* edit = new QLineEdit(parent);
  edit->setPlaceholderText(placeholder);
  auto* button = new QPushButton(QStringLiteral("Browse..."), parent);
  row->addWidget(edit);
  row->addWidget(button);
  form->addRow(label, row);
  QObject::connect(button, &QPushButton::clicked, parent, browse);
  return edit;
}

}  // namespace

FirstUseDialog::FirstUseDialog(const QStringList& themes, QWidget* parent) : QDialog(parent) {
  setWindowTitle(QStringLiteral("Welcome to LizzieYzy C++"));
  resize(620, 260);

  auto* layout = new QVBoxLayout(this);
  layout->addWidget(new QLabel(QStringLiteral(
      "No engine is configured yet. Point to your KataGo (or Leela Zero) files:\n"
      "you can skip this and use Engine -> Manage engines later."),
      this));
  auto* form = new QFormLayout();
  layout->addLayout(form);

  exe_ = addPathRow(form, QStringLiteral("Engine exe"), QStringLiteral("katago.exe"), this,
                    [this]() { browseExe(); });
  model_ = addPathRow(form, QStringLiteral("Model"), QStringLiteral("model.bin.gz"), this,
                      [this]() { browseModel(); });
  config_ = addPathRow(form, QStringLiteral("GTP config"), QStringLiteral("gtp.cfg"), this,
                       [this]() { browseConfig(); });

  theme_ = new QComboBox(this);
  for (const QString& theme : themes) theme_->addItem(theme);
  form->addRow(QStringLiteral("Theme"), theme_);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, this);
  auto* skip = buttons->addButton(QStringLiteral("Skip"), QDialogButtonBox::RejectRole);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(skip, &QPushButton::clicked, this, &QDialog::reject);
}

void FirstUseDialog::browseExe() {
  const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Engine executable"), {},
                                                    QStringLiteral("Executables (*.exe)"));
  if (!path.isEmpty()) exe_->setText(path);
}

void FirstUseDialog::browseModel() {
  const QString path = QFileDialog::getOpenFileName(
      this, QStringLiteral("Model"), {}, QStringLiteral("Models (*.bin.gz *.txt.gz *.onnx);;All files (*)"));
  if (!path.isEmpty()) model_->setText(path);
}

void FirstUseDialog::browseConfig() {
  const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("GTP config"), {},
                                                    QStringLiteral("Config (*.cfg);;All files (*)"));
  if (!path.isEmpty()) config_->setText(path);
}

FirstUseDialog::Result FirstUseDialog::result() const {
  Result result;
  const QString exe = exe_->text().trimmed();
  const QString model = model_->text().trimmed();
  const QString config = config_->text().trimmed();
  if (!exe.isEmpty()) {
    result.command = QStringLiteral("\"%1\" gtp").arg(exe);
    if (!model.isEmpty()) result.command += QStringLiteral(" -model \"%1\"").arg(model);
    if (!config.isEmpty()) result.command += QStringLiteral(" -config \"%1\"").arg(config);
  }
  if (theme_ && theme_->currentIndex() >= 0) result.theme = theme_->currentText();
  return result;
}

}  // namespace lizzie::ui
