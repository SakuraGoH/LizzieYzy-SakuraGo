#pragma once

#include <string>

namespace lizzie {

enum class ScoringRule {
  Area,       // Chinese / AGA
  Territory,  // Japanese / Korean
};

enum class KoRule {
  Simple,   // basic ko
  Positional,
  Situational,
  Spight,
};

/** Rule set used by the board and forwarded to KataGo (`kata-set-rules`). */
struct RuleSet {
  ScoringRule scoring = ScoringRule::Area;
  KoRule ko = KoRule::Simple;
  bool suicideAllowed = false;
  bool friendlyPassOk = false;
  double defaultKomi = 7.5;
  std::string name = "Chinese";

  static RuleSet chinese() { return RuleSet{ScoringRule::Area, KoRule::Simple, false, false, 7.5, "Chinese"}; }
  static RuleSet japanese() {
    return RuleSet{ScoringRule::Territory, KoRule::Simple, false, false, 6.5, "Japanese"};
  }
  static RuleSet korean() {
    return RuleSet{ScoringRule::Territory, KoRule::Simple, false, false, 6.5, "Korean"};
  }
  static RuleSet aga() { return RuleSet{ScoringRule::Area, KoRule::Situational, false, true, 7.5, "AGA"}; }

  /** JSON payload accepted by KataGo's `kata-set-rules`. */
  std::string toKataRulesJson() const;
};

}  // namespace lizzie
