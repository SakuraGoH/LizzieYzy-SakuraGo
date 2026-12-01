#include <QApplication>
#include <QTimer>

#include "core/board.h"
#include "ui/board_renderer.h"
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

  lizzie::Board board(19, 19);
  board.place(3, 3, lizzie::Stone::Black);
  board.place(15, 15, lizzie::Stone::White);
  board.place(15, 3, lizzie::Stone::Black);
  board.place(3, 15, lizzie::Stone::White);
  board.place(9, 9, lizzie::Stone::Black);
  lizzie::ui::BoardRenderer renderer;
  renderer.setWindowTitle(QStringLiteral("LizzieYzy C++ - board renderer"));
  renderer.resize(760, 820);
  renderer.setBoard(&board);
  renderer.show();

  if (smoke) {
    QTimer::singleShot(700, [&renderer]() {
      renderer.grab().save(QStringLiteral("smoke.png"));
      QCoreApplication::quit();
    });
  }
  return app.exec();
}
