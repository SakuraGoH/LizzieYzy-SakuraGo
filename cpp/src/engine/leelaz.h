// High level engine wrapper (port of the Java `Leelaz`).
//
// Owns a GtpEngine, performs the handshake, forwards board setup and moves,
// implements genmove and the continuous analysis stream, and re-emits parsed
// analysis lines for the UI. One instance corresponds to one engine process.
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

#include <memory>

#include "core/rules.h"
#include "core/stone.h"
#include "core/time_control.h"
#include "engine/analysis.h"

namespace lizzie {

class GtpEngine;

/**
 * High level engine wrapper (counterpart of the Java `Leelaz`).
 *
 * Handles the GTP handshake, board setup, move playback, genmove and the
 * continuous analysis stream used by the GUI.
 */
class Leelaz : public QObject {
  Q_OBJECT

 public:
  explicit Leelaz(QObject* parent = nullptr);
  ~Leelaz() override;

  bool start(const QString& commandLine, const QString& workingDirectory = QString());
  void stop();
  bool isLoaded() const { return loaded_; }
  QString engineName() const { return name_; }
  QString engineVersion() const { return version_; }
  bool isKataGo() const { return isKatago_; }

  void setBoardSize(int width, int height);
  void setKomi(double komi);
  void setTimeSettings(const TimeControl& timeControl);
  void setFreeHandicap(const QStringList& vertices);
  void setFixedHandicap(int stones);
  void setTimeLeft(Stone color, int seconds, int stones);
  void applyRules(const RuleSet& rules);
  void clearBoard();

  void play(Stone color, const QString& coordinate);
  void playPass(Stone color);
  void genmove(Stone color);

  void beginAnalyze(Stone color, int intervalMs = 100);
  /** Only request ownership when the heat map needs it (much smaller output). */
  void setAnalyzeOwnership(bool enabled) { analyzeOwnership_ = enabled; }
  void sendRaw(const QString& command);
  void stopAnalyze();

 signals:
  void ready();
  void analysis(const lizzie::AnalysisInfo& info);
  void genmoveReady(const QString& move);
  void stopped();
  void logLine(const QString& line);

 private:
  void onLine(const QString& line);
  static QString colorLetter(Stone color);

  std::unique_ptr<GtpEngine> gtp_;
  QString name_;
  QString version_;
  bool isKatago_ = false;
  bool loaded_ = false;
  bool analyzing_ = false;
  bool analyzeOwnership_ = false;
  bool analysisParsePending_ = false;
  QString pendingAnalysisLine_;
};

}  // namespace lizzie
