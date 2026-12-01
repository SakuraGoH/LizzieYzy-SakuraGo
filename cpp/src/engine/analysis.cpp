#include "engine/analysis.h"

#include <QStringList>

#include <array>
#include <cstdlib>

namespace lizzie {

namespace {

bool isKeyword(const QString& token) {
  static const std::array<const char*, 20> kKeywords = {
      "info",     "move",     "visits",   "utility",     "winrate",   "scoreMean",
      "scoreStdev", "scoreLead", "scoreSelfplay", "prior", "lcb",     "order",
      "pv",       "pvVisits", "ownership", "movesOwnership", "playouts", "wl",
      "utilityLcb", "utilityPrior"};
  for (const char* keyword : kKeywords) {
    if (token == QLatin1String(keyword)) return true;
  }
  return false;
}

}  // namespace

QString parseGtpResponseMove(const QString& response) {
  QString text = response.trimmed();
  if (text.startsWith(QLatin1Char('=')) || text.startsWith(QLatin1Char('?'))) {
    text = text.mid(1).trimmed();
  }
  return text;
}

AnalysisInfo parseAnalysisLine(const QString& line) {
  AnalysisInfo info;
  QString text = line.trimmed();
  if (text.startsWith(QLatin1String("info"))) text = text.mid(4).trimmed();

  const QStringList tokens = text.split(QLatin1Char(' '), Qt::SkipEmptyParts);
  MoveInfo* current = nullptr;

  for (int i = 0; i < tokens.size(); ++i) {
    const QString& token = tokens[i];
    if (token == QLatin1String("move")) {
      info.moves.emplace_back();
      current = &info.moves.back();
      if (i + 1 < tokens.size()) current->move = tokens[++i];
    } else if (token == QLatin1String("visits")) {
      if (current && i + 1 < tokens.size()) {
        current->visits = tokens[++i].toInt();
      }
    } else if (token == QLatin1String("winrate")) {
      if (current && i + 1 < tokens.size()) {
        current->winrate = tokens[++i].toDouble();
      }
    } else if (token == QLatin1String("scoreMean")) {
      if (current && i + 1 < tokens.size()) {
        current->scoreMean = tokens[++i].toDouble();
      }
    } else if (token == QLatin1String("scoreStdev")) {
      if (current && i + 1 < tokens.size()) {
        current->scoreStdev = tokens[++i].toDouble();
      }
    } else if (token == QLatin1String("utility")) {
      if (current && i + 1 < tokens.size()) {
        current->utility = tokens[++i].toDouble();
      }
    } else if (token == QLatin1String("lcb")) {
      if (current && i + 1 < tokens.size()) {
        current->lcb = tokens[++i].toDouble();
      }
    } else if (token == QLatin1String("prior")) {
      if (current && i + 1 < tokens.size()) {
        current->prior = tokens[++i].toDouble();
      }
    } else if (token == QLatin1String("pv")) {
      if (current) {
        while (i + 1 < tokens.size() && !isKeyword(tokens[i + 1])) {
          current->pv.push_back(tokens[++i]);
        }
      }
    } else if (token == QLatin1String("pvVisits")) {
      if (current) {
        while (i + 1 < tokens.size() && !isKeyword(tokens[i + 1])) {
          current->pvVisits.push_back(tokens[++i].toInt());
        }
      }
    } else if (token == QLatin1String("ownership")) {
      info.hasOwnership = true;
      info.ownership.clear();
      while (i + 1 < tokens.size() && !isKeyword(tokens[i + 1])) {
        info.ownership.push_back(static_cast<float>(tokens[++i].toDouble()));
      }
    } else if (token == QLatin1String("movesOwnership")) {
      // Moves-ownership lines are huge and not needed for the first pass.
      while (i + 1 < tokens.size() && !isKeyword(tokens[i + 1])) ++i;
    }
  }
  return info;
}

}  // namespace lizzie
