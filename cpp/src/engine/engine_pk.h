#pragma once

#include <QObject>
#include <QString>

#include <memory>

namespace lizzie {

class EngineMatch;

/** Batch engine-vs-engine matches with colour alternation (engine PK). */
class EnginePk : public QObject {
  Q_OBJECT

 public:
  struct Options {
    QString firstCommand;   // engine A
    QString secondCommand;  // engine B
    int width = 19;
    int height = 19;
    double komi = 7.5;
    int games = 2;
    int maxMoves = 300;
    bool alternateColors = true;
  };

  explicit EnginePk(QObject* parent = nullptr);
  ~EnginePk() override;

  void start(const Options& options);
  void stop();
  bool isRunning() const { return running_; }

  int gamesPlayed() const { return played_; }
  int firstWins() const { return firstWins_; }
  int secondWins() const { return secondWins_; }

 signals:
  void gameStarted(int index, bool firstIsBlack);
  void gameFinished(int index, const QString& result, bool firstWon);
  void finished(int firstWins, int secondWins, int draws);

 private:
  void startGame(int index);
  void onMatchFinished(int index, bool firstIsBlack, const QString& result);

  Options options_;
  std::unique_ptr<EngineMatch> match_;
  bool running_ = false;
  int played_ = 0;
  int firstWins_ = 0;
  int secondWins_ = 0;
};

}  // namespace lizzie
