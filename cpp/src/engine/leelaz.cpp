#include "engine/leelaz.h"

#include <QStringList>
#include <QTimer>

#include "engine/gtp_engine.h"

namespace lizzie {

Leelaz::Leelaz(QObject* parent) : QObject(parent) {}

Leelaz::~Leelaz() = default;

QString Leelaz::colorLetter(Stone color) { return color == Stone::Black ? "B" : "W"; }

bool Leelaz::start(const QString& commandLine, const QString& workingDirectory) {
  gtp_ = std::make_unique<GtpEngine>(this);
  connect(gtp_.get(), &GtpEngine::output, this, &Leelaz::onLine);
  connect(gtp_.get(), &GtpEngine::errorOutput, this, &Leelaz::logLine);
  connect(gtp_.get(), &GtpEngine::processFinished, this, [this](int) {
    loaded_ = false;
    analyzing_ = false;
    emit stopped();
  });

  if (!gtp_->start(commandLine, workingDirectory)) return false;

  loaded_ = false;
  gtp_->command("name", [this](const QString& reply) {
    name_ = parseGtpResponseMove(reply);
    isKatago_ = name_.contains(QLatin1String("KataGo"), Qt::CaseInsensitive);
    gtp_->command("version", [this](const QString& v) {
      version_ = parseGtpResponseMove(v);
      loaded_ = true;
      emit ready();
    });
  });
  return true;
}

void Leelaz::stop() {
  if (gtp_) {
    gtp_->stop();
    gtp_.reset();
  }
  loaded_ = false;
}

void Leelaz::setBoardSize(int width, int height) {
  if (!gtp_) return;
  if (width != height) {
    gtp_->send(QStringLiteral("rectangular_boardsize %1 %2").arg(width).arg(height));
  } else {
    gtp_->send(QStringLiteral("boardsize %1").arg(width));
  }
}

void Leelaz::setKomi(double komi) {
  if (!gtp_) return;
  gtp_->send(QStringLiteral("komi %1").arg(komi));
}

void Leelaz::setTimeSettings(const TimeControl& timeControl) {
  if (!gtp_ || !timeControl.enabled()) return;
  gtp_->send(QString::fromStdString(timeControl.toGtpSettings()));
}

void Leelaz::setFixedHandicap(int stones) {
  if (!gtp_ || stones <= 0) return;
  gtp_->send(QStringLiteral("fixed_handicap ") + QString::number(stones));
}

void Leelaz::setFreeHandicap(const QStringList& vertices) {
  if (!gtp_ || vertices.isEmpty()) return;
  gtp_->send(QStringLiteral("set_free_handicap ") + vertices.join(QLatin1Char(' ')));
}

void Leelaz::setTimeLeft(Stone color, int seconds, int stones) {
  if (!gtp_) return;
  gtp_->send(QStringLiteral("time_left %1 %2 %3").arg(colorLetter(color)).arg(seconds).arg(stones));
}

void Leelaz::applyRules(const RuleSet& rules) {
  if (!gtp_ || !isKatago_) return;
  gtp_->send(QStringLiteral("kata-set-rules ") + QString::fromStdString(rules.toKataRulesJson()));
}

void Leelaz::clearBoard() {
  if (!gtp_) return;
  gtp_->send(QStringLiteral("clear_board"));
}

void Leelaz::play(Stone color, const QString& coordinate) {
  if (!gtp_) return;
  gtp_->send(QStringLiteral("play %1 %2").arg(colorLetter(color), coordinate));
}

void Leelaz::playPass(Stone color) {
  if (!gtp_) return;
  gtp_->send(QStringLiteral("play %1 pass").arg(colorLetter(color)));
}

void Leelaz::genmove(Stone color) {
  if (!gtp_) return;
  analyzing_ = false;
  gtp_->command(QStringLiteral("genmove %1").arg(colorLetter(color)), [this](const QString& reply) {
    emit genmoveReady(parseGtpResponseMove(reply));
  });
}

void Leelaz::sendRaw(const QString& command) {
  if (!gtp_ || command.trimmed().isEmpty()) return;
  gtp_->send(command.trimmed());
}

void Leelaz::beginAnalyze(Stone color, int intervalMs) {
  if (!gtp_) return;
  const QString command =
      isKatago_ ? QStringLiteral("kata-analyze %1 %2 ownership true")
                      .arg(colorLetter(color))
                      .arg(intervalMs)
                : QStringLiteral("lz-analyze %1 %2").arg(colorLetter(color)).arg(intervalMs / 10);
  analyzing_ = true;
  gtp_->send(command);
}

void Leelaz::stopAnalyze() {
  if (!gtp_ || !analyzing_) return;
  analyzing_ = false;
  gtp_->send(QStringLiteral("stop"));
}

void Leelaz::onLine(const QString& line) {
  if (!line.startsWith(QLatin1String("info"))) emit logLine(line);
  if (!line.startsWith(QLatin1String("info"))) return;
  // kata-analyze can output far faster than the UI needs. Parse only the newest
  // line and at most every 50 ms; older lines are dropped (the Java reader keeps
  // the latest line in the same way).
  pendingAnalysisLine_ = line;
  if (analysisParsePending_) return;
  analysisParsePending_ = true;
  QTimer::singleShot(50, this, [this]() {
    analysisParsePending_ = false;
    if (pendingAnalysisLine_.isEmpty()) return;
    const QString line = pendingAnalysisLine_;
    pendingAnalysisLine_.clear();
    emit analysis(parseAnalysisLine(line));
  });
}

}  // namespace lizzie
