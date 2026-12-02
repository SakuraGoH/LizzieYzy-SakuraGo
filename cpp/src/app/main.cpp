#include <QApplication>
#include <QPalette>
#include <QMenuBar>

#ifdef _WIN32
#include <windows.h>
#endif
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPixmap>
#include <QSettings>
#include <QStringList>
#include <QTimer>
#include <cstdio>

#include "ui/board_renderer.h"
#include "app/app_config.h"
#include "ui/sound.h"
#include "ui/lang.h"
#include "ui/main_window.h"
#include "ui/theme.h"

namespace {

bool looksLikeThemeDir(const QString& dir) {
  return QFileInfo::exists(QDir(dir).filePath(QStringLiteral("theme.txt"))) ||
         QFileInfo::exists(QDir(dir).filePath(QStringLiteral("board.png")));
}

/** Explicit argument first, then the assets bundled next to the executable. */
QString resolveThemeDir(const QString& requested) {
  QStringList candidates{requested};
  const QString exeDir = QCoreApplication::applicationDirPath();
  candidates << QDir(exeDir).filePath(QStringLiteral("assets/newtheme"))
             << QDir(exeDir).filePath(QStringLiteral("newtheme"))
             << QDir::current().filePath(QStringLiteral("assets/newtheme"))
             << QDir::current().filePath(QStringLiteral("newtheme"));
  for (const QString& candidate : candidates) {
    if (looksLikeThemeDir(candidate)) return candidate;
  }
  return requested;
}

}  // namespace

int main(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    const std::string arg(argv[i]);
    if (arg == "--version" || arg == "-v") {
      std::printf("LizzieYzy C++ %s\n", LIZZIE_VERSION);
      return 0;
    }
    if (arg == "--help" || arg == "-h") {
      std::printf(
          "LizzieYzy C++ %s\n"
          "usage: lizzie.exe [theme-directory] [record.sgf] [--smoke]\n"
          "  theme-directory  load a theme folder (theme.txt + images)\n"
          "  record.sgf       open a record on start\n"
          "  --smoke          headless self-test that saves smoke.png\n"
          "  --version        print the version and exit\n",
          LIZZIE_VERSION);
      return 0;
    }
  }
#ifdef _WIN32
  // Keep the console subsystem for scripts, but hide its window for normal launches.
  bool consoleWanted = false;
  for (int i = 1; i < argc; ++i) {
    const std::string arg(argv[i]);
    if (arg == "--smoke" || arg == "--version" || arg == "-v" || arg == "--help" ||
        arg == "-h") {
      consoleWanted = true;
    }
  }
  if (!consoleWanted) {
    if (HWND console = GetConsoleWindow()) ShowWindow(console, SW_HIDE);
  }
