#include "core/gib.h"

#include <array>
#include <cstdlib>
#include <sstream>

namespace lizzie {

namespace {

const std::array<std::pair<int, int>, 9> kHandicapPlacement = {
    std::make_pair(3, 15), std::make_pair(15, 3), std::make_pair(15, 15),
    std::make_pair(3, 3),  std::make_pair(3, 9),  std::make_pair(15, 9),
    std::make_pair(9, 3),  std::make_pair(9, 15), std::make_pair(9, 9)};

std::vector<std::string> splitSpaces(const std::string& line) {
  std::vector<std::string> fields;
  std::istringstream stream(line);
  std::string field;
  while (stream >> field) fields.push_back(field);
  return fields;
}

std::string valueAfterKey(const std::string& line, const std::string& key) {
  const std::size_t pos = line.find(key);
  if (pos == std::string::npos) return {};
  std::size_t start = pos + key.size();
  if (start < line.size() && line[start] == '=') ++start;
  std::size_t end = line.find(']', start);
  if (end == std::string::npos) end = line.size();
  return line.substr(start, end - start);
}

}  // namespace

GibGame parseGib(const std::string& text) {
  GibGame game;
  std::istringstream stream(text);
  std::string line;
  while (std::getline(stream, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();

    if (line.find("GAMEINFOMAIN=") != std::string::npos) {
      const std::size_t gongje = line.find("GONGJE:");
      if (gongje != std::string::npos) {
        const std::size_t start = gongje + 7;
        const std::size_t end = line.find(',', start);
        if (end != std::string::npos) {
          game.komi = std::atoi(line.substr(start, end - start).c_str()) / 10.0;
        }
      }
    }
    if (line.find("GAMEBLACKNAME") != std::string::npos) {
      game.blackPlayer = valueAfterKey(line, "GAMEBLACKNAME");
    }
    if (line.find("GAMEWHITENAME") != std::string::npos) {
      game.whitePlayer = valueAfterKey(line, "GAMEWHITENAME");
    }
    if (line.rfind("INI", 0) == 0) {
      const std::vector<std::string> fields = splitSpaces(line);
      if (fields.size() > 3) {
        game.handicap = std::atoi(fields[3].c_str());
        if (game.handicap >= 2) {
          const int place = game.handicap > 9 ? 9 : game.handicap;
          int remaining = place;
          if (place == 5 || place == 7) {
            SgfMove center;
            center.color = Stone::Black;
            center.x = 9;
            center.y = 9;
            game.moves.push_back(center);
            --remaining;
          }
          for (int i = 0; i < remaining; ++i) {
            SgfMove stone;
            stone.color = Stone::Black;
            stone.x = kHandicapPlacement[static_cast<std::size_t>(i)].first;
            stone.y = kHandicapPlacement[static_cast<std::size_t>(i)].second;
            game.moves.push_back(stone);
          }
        }
      }
    }
    if (line.rfind("STO", 0) == 0) {
      const std::vector<std::string> fields = splitSpaces(line);
      if (fields.size() > 5) {
        SgfMove move;
        move.color = fields[3] == "1" ? Stone::Black : Stone::White;
        move.x = std::atoi(fields[4].c_str());
        move.y = std::atoi(fields[5].c_str());
        game.moves.push_back(move);
      }
    }
    if (line.rfind("SKI", 0) == 0) {
      SgfMove move;
      move.pass = true;
      move.color =
          game.moves.empty() || game.moves.back().color == Stone::White ? Stone::Black : Stone::White;
      game.moves.push_back(move);
    }
  }
  return game;
}

}  // namespace lizzie
