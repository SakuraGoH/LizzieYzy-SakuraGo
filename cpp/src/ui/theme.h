#pragma once

#include <QColor>
#include <QImage>
#include <QString>

namespace lizzie::ui {

/** Persist / restore the user's theme settings (QSettings). */
void saveThemeOverrides();
void applyThemeOverrides();

/** Theme images / colours / fonts, mirroring the Java `Theme` class. */
struct Theme {
  QImage boardImage;
  QImage blackStoneImage;
  QImage whiteStoneImage;
  QImage backgroundImage;

  QColor pureBoardColor{217, 152, 77};
  QColor pureBackgroundColor{128, 128, 128};

  bool usePureBoard = false;
  bool usePureStone = false;
  bool usePureBackground = false;
  bool showCoordinates = true;
  bool showNameInBoard = true;
  bool showStoneShadow = true;
  int shadowSize = 85;

  QString fontName;
  QString uiFontName;
  QString winrateFontName;

  /** Directory this theme was loaded from. */
  QString directory;

  /** Parent directory holding all themes and the shared UI icons. */
  QString assetsDirectory() const;

  /** Load a theme directory: theme.txt (JSON) plus board/stone/background images. */
  bool load(const QString& directory);

  static Theme& instance();
};

}  // namespace lizzie::ui
