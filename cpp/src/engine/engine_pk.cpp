#include "engine/engine_pk.h"

#include "core/scoring.h"
#include "engine/engine_match.h"

namespace lizzie {

EnginePk::EnginePk(QObject* parent) : QObject(parent) {}

EnginePk::~EnginePk() { stop(); }

void EnginePk::start(const Options& options) {
  stop();
  options_ = options;
  running_ = true;
  played_ = 0;
  firstWins_ = 0;
  secondWins_ = 0;
  startGame(0);
}

void EnginePk::stop() {
  running_ = false;
  if (match_) {
    match_->stop();
    match_.reset();
  }
}

void EnginePk::startGame(int index) {
  if (!running_) return;
  if (index >= options_.games) {
    running_ = false;
    const int draws = options_.games - firstWins_ - secondWins_;
    emit finished(firstWins_, secondWins_, draws);
    return;
  }

  const bool firstIsBlack = !options_.alternateColors || (index % 2 == 0);
  const QString blackCommand = firstIsBlack ? options_.firstCommand : options_.secondCommand;
  const QString whiteCommand = firstIsBlack ? options_.secondCommand : options_.firstCommand;

  match_ = std::make_unique<EngineMatch>(this);
  connect(match_.get(), &EngineMatch::finished, this,
          [this, index, firstIsBlack](const QString& result) {
            onMatchFinished(index, firstIsBlack, result);
          });
  emit gameStarted(index, firstIsBlack);
  match_->start(blackCommand, whiteCommand, options_.width, options_.height, options_.komi,
                options_.maxMoves);
}

void EnginePk::onMatchFinished(int index, bool firstIsBlack, const QString& result) {
  if (!running_) return;
  ++played_;

  bool firstWon = false;
  const QString trimmed = result.trimmed();
  if (trimmed.startsWith(QLatin1String("B+")) || trimmed.startsWith(QLatin1String("W+"))) {
    const bool blackWon = trimmed.startsWith(QLatin1String("B+"));
    firstWon = (blackWon == firstIsBlack);
  } else if (match_) {
    // No resignation/limit: score the final position.
    const ScoreResult score = scoreBoard(match_->board(), options_.komi, ScoringRule::Area);
    const std::string text = score.resultString();
    const bool blackWon = !text.empty() && text[0] == 'B';
    firstWon = (blackWon == firstIsBlack);
  }

  if (firstWon) {
    ++firstWins_;
  } else {
    ++secondWins_;
  }
  emit gameFinished(index, result, firstWon);

  if (match_) {
    match_->stop();
    match_.reset();
  }
  startGame(index + 1);
}

}  // namespace lizzie
