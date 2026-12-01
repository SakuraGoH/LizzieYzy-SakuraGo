#include "core/sgf.h"

#include <cctype>
#include <cstdlib>
#include <sstream>

namespace lizzie {

namespace {

std::string decodeValue(const std::string& raw) {
  std::string out;
  for (std::size_t i = 0; i < raw.size(); ++i) {
    if (raw[i] == '\\' && i + 1 < raw.size()) {
      out.push_back(raw[++i]);
    } else {
      out.push_back(raw[i]);
    }
  }
  return out;
}

}  // namespace

SgfGame parseSgf(const std::string& text) {
  SgfGame game;
  std::string prop;
  bool inValue = false;
  std::string value;

  for (std::size_t i = 0; i < text.size(); ++i) {
    const char c = text[i];
    if (inValue) {
      if (c == '\\' && i + 1 < text.size()) {
        value.push_back(text[++i]);
        continue;
      }
      if (c == ']') {
        inValue = false;
        const std::string v = decodeValue(value);
        if (prop == "B" || prop == "W") {
          SgfMove mv;
          mv.color = (prop == "B") ? Stone::Black : Stone::White;
          if (v.size() >= 2 && std::islower(static_cast<unsigned char>(v[0])) &&
              std::islower(static_cast<unsigned char>(v[1])) && v != "tt") {
            mv.x = v[0] - 'a';
            mv.y = v[1] - 'a';
            if (mv.x >= game.size || mv.y >= game.size) {
              mv.x = -1;
              mv.y = -1;
              mv.pass = true;
            }
          } else {
            mv.pass = true;
          }
          game.moves.push_back(mv);
        } else if (prop == "SZ") {
          game.size = std::atoi(v.c_str());
          if (game.size < 2) game.size = 19;
        } else if (prop == "KM") {
          game.komi = std::atof(v.c_str());
        } else if (prop == "PB") {
          game.playerBlack = v;
        } else if (prop == "PW") {
          game.playerWhite = v;
        }
        prop.clear();
        value.clear();
        continue;
      }
      value.push_back(c);
      continue;
    }
    if (c == '[') {
      inValue = true;
      value.clear();
      continue;
    }
    if (std::isupper(static_cast<unsigned char>(c))) {
      prop.push_back(c);
    } else if (!std::isspace(static_cast<unsigned char>(c)) && c != ';' && c != '(' && c != ')') {
      // Unknown token: ignore.
    }
  }
  return game;
}

std::string writeSgf(const SgfGame& game) {
  std::ostringstream os;
  os << "(;GM[1]FF[4]CA[UTF-8]SZ[" << game.size << "]KM[" << game.komi << "]";
  if (!game.playerBlack.empty()) os << "PB[" << game.playerBlack << "]";
  if (!game.playerWhite.empty()) os << "PW[" << game.playerWhite << "]";
  for (const SgfMove& mv : game.moves) {
    os << ';' << (mv.color == Stone::Black ? 'B' : 'W') << '[';
    if (!mv.pass && mv.x >= 0 && mv.y >= 0) {
      os << static_cast<char>('a' + mv.x) << static_cast<char>('a' + mv.y);
    }
    os << ']';
  }
  os << ')';
  return os.str();
}

std::string writeSgf(const Board& board, const SgfGame& info) {
  SgfGame game = info;
  game.size = board.width();
  game.moves.clear();
  const BoardHistory& h = board.history();
  for (int i = 1; i <= h.head(); ++i) {
    const BoardData& d = h.nodeAt(i);
    SgfMove mv;
    mv.color = d.lastColor;
    if (d.hasLastMove()) {
      mv.x = d.lastX;
      mv.y = d.lastY;
      mv.pass = false;
    } else {
      mv.pass = true;
    }
    game.moves.push_back(mv);
  }
  return writeSgf(game);
}

}  // namespace lizzie
