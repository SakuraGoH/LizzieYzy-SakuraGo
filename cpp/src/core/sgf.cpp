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


namespace {

std::string escapeValue(const std::string& value) {
  std::string out;
  for (const char c : value) {
    if (c == '\\' || c == ']') out.push_back('\\');
    out.push_back(c);
  }
  return out;
}

class TreeParser {
 public:
  explicit TreeParser(const std::string& text) : text_(text) {}

  SgfTree parse() {
    SgfTree tree;
    skip();
    if (peek() != '(') return tree;
    const std::vector<SgfTreeNode> nodes = parseGameTree(tree);
    if (!nodes.empty()) tree.children.push_back(nodes.front());
    return tree;
  }

 private:
  void skip() {
    while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_]))) ++pos_;
  }
  char peek() { return pos_ < text_.size() ? text_[pos_] : '\0'; }
  void expect(char c) {
    skip();
    if (peek() == c) ++pos_;
  }

  std::string parseValue() {
    std::string value;
    skip();
    if (peek() != '[') return value;
    ++pos_;
    while (pos_ < text_.size()) {
      const char c = text_[pos_++];
      if (c == '\\' && pos_ < text_.size()) {
        value.push_back(text_[pos_++]);
        continue;
      }
      if (c == ']') break;
      value.push_back(c);
    }
    return value;
  }

  void applyProperty(const std::string& ident, const std::string& value, SgfTreeNode& node,
                     SgfTree& tree) {
    if (ident == "B" || ident == "W") {
      node.color = ident == "B" ? Stone::Black : Stone::White;
      if (value.empty() || value == "tt") {
        node.pass = true;
      } else {
        node.x = value[0] - 'a';
        node.y = value[1] - 'a';
      }
    } else if (ident == "TR" || ident == "SQ" || ident == "MA" || ident == "CR") {
      if (value.size() >= 2) {
        const int x = value[0] - 'a';
        const int y = value[1] - 'a';
        Markup markup = Markup::Triangle;
        if (ident == "SQ") {
          markup = Markup::Square;
        } else if (ident == "MA") {
          markup = Markup::Cross;
        } else if (ident == "CR") {
          markup = Markup::Circle;
        }
        node.markups[{x, y}] = markup;
      }
    } else if (ident == "C") {
      node.comment = value;
      if (node.color == Stone::Empty && tree.comment.empty()) tree.comment = value;
    } else if (ident == "SZ") {
      const std::size_t colon = value.find(':');
      tree.size = std::atoi(value.substr(0, colon).c_str());
      if (tree.size < 2) tree.size = 19;
    } else if (ident == "AB") {
      if (value.size() >= 2) {
        const int x = value[0] - 'a';
        const int y = value[1] - 'a';
        if (x >= 0 && y >= 0) tree.setupBlack.push_back({x, y});
      }
    } else if (ident == "KM") {
      tree.komi = std::atof(value.c_str());
    } else if (ident == "PB") {
      tree.playerBlack = value;
    } else if (ident == "PW") {
      tree.playerWhite = value;
    } else if (ident == "DT") {
      tree.date = value;
    } else if (ident == "EV") {
      tree.event = value;
    } else if (ident == "RE") {
      tree.result = value;
    }
  }

  SgfTreeNode parseNode(SgfTree& tree) {
    SgfTreeNode node;
    if (peek() == ';') ++pos_;
    for (;;) {
      skip();
      if (!std::isupper(static_cast<unsigned char>(peek()))) break;
      std::string ident;
      while (std::isupper(static_cast<unsigned char>(peek()))) ident.push_back(text_[pos_++]);
      for (;;) {
        skip();
        if (peek() != '[') break;
        applyProperty(ident, parseValue(), node, tree);
      }
    }
    return node;
  }

  std::vector<SgfTreeNode> parseGameTree(SgfTree& tree) {
    expect('(');
    std::vector<SgfTreeNode> nodes;
    for (;;) {
      skip();
      if (peek() != ';') break;
      nodes.push_back(parseNode(tree));
    }
    for (;;) {
      skip();
      if (peek() != '(') break;
      std::vector<SgfTreeNode> sub = parseGameTree(tree);
      if (!nodes.empty()) {
        for (auto& node : sub) nodes.back().children.push_back(std::move(node));
      }
    }
    expect(')');
    if (nodes.empty()) return nodes;

    // Fold the sequence into a parent/child chain.
    for (int i = static_cast<int>(nodes.size()) - 2; i >= 0; --i) {
      std::vector<SgfTreeNode> children;
      children.push_back(std::move(nodes[static_cast<std::size_t>(i) + 1]));
      children.insert(children.end(), nodes[static_cast<std::size_t>(i)].children.begin(),
                      nodes[static_cast<std::size_t>(i)].children.end());
      nodes[static_cast<std::size_t>(i)].children = std::move(children);
    }
    std::vector<SgfTreeNode> result;
    result.push_back(std::move(nodes.front()));
    return result;
  }

  const std::string& text_;
  std::size_t pos_ = 0;
};

