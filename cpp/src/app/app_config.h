#pragma once

#include <QString>
#include <QVector>

namespace lizzie {

/** One entry of `leelaz.engine-settings-list` in the Java config.txt. */
struct EngineEntry {
  QString name;
  QString command;
  int width = 19;
  int height = 19;
  double komi = 7.5;
  bool isDefault = false;
};

/**
 * Subset of the Java `config.txt` used by the C++ port.
 *
 * The file layout is `{ "leelaz": {...}, "ui": {...}, ... }`, exactly as written
 * by the Java version, so an existing installation can be reused unchanged.
 */
struct AppConfig {
  QVector<EngineEntry> engines;
  int boardWidth = 19;
  int boardHeight = 19;
  double komi = 7.5;
  QString theme;
  bool feidaoEnabled = false;
  int feidaoType = -1;
  int analyzeIntervalCentisec = 10;
  bool playPonder = true;

  static AppConfig load(const QString& filePath, bool* ok = nullptr);

  /** Write the engine list / board size back, preserving every other key. */
  bool saveTo(const QString& filePath) const;

  /** Candidate config.txt locations: next to the executable, then the CWD. */
  static QString defaultPath();

  int defaultEngineIndex() const;
};

}  // namespace lizzie
