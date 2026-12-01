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

int AppConfig::defaultEngineIndex() const {
  for (int i = 0; i < engines.size(); ++i) {
    if (engines.at(i).isDefault) return i;
  }
  return engines.isEmpty() ? -1 : 0;
}

}  // namespace lizzie