void writeNodeInline(std::ostream& os, const SgfTreeNode& node) {
  if (node.color == Stone::Empty && node.comment.empty() && node.children.size() == 1) {
    writeNodeInline(os, node.children.front());
    return;
  }
  os << ";";
  if (node.color != Stone::Empty) {
    os << (node.color == Stone::Black ? "B[" : "W[");
    if (!node.pass) os << static_cast<char>('a' + node.x) << static_cast<char>('a' + node.y);
    os << "]";
  }
  if (!node.comment.empty()) os << "C[" << escapeValue(node.comment) << "]";
  if (!node.markups.empty()) {
    std::string triangle;
    std::string square;
    std::string cross;
    std::string circle;
    for (const auto& [point, markup] : node.markups) {
      std::string value;
      value += static_cast<char>('a' + point.first);
      value += static_cast<char>('a' + point.second);
      const std::string item = "[" + value + "]";
      switch (markup) {
        case Markup::Triangle:
          triangle += item;
          break;
        case Markup::Square:
          square += item;
          break;
        case Markup::Cross:
          cross += item;
          break;
        case Markup::Circle:
          circle += item;
          break;
        case Markup::None:
          break;
      }
    }
    if (!triangle.empty()) os << "TR" << triangle;
    if (!square.empty()) os << "SQ" << square;
    if (!cross.empty()) os << "MA" << cross;
    if (!circle.empty()) os << "CR" << circle;
  }
  if (node.children.size() == 1) {
    writeNodeInline(os, node.children.front());
  } else {
    for (const SgfTreeNode& child : node.children) {
      os << "(";
      writeNodeInline(os, child);
      os << ")";
    }
  }
}

}  // namespace

SgfTree parseSgfTree(const std::string& text) { return TreeParser(text).parse(); }

std::string writeSgfTree(const SgfTree& tree) {
  std::ostringstream os;
  os << "(;GM[1]FF[4]CA[UTF-8]SZ[" << tree.size << "]KM[" << tree.komi << "]";
  if (!tree.playerBlack.empty()) os << "PB[" << escapeValue(tree.playerBlack) << "]";
  if (!tree.playerWhite.empty()) os << "PW[" << escapeValue(tree.playerWhite) << "]";
  if (!tree.date.empty()) os << "DT[" << escapeValue(tree.date) << "]";
  if (!tree.event.empty()) os << "EV[" << escapeValue(tree.event) << "]";
  if (!tree.result.empty()) os << "RE[" << escapeValue(tree.result) << "]";
  if (!tree.setupBlack.empty()) {
    os << "HA[" << tree.setupBlack.size() << "]AB";
    for (const auto& point : tree.setupBlack) {
      os << "[" << static_cast<char>('a' + point.first) << static_cast<char>('a' + point.second)
         << "]";
    }
  }
  if (tree.children.size() == 1) {
    writeNodeInline(os, tree.children.front());
  } else {
    for (const SgfTreeNode& child : tree.children) {
      os << "(";
      writeNodeInline(os, child);
      os << ")";
    }
  }
  os << ")";
  return os.str();
}
}  // namespace lizzie
