#include "ui/theme.h"

#include <QDir>
#include <QFile>
#include <QSettings>

#include <cstdio>
#include <QJsonDocument>
#include <QJsonObject>

namespace lizzie::ui {

Theme& Theme::instance() {
  static Theme theme;
  return theme;
}

QString Theme::assetsDirectory() const {
  if (directory.isEmpty()) return QString();
  return QDir(directory).absoluteFilePath(QStringLiteral(".."));
}

bool Theme::load(const QString& directory) {
  const QDir dir(directory);
  this->directory = dir.absolutePath();

  QString boardName = QStringLiteral("board.png");
  QString blackName = QStringLiteral("black.png");
  QString whiteName = QStringLiteral("white.png");
  QString backgroundName = QStringLiteral("background.jpg");

  QFile config(dir.filePath(QStringLiteral("theme.txt")));
  if (config.open(QIODevice::ReadOnly)) {
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(config.readAll(), &error);
    if (error.error == QJsonParseError::NoError && document.isObject()) {
      const QJsonObject object = document.object();
      // The Java version reads both the correct key and a legacy "oard-image" typo.
      const QString board = object.value(QStringLiteral("board-image")).toString();
      if (!board.isEmpty()) {
        boardName = board;
      } else {
        const QString legacy = object.value(QStringLiteral("oard-image")).toString();
        if (!legacy.isEmpty()) boardName = legacy;
      }
      const QString background = object.value(QStringLiteral("background-image")).toString();
      if (!background.isEmpty()) backgroundName = background;
      const QString black = object.value(QStringLiteral("black-stone-image")).toString();
      if (!black.isEmpty()) blackName = black;
      const QString white = object.value(QStringLiteral("white-stone-image")).toString();
      if (!white.isEmpty()) whiteName = white;

      usePureBoard = object.value(QStringLiteral("use-pure-board")).toBool(false);
      usePureStone = object.value(QStringLiteral("use-pure-stone")).toBool(false);
      usePureBackground = object.value(QStringLiteral("use-pure-background")).toBool(false);
      showStoneShadow = object.value(QStringLiteral("show-stone-shadow")).toBool(true);
      shadowSize = object.value(QStringLiteral("shadow-size")).toInt(85);

      const QString font = object.value(QStringLiteral("font-name")).toString();
      if (!font.isEmpty()) fontName = font;
      const QString uiFont = object.value(QStringLiteral("ui-font-name")).toString();
      if (!uiFont.isEmpty()) uiFontName = uiFont;
      const QString winrateFont = object.value(QStringLiteral("winrate-font-name")).toString();
      if (!winrateFont.isEmpty()) winrateFontName = winrateFont;
    }
  }

  boardImage = QImage(dir.filePath(boardName));
  blackStoneImage = QImage(dir.filePath(blackName));
  whiteStoneImage = QImage(dir.filePath(whiteName));
  backgroundImage = QImage(dir.filePath(backgroundName));
  return !boardImage.isNull();
}

}  // namespace lizzie::ui

namespace lizzie::ui {

void saveThemeOverrides() {
  const Theme& theme = Theme::instance();
  QSettings settings;
  std::fprintf(stderr, "SAVE %s shadow=%d font=%s\n", qPrintable(settings.fileName()),
               theme.shadowSize, qPrintable(theme.fontName));
  settings.setValue(QStringLiteral("theme/fontName"), theme.fontName);
  settings.setValue(QStringLiteral("theme/uiFontName"), theme.uiFontName);
  settings.setValue(QStringLiteral("theme/pureBoard"), theme.usePureBoard);
  settings.setValue(QStringLiteral("theme/pureStone"), theme.usePureStone);
  settings.setValue(QStringLiteral("theme/pureBackground"), theme.usePureBackground);
  settings.setValue(QStringLiteral("theme/stoneShadow"), theme.showStoneShadow);
  settings.setValue(QStringLiteral("theme/shadowSize"), theme.shadowSize);
  settings.sync();
  std::fprintf(stderr, "SAVE status=%d\n", static_cast<int>(settings.status()));
}

void applyThemeOverrides() {
  QSettings settings;
  Theme& theme = Theme::instance();
  if (settings.contains(QStringLiteral("theme/fontName"))) {
    theme.fontName = settings.value(QStringLiteral("theme/fontName")).toString();
  }
  if (settings.contains(QStringLiteral("theme/uiFontName"))) {
    theme.uiFontName = settings.value(QStringLiteral("theme/uiFontName")).toString();
  }
  if (settings.contains(QStringLiteral("theme/pureBoard"))) {
    theme.usePureBoard = settings.value(QStringLiteral("theme/pureBoard")).toBool();
  }
  if (settings.contains(QStringLiteral("theme/pureStone"))) {
    theme.usePureStone = settings.value(QStringLiteral("theme/pureStone")).toBool();
  }
  if (settings.contains(QStringLiteral("theme/pureBackground"))) {
    theme.usePureBackground = settings.value(QStringLiteral("theme/pureBackground")).toBool();
  }
  if (settings.contains(QStringLiteral("theme/stoneShadow"))) {
    theme.showStoneShadow = settings.value(QStringLiteral("theme/stoneShadow")).toBool();
  }
  if (settings.contains(QStringLiteral("theme/shadowSize"))) {
    theme.shadowSize = settings.value(QStringLiteral("theme/shadowSize")).toInt();
  }
}

}  // namespace lizzie::ui