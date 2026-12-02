#include <QApplication>
#include <QPixmap>
#include <QWidget>

#include <cstdio>

#include "app/app_config.h"
#include "ui/engine_manager_dialog.h"
#include "ui/engine_parameters_dialog.h"
#include "ui/first_use_dialog.h"
#include "ui/lang.h"
#include "ui/settings_dialog.h"
#include "ui/theme_settings_dialog.h"

namespace {
void shoot(QWidget& dialog, const QString& name) {
  lizzie::ui::Lang::instance().localize(&dialog);
  dialog.resize(dialog.sizeHint().expandedTo(QSize(640, 480)));
  dialog.show();
  QCoreApplication::processEvents();
  const QString path = name + QStringLiteral(".png");
  const bool ok = dialog.grab().save(path, "PNG");
  std::printf("%s %s\n", ok ? "saved" : "failed", qPrintable(path));
  dialog.hide();
}
}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  lizzie::ui::Lang::instance().setLanguage(lizzie::ui::Lang::Language::Chinese);
  lizzie::ui::Lang::applyQtTranslations();

  lizzie::ui::SettingsDialog::Values settings;
  lizzie::ui::SettingsDialog settingsDialog(settings);
  shoot(settingsDialog, QStringLiteral("dialog_settings"));

  QVector<lizzie::EngineEntry> engines;
  lizzie::EngineEntry entry;
  entry.name = QStringLiteral("KataGo");
  entry.command = QStringLiteral("katago.exe gtp -model model.bin.gz");
  engines.append(entry);
  lizzie::ui::EngineManagerDialog manager(engines);
  shoot(manager, QStringLiteral("dialog_engines"));

  lizzie::ui::EngineParametersDialog::Values parameters;
  lizzie::ui::EngineParametersDialog parametersDialog(parameters);
  shoot(parametersDialog, QStringLiteral("dialog_parameters"));

  lizzie::ui::FirstUseDialog firstUse({QStringLiteral("newtheme")});
  shoot(firstUse, QStringLiteral("dialog_first_use"));

  lizzie::ui::ThemeSettingsDialog themeDialog;
  shoot(themeDialog, QStringLiteral("dialog_theme"));

  return 0;
}
