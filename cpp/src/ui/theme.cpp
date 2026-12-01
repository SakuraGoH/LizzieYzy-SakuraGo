#include "ui/theme.h"

#include <QDir>

namespace lizzie::ui {

Theme& Theme::instance() {
  static Theme theme;
  return theme;
}

bool Theme::load(const QString& directory) {
  const QDir dir(directory);
  const QString board = dir.filePath(QStringLiteral("board.png"));
  const QString black = dir.filePath(QStringLiteral("black.png"));
  const QString white = dir.filePath(QStringLiteral("white.png"));
  const QString background = dir.filePath(QStringLiteral("background.jpg"));

  boardImage = QImage(board);
  blackStoneImage = QImage(black);
  whiteStoneImage = QImage(white);
  backgroundImage = QImage(background);
  return !boardImage.isNull();
}

}  // namespace lizzie::ui
