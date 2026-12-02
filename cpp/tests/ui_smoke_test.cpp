#include <QApplication>
#include <QDir>
#include <QTemporaryDir>
#include <QShortcut>
#include <QFile>
#include <QFileInfo>
#include <QToolBar>

#include <cstdio>
#include <string>

#include "core/board.h"
#include "ui/lang.h"
#include "ui/main_window.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what.c_str());
  if (!ok) ++failures;
}
}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);

  lizzie::ui::MainWindow window;
  window.playForTest(3, 3, lizzie::Stone::Black);
  window.playForTest(15, 15, lizzie::Stone::White);
  window.playForTest(15, 3, lizzie::Stone::Black);
  window.playForTest(3, 15, lizzie::Stone::White);

  check(window.board()->at(3, 3) == lizzie::Stone::Black, "first stone placed");
  check(window.board()->at(15, 15) == lizzie::Stone::White, "second stone placed");
  check(window.board()->moveNumber() == 4, "four moves recorded");

  {
    bool foundLastMoveAction = false;
    for (QAction* action : window.findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Show last move")) {
        foundLastMoveAction = action->text() == QString::fromUtf8("显示最后一手") &&
                              action->isCheckable();
        break;
      }
    }
    check(foundLastMoveAction, "show last move action localised");

    bool foundCoordsAction = false;
    for (QAction* action : window.findChildren<QAction*>()) {
      if (action->property("_lizzie_en").toString() == QStringLiteral("Show coordinates")) {
        foundCoordsAction = action->text() == QString::fromUtf8("显示坐标") &&
                            action->isCheckable();
        break;
      }
    }
    check(foundCoordsAction, "show coordinates action localised");


  }

  if (auto* toolbar = window.findChild<QToolBar*>()) {
    bool localisedTip = false;
    for (QAction* action : toolbar->actions()) {
      for (const QChar ch : action->toolTip()) {
        if (ch.unicode() >= 0x4E00 && ch.unicode() <= 0x9FFF) {
          localisedTip = true;
          break;
        }
      }
      if (localisedTip) break;
    }
    check(localisedTip, "toolbar tooltips localised");
  }

  window.undoForTest();
  check(window.board()->moveNumber() == 3, "undo removes a move");
  window.forwardForTest();
  check(window.board()->moveNumber() == 4, "forward restores the move");

  window.undoForTest();
  window.playForTest(9, 9, lizzie::Stone::White);
  check(window.board()->moveNumber() == 4, "variation adds a fourth move");
  check(window.board()->at(9, 9) == lizzie::Stone::White, "variation stone on the board");
  check(window.board()->at(3, 15) == lizzie::Stone::Empty, "old continuation replaced");

  QTemporaryDir autosaveDir;
  window.setAutoSaveForTest(true, autosaveDir.path());
  window.passForTest();
  window.passForTest();
  const QString result = window.resultForTest();
  check(result.startsWith(QStringLiteral("B+")) || result.startsWith(QStringLiteral("W+")),
        "game end result computed");
  const QString autosavePath = window.autoSaveForTest();
  check(!autosavePath.isEmpty() && QFileInfo::exists(autosavePath), "auto-save file written");
  QFile autosaveFile(autosavePath);
  if (autosaveFile.open(QIODevice::ReadOnly)) {
    check(autosaveFile.readAll().contains("RE["), "auto-save contains the result");
  } else {
    check(false, "auto-save readable");
  }

  check(window.pasteForTest(QStringLiteral("(;GM[1]SZ[9];B[ee];W[cc])")), "pasted SGF applied");
  check(window.board()->at(4, 4) == lizzie::Stone::Black, "pasted move on the board");
  check(window.board()->moveNumber() == 2, "pasted record has two moves");

  const QString sgf = window.currentSgfForTest();
  check(sgf.startsWith(QStringLiteral("(;")) && sgf.contains(QStringLiteral("B[ee]")),
        "sgf text generated");
  check(window.pasteForTest(sgf), "round trip paste");
  check(window.board()->moveNumber() == 2, "round trip moves");
  const QString pure = window.pureSgfForTest();
  check(pure.contains("B[ee]") && !pure.contains("C["), "pure SGF keeps moves without comments");
  check(window.pureBranchForTest() == pure, "branch pure SGF matches the main line at the end");

  const QString report = QDir::current().filePath(QStringLiteral("ui_smoke_report.html"));
  const bool exported = window.exportReportTo(report);
  check(exported, "report exported");
  check(QFileInfo(report).size() > 1000, "report is not empty");

  QFile file(report);
  if (file.open(QIODevice::ReadOnly)) {
    const QByteArray content = file.readAll();
    check(content.contains("B E5") || content.contains("W C7"), "report contains moves");
    check(content.contains("base64"), "board image embedded");
  } else {
    check(false, "report readable");
  }

  window.flattenForTest();
  check(window.board()->moveNumber() == 2, "flatten keeps the position");
  window.undoForTest();
  check(window.board()->moveNumber() == 2, "flatten clears the history");

  window.setHandicapPositionForTest(2);
  check(window.board()->at(3, 15) == lizzie::Stone::Black, "handicap stone lower-left");
  check(window.board()->at(15, 3) == lizzie::Stone::Black, "handicap stone upper-right");
  check(window.board()->blacksTurn() == false, "white to play in a handicap game");
  check(window.board()->moveNumber() == 0, "handicap stones are not moves");

  window.setHandicapPositionForTest(3);
  const QString handicapSgf = window.currentSgfForTest();
  check(handicapSgf.contains("AB["), "handicap position written to SGF");
  check(window.pasteForTest(handicapSgf), "handicap SGF can be reloaded");
  check(window.board()->at(3, 15) == lizzie::Stone::Black &&
            window.board()->blacksTurn() == false,
        "handicap stones restored from SGF");

  window.startFeidaoForTest(0);
  check(window.feidaoRunningForTest(), "feidao mode started");
  check(window.board()->width() == 11, "feidao uses an 11x11 board");
  check(window.feidaoStatusForTest().contains("B 3 / W 3"), "feidao status shows the items");
  window.setFakeAnalysisForTest();
  const QString summary = window.analysisSummaryForTest();
  check(summary.contains("Q16") && summary.contains("#1"), "analysis summary text");

  const QString variationSgf =
      QStringLiteral("(;GM[1]SZ[19]PB[A]PW[B];B[pd](;W[dp];B[pq])(;W[dd]C[alt]))");
  check(window.pasteForTest(variationSgf), "variation record loaded");
  const QString roundTrip = window.currentSgfForTest();
  check(roundTrip.contains(QStringLiteral("W[dd]")) &&
            roundTrip.contains(QStringLiteral("C[alt]")),
        "variations and comments survive a round trip");

  QTemporaryDir gibTemp;
  QString gibRoot = gibTemp.path();
  if (gibRoot.isEmpty() || !gibTemp.isValid()) {
    gibRoot = QDir::current().filePath(QStringLiteral("smoke_gib_%1").arg(QCoreApplication::applicationPid()));
    QDir().mkpath(gibRoot);
  }
  const QString gibPath = QDir(gibRoot).filePath(QStringLiteral("record.gib"));
  QFile gibFile(gibPath);
  if (gibFile.open(QIODevice::WriteOnly)) {
    gibFile.write("\\[GAMEINFOMAIN=GONGJE:65,0,0]\r\n"
                  "\\[GAMEBLACKNAME=Lee Sedol]\r\n"
                  "\\[GAMEWHITENAME=AlphaGo]\r\n"
                  "INI 19 0 2\r\n"
                  "STO 0 0 1 3 3\r\n"
                  "STO 0 0 2 15 15\r\n"
                  "SKI\r\n");
    gibFile.close();
  }
  check(window.openGibForTest(gibPath), "GIB record opens");
  check(window.board()->moveNumber() == 5, "GIB moves applied");
  check(window.board()->at(3, 3) == lizzie::Stone::Black, "GIB stones on the board");

  const int tryRecordBefore = window.recordMoveNumberForTest();
  window.setTryPlayForTest(true);
  window.playForTest(9, 9, lizzie::Stone::Black);
  check(window.board()->at(9, 9) == lizzie::Stone::Black, "try-play places a stone");
  check(window.recordMoveNumberForTest() == tryRecordBefore,
        "try-play does not change the record");
  window.setTryPlayForTest(false);
  check(window.board()->at(9, 9) == lizzie::Stone::Empty,
        "leaving try-play restores the position");
  check(window.menuFileTextForTest() == QString::fromUtf8("文件(&F)"),
        "menu bar defaults to Chinese");
  bool hasEnd = false;
  bool hasSpace = false;
  bool hasOne = false;
  bool hasAltW = false;
  bool hasJ = false;
  bool hasG = false;
  bool hasAltZ = false;
  bool hasEnter = false;
  bool hasR = false;
  bool hasCtrlT = false;
  bool hasAltT = false;
  bool hasCtrlB = false;
  bool hasSlash = false;
  bool hasCtrlW = false;
  bool hasQ = false;
  bool hasFileShortcuts = false;
  bool fileO = false, fileSave = false, fileCopy = false, filePaste = false, fileImage = false;
  bool fileSubSave = false, fileSubCopy = false;
  bool hasAltM = false;
  bool hasFlipH = false;
  bool hasFlipV = false;
  for (QShortcut* shortcut : window.findChildren<QShortcut*>()) {
    if (shortcut->key() == QKeySequence(Qt::Key_End)) hasEnd = true;
    if (shortcut->key() == QKeySequence(Qt::Key_Space)) hasSpace = true;
    if (shortcut->key() == QKeySequence(Qt::Key_1)) hasOne = true;
    if (shortcut->key() == QKeySequence(Qt::ALT | Qt::Key_W)) hasAltW = true;
    if (shortcut->key() == QKeySequence(Qt::Key_J)) hasJ = true;
    if (shortcut->key() == QKeySequence(Qt::Key_G)) hasG = true;
    if (shortcut->key() == QKeySequence(Qt::ALT | Qt::Key_Z)) hasAltZ = true;
    if (shortcut->key() == QKeySequence(Qt::Key_Return)) hasEnter = true;
    if (shortcut->key() == QKeySequence(Qt::Key_R)) hasR = true;
    if (shortcut->key() == QKeySequence(Qt::CTRL | Qt::Key_T)) hasCtrlT = true;
    if (shortcut->key() == QKeySequence(Qt::ALT | Qt::Key_T)) hasAltT = true;
    if (shortcut->key() == QKeySequence(Qt::CTRL | Qt::Key_B)) hasCtrlB = true;
    if (shortcut->key() == QKeySequence(Qt::Key_Slash)) hasSlash = true;
    if (shortcut->key() == QKeySequence(Qt::CTRL | Qt::Key_W)) hasCtrlW = true;
    if (shortcut->key() == QKeySequence(Qt::Key_Q)) hasQ = true;
    if (shortcut->key() == QKeySequence(Qt::Key_O)) fileO = true;
    if (shortcut->key() == QKeySequence(Qt::CTRL | Qt::Key_S)) fileSave = true;
    if (shortcut->key() == QKeySequence(Qt::CTRL | Qt::Key_C)) fileCopy = true;
    if (shortcut->key() == QKeySequence(Qt::CTRL | Qt::Key_V)) filePaste = true;
    if (shortcut->key() == QKeySequence(Qt::ALT | Qt::Key_S)) fileImage = true;
    if (shortcut->key() == QKeySequence(Qt::SHIFT | Qt::Key_S)) fileSubSave = true;
    if (shortcut->key() == QKeySequence(Qt::ALT | Qt::Key_C)) fileSubCopy = true;
    if (shortcut->key() == QKeySequence(Qt::ALT | Qt::Key_M)) hasAltM = true;
    if (shortcut->key() == QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Up)) hasFlipH = true;
    if (shortcut->key() == QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Down)) hasFlipV = true;
  }
  hasFileShortcuts = fileO && fileSave && fileCopy && filePaste && fileImage && fileSubSave &&
                     fileSubCopy;
  check(hasEnd && hasSpace && hasOne && hasAltW && hasJ && hasG && hasAltZ && hasEnter && hasR && hasCtrlT && hasAltT && hasCtrlB && hasSlash && hasCtrlW && hasAltM && hasFlipH && hasFlipV && hasQ && hasFileShortcuts,
        "original keyboard shortcuts installed");
  check(lizzie::ui::Lang::instance().t(QStringLiteral("Settings")) == QString::fromUtf8("设置"),
        "dialog strings are translated");
  check(lizzie::ui::Lang::instance().t(QStringLiteral("auto play running")) ==
            QString::fromUtf8("自动对弈进行中"),
        "status messages are translated");
  check(lizzie::ui::Lang::instance().t(QStringLiteral("%1 problems, %2 solved")) ==
            QString::fromUtf8("%1 道题，已解 %2 道"),
        "template messages with placeholders are translated");
  lizzie::ui::Lang::applyQtTranslations();
  const QString okText = QCoreApplication::translate("QPlatformTheme", "OK");
  std::printf("OK text: %s\n", qPrintable(okText));
  check(okText != QStringLiteral("OK"), "Qt standard buttons translated");
  window.setLanguageForTest(QStringLiteral("en"));
  check(window.menuFileTextForTest() == QStringLiteral("&File"),
        "language can be switched to English");
  window.setLanguageForTest(QStringLiteral("zh"));

  check(window.menuFileTextForTest() == QString::fromUtf8("文件(&F)"),
        "language can be switched back to Chinese");

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}