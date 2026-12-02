#include <QApplication>
#include <QPixmap>
#include <QWidget>
#include <QTemporaryDir>

#include <cstdio>

#include "app/app_config.h"
#include "ui/engine_manager_dialog.h"
#include "ui/engine_parameters_dialog.h"
#include "engine/fox_bridge.h"
#include "ui/first_use_dialog.h"
#include "ui/fox_dialog.h"
#include "ui/lang.h"
#include "ui/settings_dialog.h"
#include "ui/theme_settings_dialog.h"
#include "ui/analysis_batch_dialog.h"
#include "ui/board_editor_dialog.h"
#include "ui/engine_match_dialog.h"
#include "ui/engine_pk_dialog.h"
#include "ui/gtp_console_dialog.h"
#include "ui/tsumego_dialog.h"

namespace {
QString gSuffix;
void shoot(QWidget& dialog, const QString& name) {
  lizzie::ui::Lang::instance().localize(&dialog);
  dialog.resize(dialog.sizeHint().expandedTo(QSize(640, 480)));
  dialog.show();
  QCoreApplication::processEvents();
  const QString path = name + gSuffix + QStringLiteral(".png");
  const bool ok = dialog.grab().save(path, "PNG");
  std::printf("%s %s\n", ok ? "saved" : "failed", qPrintable(path));
  dialog.hide();
}
}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  bool english = false;
  for (int i = 1; i < argc; ++i) {
    if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--english")) english = true;
  }
  gSuffix = english ? QStringLiteral("_en") : QString();
  lizzie::ui::Lang::instance().setLanguage(english ? lizzie::ui::Lang::Language::English
                                                  : lizzie::ui::Lang::Language::Chinese);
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

  lizzie::ui::BoardEditorDialog editor(19, 19);
  shoot(editor, QStringLiteral("dialog_editor"));

  lizzie::ui::EngineMatchDialog match(engines);
  shoot(match, QStringLiteral("dialog_match"));

  lizzie::ui::EnginePkDialog pk(engines);
  shoot(pk, QStringLiteral("dialog_pk"));

  lizzie::ui::AnalysisBatchDialog batch(nullptr);
  shoot(batch, QStringLiteral("dialog_batch"));

  lizzie::ui::GtpConsoleDialog console(nullptr);
  shoot(console, QStringLiteral("dialog_console"));

  QTemporaryDir tsumegoDir;
  lizzie::ui::TsumegoDialog tsumego(tsumegoDir.isValid() ? tsumegoDir.path() : QStringLiteral("."));
  shoot(tsumego, QStringLiteral("dialog_tsumego"));
  lizzie::FoxBridge foxBridge;
  lizzie::ui::FoxDialog fox(&foxBridge);
  shoot(fox, QStringLiteral("dialog_fox"));

  return 0;
}
