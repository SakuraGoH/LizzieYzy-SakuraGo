#include <QApplication>
#include <QDir>
#include <QFont>
#include <QPixmap>
#include <QTimer>
#include <cstdio>

#include "ui/board_renderer.h"
#include "ui/main_window.h"
#include "ui/theme.h"

int main(int argc, char** argv) {
  QApplication app(argc, argv);

  bool smoke = false;
  QString themeDir = QStringLiteral("theme");
  for (int i = 1; i < argc; ++i) {
    const QString arg = QString::fromLocal8Bit(argv[i]);
    if (arg == QStringLiteral("--smoke")) {
      smoke = true;
    } else {
      themeDir = arg;
    }
  }

  lizzie::ui::Theme::instance().load(themeDir);
  {
    const lizzie::ui::Theme& theme = lizzie::ui::Theme::instance();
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

  if (smoke) {
    window.board()->place(3, 3, lizzie::Stone::Black);
    window.board()->place(15, 15, lizzie::Stone::White);
    window.board()->place(15, 3, lizzie::Stone::Black);
    window.board()->place(3, 15, lizzie::Stone::White);
    window.boardRenderer()->update();
    window.refreshMoveListForTest();
    window.setFakeAnalysisForTest();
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
