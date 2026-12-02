#include <QApplication>
#include <QListWidget>
#include <QTableWidget>
#include <QTreeWidget>

#include <cstdio>
#include <string>

#include "core/board.h"
#include "core/game_tree.h"
#include "engine/analysis.h"
#include "ui/candidate_list.h"
#include "ui/engine_parameters_dialog.h"
#include "ui/move_list.h"
#include "ui/settings_dialog.h"
#include "ui/lang.h"
#include "ui/variation_tree.h"
#include "ui/winrate_graph.h"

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

  lizzie::GameTree tree(19, 19);
  tree.play(3, 3, lizzie::Stone::Black);
  tree.play(15, 15, lizzie::Stone::White);
  tree.play(15, 3, lizzie::Stone::Black);

  lizzie::Board board(19, 19);
  board.place(3, 3, lizzie::Stone::Black);
  board.place(15, 15, lizzie::Stone::White);
  board.place(15, 3, lizzie::Stone::Black);
  lizzie::ui::MoveListWidget moveList;
  moveList.setBoard(&board);
  moveList.setTree(&tree);
  moveList.refresh();
  auto* list = moveList.findChild<QListWidget*>();
  check(list != nullptr, "move list widget present");
  if (list) {
    check(list->count() == 3, "move list has three rows");
    check(list->item(0) != nullptr && list->item(0)->text().contains(QStringLiteral("D16")),
          "first move text");
    check(list->item(2) != nullptr && list->item(2)->text().contains(QStringLiteral("Q16")),
          "third move text");
  }

  lizzie::ui::VariationTreeWidget variations;
  variations.setTree(&tree);
  variations.refresh();
  auto* treeView = variations.findChild<QTreeWidget*>();
  check(treeView != nullptr, "variation tree present");
  if (treeView) check(treeView->topLevelItemCount() >= 1, "variation tree has root");

  lizzie::ui::CandidateList candidates;
  lizzie::AnalysisInfo info;
  for (const char* move : {"Q16", "D4", "K10"}) {
    lizzie::MoveInfo candidate;
    candidate.move = QString::fromLatin1(move);
    candidate.winrate = 0.6;
    candidate.visits = 100;
    candidate.pv = {candidate.move};
    info.moves.push_back(candidate);
  }
  candidates.setAnalysis(info);
  auto* table = candidates.findChild<QTableWidget*>();
  check(table != nullptr, "candidate table present");
  if (table) {
    check(table->rowCount() == 3, "candidate rows");
    check(table->item(0, 0) != nullptr &&
              table->item(0, 0)->text() == QStringLiteral("Q16"),
          "candidate first move");
    check(table->item(1, 4) != nullptr &&
              table->item(1, 4)->text().contains(QStringLiteral("D4")),
          "candidate pv text");
  }
  candidates.clear();
  if (table) check(table->rowCount() == 0, "candidate rows cleared");

  lizzie::ui::WinrateGraph graph;
  graph.setWinrate(1, 55.0);
  graph.setWinrate(2, 60.0);
  check(graph.series().size() == 3, "winrate series grows");
  check(graph.series()[1] == 55.0 && graph.series()[2] == 60.0, "winrate values");
  graph.clear();
  check(graph.series().empty(), "winrate cleared");

  lizzie::ui::SettingsDialog::Values settings;
  settings.suggestionLimit = 4;
  settings.rankMoves = 12;
  settings.fontScalePercent = 120;
  settings.candidateDelaySeconds = 1.5;
  settings.coordinateStyle = 2;
  settings.winrateThreshold = 12.5;
  settings.scoreThreshold = 2.5;
  settings.replayIntervalMs = 800;
  settings.graphLine = 2;
  settings.showPvVisits = true;
  settings.pvVisitsMin = 300;
  settings.graphHoverInfo = false;
  settings.removeDeadInPv = true;
  settings.pvHoverFreeze = true;
  settings.backgroundBlur = 8;
  settings.gomoku = true;
  lizzie::ui::SettingsDialog settingsDialog(settings);
  check(settingsDialog.values().suggestionLimit == 4, "settings round trip");
  check(settingsDialog.values().rankMoves == 12, "settings rank range");
  check(settingsDialog.values().candidateDelaySeconds == 1.5, "settings candidate delay");
  check(settingsDialog.values().coordinateStyle == 2, "settings coordinate style");
  check(settingsDialog.values().winrateThreshold == 12.5, "settings winrate threshold");
  check(settingsDialog.values().scoreThreshold == 2.5, "settings score threshold");
  check(settingsDialog.values().replayIntervalMs == 800, "settings replay interval");
  check(settingsDialog.values().graphLine == 2, "settings graph line");
  check(settingsDialog.values().showPvVisits, "settings show PV visits");
  check(settingsDialog.values().pvVisitsMin == 300, "settings PV visits minimum");
  check(!settingsDialog.values().graphHoverInfo, "settings graph hover info");
  check(settingsDialog.values().removeDeadInPv, "settings remove dead stones");
  check(settingsDialog.values().pvHoverFreeze, "settings PV hover freeze");
  check(settingsDialog.values().backgroundBlur == 8, "settings background blur");
  check(settingsDialog.values().gomoku, "settings gomoku mode");

  lizzie::ui::EngineParametersDialog::Values parameters;
  parameters.maxVisits = 500;
  parameters.pondering = false;
  lizzie::ui::EngineParametersDialog parametersDialog(parameters);
  check(parametersDialog.values().maxVisits == 500, "engine parameters round trip");
  check(!parametersDialog.values().pondering, "engine parameters pondering");

  variations.refresh();
  lizzie::ui::Lang::instance().localize(&variations);
  if (treeView && treeView->topLevelItemCount() >= 1) {
    check(treeView->topLevelItem(0)->text(0) == QString::fromUtf8("根节点"),
          "variation tree root translated");
  }

  lizzie::ui::CandidateList orderedCandidates;
  orderedCandidates.setColumnOrder({4, 0, 1, 2, 3});
  if (auto* table = orderedCandidates.findChild<QTableWidget*>()) {
    check(table->horizontalHeaderItem(0) &&
              table->horizontalHeaderItem(0)->text() == QStringLiteral("PV"),
          "candidate column order applied");
  } else {
    check(false, "candidate table present for order check");
  }

  lizzie::ui::CandidateList candidateTable;
  lizzie::ui::Lang::instance().localize(&candidateTable);
  if (auto* table = candidateTable.findChild<QTableWidget*>()) {
    check(table->columnCount() >= 2 && table->horizontalHeaderItem(0) &&
              table->horizontalHeaderItem(0)->text() == QString::fromUtf8("手"),
          "table headers are translated");
  } else {
    check(false, "candidate table present for header check");
  }

  std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
  return failures == 0 ? 0 : 1;
}
