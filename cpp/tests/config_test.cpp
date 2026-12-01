#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QJsonDocument>
#include <QJsonObject>

#include <cstdio>

#include "app/app_config.h"

using namespace lizzie;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}

const char* kSample = R"JSON({
  "leelaz": {
    "analyze-update-interval-centisec": 20,
    "engine-settings-list": [
      {
        "name": "Knife test",
        "command": "\"C:\\\\katago.exe\" gtp -model \"m.bin.gz\" -config \"g.cfg\"",
        "komi": 6.5,
        "width": 19,
        "height": 19,
        "isDefault": false
      },
      {
        "name": "Knife",
        "command": "\"C:\\\\katago.exe\" gtp -model \"m.bin.gz\"",
        "komi": 7.5,
        "width": 13,
        "height": 13,
        "isDefault": true
      }
    ]
  },
  "ui": {
    "board-width": 19,
    "board-height": 19,
    "feidao-enabled": true,
    "feidao-type": 0
  }
})JSON";

}  // namespace

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  QTemporaryDir dir;
  const QString path = QDir(dir.path()).filePath("config.txt");
  {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
      std::printf("cannot write temp config to %s\n", qPrintable(path));
      return 3;
    }
    file.write(kSample);
  }
  check(QFile::exists(path), "temp config written");

  bool ok = false;
  const AppConfig config = AppConfig::load(path, &ok);
  check(ok, "config parsed");
  check(config.engines.size() == 2, "two engines");
  if (config.engines.size() == 2) {
    check(config.engines[0].name == QStringLiteral("Knife test"), "engine 1 name");
    check(config.engines[0].command.contains(QStringLiteral("katago.exe")), "engine 1 command");
    check(config.engines[1].width == 13 && config.engines[1].height == 13, "engine 2 size");
    check(config.engines[1].isDefault, "engine 2 default flag");
  }
  check(config.defaultEngineIndex() == 1, "default engine index");
  check(config.analyzeIntervalCentisec == 20, "analysis interval");
  check(config.feidaoEnabled && config.feidaoType == 0, "feidao settings");
  check(config.komi == 6.5, "komi taken from first engine");

  // Real installation file, when provided.
  if (argc > 1) {
    bool realOk = false;
    const AppConfig real = AppConfig::load(QString::fromLocal8Bit(argv[1]), &realOk);
    std::printf("real config: ok=%d engines=%lld board=%dx%d feidao=%d type=%d\n", realOk ? 1 : 0,
                static_cast<long long>(real.engines.size()), real.boardWidth, real.boardHeight,
                real.feidaoEnabled ? 1 : 0, real.feidaoType);
    for (const EngineEntry& entry : real.engines) {
      std::printf("  engine: %s (%dx%d)\n", qPrintable(entry.name), entry.width, entry.height);
    }

    QTemporaryDir outDir;
    const QString outPath = QDir(outDir.path()).filePath("config.txt");
    check(real.saveTo(outPath), "saveTo writes config.txt");
    bool againOk = false;
    const AppConfig again = AppConfig::load(outPath, &againOk);
    check(againOk && again.engines.size() == real.engines.size(),
          "engine list survives save/load");
    QFile saved(outPath);
    saved.open(QIODevice::ReadOnly);
    const QByteArray savedBytes = saved.readAll();
    check(savedBytes.contains("\"engine-settings-list\""), "engine list key written");
    check(savedBytes.contains("\"play-ponder\""), "unrelated keys preserved");
  }

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
