// Two-engine match driver (port of the Java EngineManager game loop).
//
// Starts two Leelaz instances, alternates genmove, applies pass/resign and the
// move limit, forwards each move to the opponent engine and reports the result
// string ("B+R", "W+R", "two passes", "max moves reached").
#pragma once

#include <QObject>
#include <QString>

#include <memory>

#include "core/board.h"
#include "core/time_control.h"

namespace lizzie {

class Leelaz;

/** Drives a full game between two GTP engines (counterpart of `EngineManager`). */
class EngineMatch : public QObject {
  Q_OBJECT

 public:
  explicit EngineMatch(QObject* parent = nullptr);
  ~EngineMatch() override;

  bool start(const QString& blackCommand, const QString& whiteCommand, int width = 19,
             int height = 19, double komi = 7.5, int maxMoves = 400,
             const TimeControl& timeControl = TimeControl{});
  void stop();
  bool isRunning() const { return running_; }

  Board& board() { return board_; }
  const Board& board() const { return board_; }

 signals:
  void ready();
  void moveMade(int number, Stone color, const QString& move);
  void finished(const QString& result);

 private:
  void onEngineReady();
  void nextTurn();
  void onGenmove(Stone color, const QString& move);
  void finish(const QString& result);
  Leelaz* engineFor(Stone color) const;
  Leelaz* otherEngine(Stone color) const;

  Board board_;
  std::unique_ptr<Leelaz> black_;
  std::unique_ptr<Leelaz> white_;
  double komi_ = 7.5;
  TimeControl timeControl_;
  int maxMoves_ = 400;
  int readyCount_ = 0;
  bool running_ = false;
  bool waitingGenmove_ = false;
  int consecutivePasses_ = 0;
  Stone previousColor_ = Stone::Empty;
};

}  // namespace lizzie
