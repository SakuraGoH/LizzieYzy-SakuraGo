#pragma once

#include <QColor>
#include <QImage>
#include <QString>

namespace lizzie::ui {

/** Theme images / colours, mirroring the Java `Theme` class (subset for now). */
struct Theme {
  QImage boardImage;
  QImage blackStoneImage;
  QImage whiteStoneImage;
  QImage backgroundImage;

  QColor pureBoardColor{217, 152, 77};
  QColor pureBackgroundColor{128, 128, 128};

  bool usePureBoard = false;
  bool usePureStone = false;
  bool showCoordinates = true;
  bool showNameInBoard = true;

  /** Load board/black/white/background images from a theme directory. */
  bool load(const QString& directory);

  static Theme& instance();
};

}  // namespace lizzie::ui
