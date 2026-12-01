#include "core/rules.h"

#include <sstream>

namespace lizzie {

std::string RuleSet::toKataRulesJson() const {
  std::ostringstream os;
  os << "{";
  os << "\"scoring\":\"" << (scoring == ScoringRule::Area ? "AREA" : "TERRITORY") << "\",";
  switch (ko) {
    case KoRule::Simple:
      os << "\"ko\":\"SIMPLE\",";
      break;
    case KoRule::Positional:
      os << "\"ko\":\"POSITIONAL\",";
      break;
    case KoRule::Situational:
      os << "\"ko\":\"SITUATIONAL\",";
      break;
    case KoRule::Spight:
      os << "\"ko\":\"SPIGHT\",";
      break;
  }
  os << "\"suicide\":" << (suicideAllowed ? "true" : "false") << ',';
  os << "\"friendlyPassOk\":" << (friendlyPassOk ? "true" : "false") << ',';
  os << "\"whiteHandicapBonus\":\"N\",";
  os << "\"tax\":\"NONE\",";
  os << "\"hasButton\":false";
  os << "}";
  return os.str();
}

}  // namespace lizzie
