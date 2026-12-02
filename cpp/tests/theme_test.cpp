#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>

#include <cstdio>

#include "ui/theme.h"

using namespace lizzie::ui;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}
}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  QCoreApplication::setOrganizationName(QStringLiteral("LizzieYzyTest"));
  QCoreApplication::setApplicationName(QStringLiteral("ThemeTest"));
  const QString settingsDir = QDir::current().filePath(QStringLiteral("settings-test"));
  QDir().mkpath(settingsDir);
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir);

  const QString assets = argc > 1
                             ? QString::fromLocal8Bit(argv[1])
                             : QStringLiteral("../src/main/resources/assets/newtheme");
  Theme& theme = Theme::instance();
  check(theme.load(assets), "theme directory loaded");
  check(theme.fontName == QStringLiteral("Lizzie Default"), "font-name from theme.txt");
  check(theme.uiFontName == QStringLiteral("Lizzie Default"), "ui-font-name from theme.txt");
  check(theme.shadowSize == 85, "shadow-size from theme.txt");
  check(theme.showStoneShadow, "show-stone-shadow default");
  check(!theme.usePureStone, "use-pure-stone from theme.txt");
  check(!theme.usePureBoard, "use-pure-board default");
  check(!theme.boardImage.isNull(), "board image loaded");
  check(!theme.blackStoneImage.isNull(), "black stone image loaded");
  check(!theme.whiteStoneImage.isNull(), "white stone image loaded");
  check(!theme.backgroundImage.isNull(), "background image loaded");

  // Synthetic theme with custom file names and flags.
  QTemporaryDir dir;
  QFile config(QDir(dir.path()).filePath("theme.txt"));
  config.open(QIODevice::WriteOnly);
  config.write(R"({
    "board-image": "myboard.png",
    "background-image": "bg.jpg",
    "black-stone-image": "b.png",
    "white-stone-image": "w.png",
    "use-pure-board": true,
    "use-pure-stone": true,
    "show-stone-shadow": false,
    "shadow-size": 40,
    "font-name": "SimHei"
  })");
  config.close();
  Theme custom;
  custom.load(dir.path());
  check(custom.usePureBoard && custom.usePureStone, "pure flags parsed");
  check(!custom.showStoneShadow && custom.shadowSize == 40, "shadow settings parsed");
  check(custom.fontName == QStringLiteral("SimHei"), "font-name parsed");

  Theme& saved = Theme::instance();
  saved.shadowSize = 137;
  saved.fontName = QStringLiteral("Tahoma");
  saved.usePureStone = true;
  saveThemeOverrides();
  {
    QSettings probe;
    std::printf("probe file=%s\n", qPrintable(probe.fileName()));
    std::printf("probe size=%d font=%s\n", probe.value(QStringLiteral("theme/shadowSize"), -1).toInt(),
                qPrintable(probe.value(QStringLiteral("theme/fontName")).toString()));
  }
  saved.shadowSize = 0;
  saved.fontName.clear();
  saved.usePureStone = false;
  applyThemeOverrides();
  check(saved.shadowSize == 137, "theme shadow size persisted");
  check(saved.fontName == QStringLiteral("Tahoma"), "theme font persisted");
  check(saved.usePureStone, "theme pure stone persisted");
  saved.shadowSize = 85;
  saved.usePureStone = false;

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
