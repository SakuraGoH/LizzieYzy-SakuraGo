#include <cstdio>
#include <iostream>
#include <string>

// Minimal GTP engine used by gtp_engine_test. Reads one command per line and
// answers in the order the commands arrive.
int main() {
  std::string line;
  while (std::getline(std::cin, line)) {
    if (line == "crash") {
      return 3;
    }
    if (line == "quit") {
      std::printf("=\n\n");
      std::fflush(stdout);
      break;
    }
    if (line.rfind("protocol_version", 0) == 0) {
      std::printf("= 2\n\n");
    } else if (line.rfind("name", 0) == 0) {
      std::printf("= FakeEngine\n\n");
    } else if (line.rfind("version", 0) == 0) {
      std::printf("= 1.0\n\n");
    } else if (line.rfind("genmove", 0) == 0) {
      if (!line.empty() && (line.back() == 'b' || line.back() == 'B')) {
        std::printf("= D4\n\n");
      } else {
        std::printf("= pass\n\n");
      }
    } else if (line.rfind("kata-analyze", 0) == 0 || line.rfind("lz-analyze", 0) == 0) {
      std::printf("=\n\n");
      std::printf("info move D4 visits 100 winrate 0.55 pv D4 Q16\n");
    } else {
      std::printf("=\n\n");
    }
    std::fflush(stdout);
  }
  return 0;
}