#endif
  QApplication app(argc, argv);
  QApplication::setStyle(QStringLiteral("Fusion"));
  {
    QPalette light;
    light.setColor(QPalette::Window, QColor(245, 245, 245));
    light.setColor(QPalette::WindowText, QColor(25, 25, 25));
    light.setColor(QPalette::Base, QColor(255, 255, 255));
    light.setColor(QPalette::AlternateBase, QColor(240, 240, 240));
    light.setColor(QPalette::Text, QColor(25, 25, 25));
    light.setColor(QPalette::Button, QColor(240, 240, 240));
    light.setColor(QPalette::ButtonText, QColor(25, 25, 25));
    light.setColor(QPalette::ToolTipBase, QColor(255, 255, 220));
    light.setColor(QPalette::ToolTipText, QColor(20, 20, 20));
    light.setColor(QPalette::Highlight, QColor(0, 120, 215));
    light.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    app.setPalette(light);
  }
  lizzie::ui::Lang::installAutoLocalize();
  lizzie::ui::Lang::applyQtTranslations();

  bool smoke = false;
  bool explicitTheme = false;
  QString themeDir = QStringLiteral("theme");
  QString sgfPath;
  for (int i = 1; i < argc; ++i) {
    const QString arg = QString::fromLocal8Bit(argv[i]);
    if (arg == QStringLiteral("--smoke")) {
      smoke = true;
    } else if (arg.endsWith(QStringLiteral(".sgf"), Qt::CaseInsensitive)) {
      sgfPath = arg;
    } else {
      themeDir = arg;
      explicitTheme = true;
    }
  }

  QString themePath = resolveThemeDir(themeDir);
  if (!explicitTheme) {
    const QString savedTheme = QSettings().value(QStringLiteral("theme/name")).toString();
    if (!savedTheme.isEmpty()) {
      const QString candidate =
          QDir(QFileInfo(themePath).absolutePath()).filePath(savedTheme);
      if (looksLikeThemeDir(candidate)) themePath = candidate;
    }
  }
  lizzie::ui::Theme::instance().load(themePath);
  lizzie::ui::applyThemeOverrides();
  {
    const lizzie::ui::Theme& theme = lizzie::ui::Theme::instance();
    bool configOk = false;
    const lizzie::AppConfig startupConfig =
        lizzie::AppConfig::load(lizzie::AppConfig::defaultPath(), &configOk);
    std::printf("config: ok=%d engines=%d path=%s\n", configOk ? 1 : 0,
                startupConfig.engines.size(),
                qPrintable(lizzie::AppConfig::defaultPath()));
    const QString soundDir = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("sound"));
    std::printf("sound: available=%d dir=%s\n",
                lizzie::ui::Sound::available(soundDir) ? 1 : 0, qPrintable(soundDir));
    std::printf("theme: font='%s' uiFont='%s' shadow=%d pureStone=%d pureBoard=%d\n",
                qPrintable(theme.fontName), qPrintable(theme.uiFontName), theme.shadowSize,
                theme.usePureStone ? 1 : 0, theme.usePureBoard ? 1 : 0);
  }
  const QString uiFont = lizzie::ui::Theme::instance().uiFontName;
  if (!uiFont.isEmpty() && uiFont != QStringLiteral("Lizzie Default")) {
    app.setFont(QFont(uiFont, app.font().pointSize()));
  }

  lizzie::ui::MainWindow window;
  window.show();
  if (!sgfPath.isEmpty()) window.openSgfFile(sgfPath);

  if (smoke) {
    window.playForTest(3, 3, lizzie::Stone::Black);
    window.playForTest(15, 15, lizzie::Stone::White);
    window.playForTest(15, 3, lizzie::Stone::Black);
    window.playForTest(3, 15, lizzie::Stone::White);
    window.boardRenderer()->update();
    window.refreshMoveListForTest();
    window.boardRenderer()->addMarkupForTest(9, 3, lizzie::ui::BoardRenderer::MarkupTool::Triangle);
    window.boardRenderer()->addMarkupForTest(9, 15, lizzie::ui::BoardRenderer::MarkupTool::Square);
    window.boardRenderer()->setHoverForTest(9, 9);
    window.boardRenderer()->setShowOwnershipHeatmap(true);
    window.boardRenderer()->setHint(QPoint(15, 3));
    window.boardRenderer()->setZoom(0.85);
    window.showEstimateForTest();
    window.showMoveNumbersForTest();
    window.boardRenderer()->setFlipped(true);
    window.boardRenderer()->setShowPv(true);
    const QString report = QDir::current().filePath(QStringLiteral("lizzie_report.html"));
    std::printf("report=%d\n", window.exportReportTo(report) ? 1 : 0);
    window.setFakeAnalysisForTest();
    window.showMoveRanksForTest();
    QTimer::singleShot(700, [&window]() {
      QString target = QDir::current().filePath(QStringLiteral("smoke.png"));
      const QPixmap shot = window.grab();
      bool saved = shot.save(target, "PNG");
      if (!saved) {
        target = QDir::temp().filePath(QStringLiteral("smoke.png"));
        saved = shot.save(target, "PNG");
      }
      std::printf("smoke saved=%d -> %s\n", saved ? 1 : 0, qPrintable(target));
      std::fflush(stdout);
      QCoreApplication::quit();
    });
  }
  return app.exec();
}