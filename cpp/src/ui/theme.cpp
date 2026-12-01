#include "ui/theme.h"

#include <QDir>
#include <QFile>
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
