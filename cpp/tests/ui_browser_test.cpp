#include <QApplication>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QTemporaryDir>

#include <cstdio>
#include <string>

#include "ui/game_browser_dialog.h"
#include "ui/lang.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}
}  // namespace

int main(int argc, char** argv) {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  QApplication app(argc, argv);

  QTemporaryDir tempDir;
  QString root = tempDir.path();
  if (root.isEmpty() || !tempDir.isValid()) {
    root = QDir::current().filePath(QStringLiteral("browser_test_%1").arg(QCoreApplication::applicationPid()));
    QDir().mkpath(root);
  }
  const QDir dir(root);
  QFile first(dir.filePath(QStringLiteral("alice_bob.sgf")));
  first.open(QIODevice::WriteOnly);
  first.write("(;GM[1]SZ[9]KM[6.5]PB[Alice]PW[Bob]RE[B+R];B[ee];W[cc])");
  first.close();
  QFile second(dir.filePath(QStringLiteral("quick.sgf")));
  second.open(QIODevice::WriteOnly);
  second.write("(;GM[1]SZ[19];B[pd])");
  second.close();

  lizzie::ui::GameBrowserDialog dialog(root);
  lizzie::ui::Lang::instance().localize(&dialog);
  check(dialog.windowTitle() == QString::fromUtf8("浏览棋谱"), "dialog title localised");
  auto* list = dialog.findChild<QListWidget*>();
  check(list != nullptr, "record list present");
  check(list && list->count() == 2, "two records listed");

  if (list) {
    list->setCurrentRow(0);
  }
  QString preview;
  for (QLabel* label : dialog.findChildren<QLabel*>()) {
    if (label->text().contains(QStringLiteral("Black:"))) preview = label->text();
  }
  check(preview.contains(QStringLiteral("Alice")), "preview shows the black player");
  check(preview.contains(QStringLiteral("Bob")), "preview shows the white player");
  check(preview.contains(QStringLiteral("Moves: 2")), "preview shows the move count");
  check(preview.contains(QStringLiteral("Result: B+R")), "preview shows the result");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}