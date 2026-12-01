#include "app/app_config.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace lizzie {

AppConfig AppConfig::load(const QString& filePath, bool* ok) {
  AppConfig config;
  QFile file(filePath);
  if (!file.open(QIODevice::ReadOnly)) {
    if (ok) *ok = false;
    return config;
  }
  QJsonParseError error{};
  const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
  if (error.error != QJsonParseError::NoError || !document.isObject()) {
    if (ok) *ok = false;
    return config;
  }
  const QJsonObject root = document.object();

  const QJsonObject leelaz = root.value(QStringLiteral("leelaz")).toObject();
  if (leelaz.contains(QStringLiteral("analyze-update-interval-centisec"))) {
    config.analyzeIntervalCentisec =
        leelaz.value(QStringLiteral("analyze-update-interval-centisec")).toInt(10);
  }
  config.playPonder = leelaz.value(QStringLiteral("play-ponder")).toBool(true);
  const QJsonArray engineList = leelaz.value(QStringLiteral("engine-settings-list")).toArray();
  for (const QJsonValue& value : engineList) {
    const QJsonObject object = value.toObject();
    EngineEntry entry;
    entry.name = object.value(QStringLiteral("name")).toString();
    entry.command = object.value(QStringLiteral("command")).toString();
    entry.width = object.value(QStringLiteral("width")).toInt(19);
    entry.height = object.value(QStringLiteral("height")).toInt(19);
    entry.komi = object.value(QStringLiteral("komi")).toDouble(7.5);
    entry.isDefault = object.value(QStringLiteral("isDefault")).toBool(false);
    if (entry.width < 2) entry.width = 19;
    if (entry.height < 2) entry.height = 19;
    config.engines.append(entry);
  }

  const QJsonObject ui = root.value(QStringLiteral("ui")).toObject();
  config.boardWidth = ui.value(QStringLiteral("board-width")).toInt(19);
  config.boardHeight = ui.value(QStringLiteral("board-height")).toInt(19);
  if (config.boardWidth < 2) config.boardWidth = 19;
  if (config.boardHeight < 2) config.boardHeight = 19;
  config.theme = ui.value(QStringLiteral("theme")).toString();
  config.feidaoEnabled = ui.value(QStringLiteral("feidao-enabled")).toBool(false);
  config.feidaoType = ui.value(QStringLiteral("feidao-type")).toInt(-1);
  config.komi = 7.5;
  if (!config.engines.isEmpty()) config.komi = config.engines.first().komi;

  if (ok) *ok = true;
  return config;
}

QString AppConfig::defaultPath() {
  const QString beside = QDir(QCoreApplication::applicationDirPath()).filePath("config.txt");
  if (QFile::exists(beside)) return beside;
  return QDir::current().filePath("config.txt");
}

bool AppConfig::saveTo(const QString& filePath) const {
  QJsonObject root;
  QFile input(filePath);
  if (input.open(QIODevice::ReadOnly)) {
    const QJsonDocument document = QJsonDocument::fromJson(input.readAll());
    if (document.isObject()) root = document.object();
    input.close();
  }

  QJsonObject leelaz = root.value(QStringLiteral("leelaz")).toObject();
  QJsonArray engineArray;
  for (const EngineEntry& entry : engines) {
    QJsonObject object;
    object.insert(QStringLiteral("name"), entry.name);
    object.insert(QStringLiteral("command"), entry.command);
    object.insert(QStringLiteral("width"), entry.width);
    object.insert(QStringLiteral("height"), entry.height);
    object.insert(QStringLiteral("komi"), entry.komi);
    object.insert(QStringLiteral("isDefault"), entry.isDefault);
    object.insert(QStringLiteral("preload"), false);
    object.insert(QStringLiteral("ip"), QString());
    object.insert(QStringLiteral("port"), QString());
    object.insert(QStringLiteral("userName"), QString());
    object.insert(QStringLiteral("password"), QString());
    object.insert(QStringLiteral("initialCommand"), QString());
    object.insert(QStringLiteral("useJavaSSH"), false);
    object.insert(QStringLiteral("useKeyGen"), false);
    object.insert(QStringLiteral("keyGenPath"), QString());
    engineArray.append(object);
  }
  leelaz.insert(QStringLiteral("engine-settings-list"), engineArray);
  leelaz.insert(QStringLiteral("play-ponder"), playPonder);
  root.insert(QStringLiteral("leelaz"), leelaz);

  QJsonObject ui = root.value(QStringLiteral("ui")).toObject();
  ui.insert(QStringLiteral("board-width"), boardWidth);
  ui.insert(QStringLiteral("board-height"), boardHeight);
  if (!theme.isEmpty()) ui.insert(QStringLiteral("theme"), theme);
  ui.insert(QStringLiteral("board-height"), boardHeight);
  root.insert(QStringLiteral("ui"), ui);

  QFile output(filePath);
  if (!output.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
  output.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
  return true;
}
int AppConfig::defaultEngineIndex() const {
  for (int i = 0; i < engines.size(); ++i) {
    if (engines.at(i).isDefault) return i;
  }
  return engines.isEmpty() ? -1 : 0;
}

}  // namespace lizzie
