#include "engine/engine_match.h"

#include <QPoint>
#include <QStringList>

#include "engine/leelaz.h"

namespace lizzie {

namespace {

std::optional<QPoint> parseCoord(const QString& move, int width, int height) {
  if (move.size() < 2) return std::nullopt;
  const QChar letter = move.at(0).toUpper();
  if (letter < QLatin1Char('A') || letter > QLatin1Char('Z')) return std::nullopt;
  int x = letter.unicode() - 'A';
  if (letter > QLatin1Char('I')) --x;
  bool ok = false;
  const int number = move.mid(1).toInt(&ok);
  if (!ok) return std::nullopt;
  const int y = height - number;
  if (x < 0 || x >= width || y < 0 || y >= height) return std::nullopt;
  return QPoint(x, y);
}

QString coordinateFromPoint(int x, int y, int height) {
  int letterIndex = x;
  if (x >= 8) ++letterIndex;
  return QString(QChar('A' + letterIndex)) + QString::number(height - y);
}

}  // namespace

EngineMatch::EngineMatch(QObject* parent) : QObject(parent) {}

EngineMatch::~EngineMatch() { stop(); }

Leelaz* EngineMatch::engineFor(Stone color) const {
  return color == Stone::Black ? black_.get() : white_.get();
}

Leelaz* EngineMatch::otherEngine(Stone color) const {
  return color == Stone::Black ? white_.get() : black_.get();
}

bool EngineMatch::start(const QString& blackCommand, const QString& whiteCommand, int width,
                        int height, double komi, int maxMoves, const TimeControl& timeControl) {
  stop();
  timeControl_ = timeControl;
  board_ = Board(width, height);
  komi_ = komi;
  maxMoves_ = maxMoves;
  readyCount_ = 0;
  consecutivePasses_ = 0;
  previousColor_ = Stone::Empty;
  running_ = true;
  waitingGenmove_ = false;

  black_ = std::make_unique<Leelaz>(this);
  white_ = std::make_unique<Leelaz>(this);

  for (Leelaz* engine : {black_.get(), white_.get()}) {
    connect(engine, &Leelaz::ready, this, &EngineMatch::onEngineReady);
  }
  connect(black_.get(), &Leelaz::genmoveReady, this,
          [this](const QString& move) { onGenmove(Stone::Black, move); });
  connect(white_.get(), &Leelaz::genmoveReady, this,
          [this](const QString& move) { onGenmove(Stone::White, move); });

  if (!black_->start(blackCommand) || !white_->start(whiteCommand)) {
    finish(QStringLiteral("failed to start engines"));
    return false;
  }
  return true;
}

void EngineMatch::stop() {
  running_ = false;
  waitingGenmove_ = false;
  if (black_) {
    black_->stop();
    black_.reset();
  }
  if (white_) {
    white_->stop();
    white_.reset();
  }
}

void EngineMatch::onEngineReady() {
  ++readyCount_;
  if (readyCount_ < 2 || !running_) return;
  for (Leelaz* engine : {black_.get(), white_.get()}) {
    engine->setBoardSize(board_.width(), board_.height());
    engine->setKomi(komi_);
    engine->applyRules(RuleSet::chinese());
    if (timeControl_.enabled()) engine->setTimeSettings(timeControl_);
    engine->clearBoard();
  }
  emit ready();
  nextTurn();
}

void EngineMatch::nextTurn() {
  if (!running_) return;
  if (board_.moveNumber() >= maxMoves_) {
    finish(QStringLiteral("max moves reached"));
    return;
  }
  const Stone color = board_.blacksTurn() ? Stone::Black : Stone::White;
  Leelaz* engine = engineFor(color);
  if (!engine || !engine->isLoaded()) {
    finish(QStringLiteral("engine lost"));
    return;
  }
  waitingGenmove_ = true;
  engine->genmove(color);
}

void EngineMatch::onGenmove(Stone color, const QString& move) {
  if (!running_ || !waitingGenmove_) return;
  const Stone turn = board_.blacksTurn() ? Stone::Black : Stone::White;
  if (color != turn) return;  // stale reply
  waitingGenmove_ = false;

  const QString normalized = move.trimmed();
  if (normalized.compare(QStringLiteral("resign"), Qt::CaseInsensitive) == 0) {
    finish(color == Stone::Black ? QStringLiteral("W+R") : QStringLiteral("B+R"));
    return;
  }

  Leelaz* other = otherEngine(color);
  if (normalized.compare(QStringLiteral("pass"), Qt::CaseInsensitive) == 0) {
    if (previousColor_ == color) {
      ++consecutivePasses_;
    } else {
      consecutivePasses_ = 1;
    }
    previousColor_ = color;
    board_.pass(color);
    if (other) other->playPass(color);
    emit moveMade(board_.moveNumber(), color, QStringLiteral("pass"));
    if (consecutivePasses_ >= 2) {
      finish(QStringLiteral("two passes"));
      return;
    }
    nextTurn();
    return;
  }

  const auto coord = parseCoord(normalized, board_.width(), board_.height());
  if (!coord) {
    finish(QStringLiteral("illegal move: ") + normalized);
    return;
  }
  if (!board_.place(coord->x(), coord->y(), color)) {
    finish(QStringLiteral("illegal move: ") + normalized);
    return;
  }
  consecutivePasses_ = 0;
  previousColor_ = color;
  if (other) other->play(color, coordinateFromPoint(coord->x(), coord->y(), board_.height()));
  emit moveMade(board_.moveNumber(), color, normalized);
  nextTurn();
}

void EngineMatch::finish(const QString& result) {
  if (!running_ && result.isEmpty()) return;
  running_ = false;
  waitingGenmove_ = false;
  emit finished(result);
}

}  // namespace lizzie
