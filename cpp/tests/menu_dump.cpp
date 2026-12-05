#include <QApplication>
#include <QMenu>
#include <QMenuBar>

#include <cstdio>

#include "ui/main_window.h"

namespace {

void dumpMenu(QMenu* menu, int depth) {
  for (QAction* action : menu->actions()) {
    if (action->isSeparator()) continue;
    std::printf("%*s- %s\n", depth * 2, "", qPrintable(action->text()));
    if (action->menu()) dumpMenu(action->menu(), depth + 1);
  }
}

}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  lizzie::ui::MainWindow window;
  for (QMenuBar* bar : window.findChildren<QMenuBar*>()) {
    if (bar->actions().isEmpty()) continue;
    for (QAction* action : bar->actions()) {
      if (!action->menu()) continue;
      std::printf("## %s\n", qPrintable(action->text()));
      dumpMenu(action->menu(), 1);
    }
    break;
  }
  return 0;
}
