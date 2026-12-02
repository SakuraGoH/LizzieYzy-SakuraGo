# Completion report

This document records how the C++ port of LizzieYzy-SakuraGo was verified. It is a
snapshot for the current release (0.5.11, December 2026).

## Deliverable

- `cpp/` — CMake project (C++20, Qt 6 Widgets) building `lizzie_qt.exe`.
- `dist/LizzieYzyCpp/` and `dist/LizzieYzyCpp-<date>.zip` — deployable build with
  Qt runtime, plugin, assets, sound and `config.txt` (produced by
  `cpp/scripts/package.ps1 -Zip`).
- The packaged exe runs next to the existing Java `config.txt`/`assets`/`sound`; see
  `cpp/scripts/verify_dropin.ps1`.

## Build

```
cmake -S cpp -B cpp/build -G "Visual Studio 18 2026" -A x64 ^
      -DLIZZIE_WITH_QT=ON -DCMAKE_PREFIX_PATH=D:/Qt/6.8.0/msvc2022_64
cmake --build cpp/build --config Release
```

The build has been repeated in every porting round; the current tree compiles
without errors and produces `Release/lizzie_qt.exe`.

## Automated tests

`cpp/scripts/test.ps1` runs twenty suites:

| Suite | Area |
| --- | --- |
| lizzie_rules_test, game_tree_test | rules, ko, capture, tree navigation |
| sgf_tree_test, gib_test | SGF parse/write, variations, comments, GIB import |
| coordinate_test | GTP coordinates, SGF points, star points |
| feidao_test, feidao_demo | feidao state machine and forced-move demo |
| handicap_test | handicap placement and comp colours |
| analysis_test | ownership/PV parsing |
| theme_test | theme.txt + image assets |
| tsumego_progress_test | tsumego progress store |
| readboard_test | readboard socket protocol |
| gtp_engine_test, leelaz_test | GTP transport and engine wrapper |
| config_test, config_java_test | config parsing, compatibility with the deployed Java config |
| ui_teardown_test, ui_fox_test, ui_engine_test, ui_dialog_shots, ui_panels_test, ui_smoke_test | main window, dialogs, engine flows, Fox path, dialog rendering, 55 smoke assertions |

All suites pass. `ui_smoke_test` also exercises the SMOKE flag (renders
`smoke.png` and an HTML report). `ui_dialog_shots` renders every dialog in Chinese and,
with `--english`, in English; `game_tree_test` adds a 300-move navigation case.

## Real-engine checks

Verified against KataGo 1.18.2+feidao (OpenVINO build):

- analysis with ownership (`engine_analyze`), options/time/rules/params
  (`engine_options`), command round trips (`engine_command`);
- play against the engine in the UI (`ui_real_engine_demo`), feidao game drive
  (`feidao_engine_demo`);
- batch analysis of the main line plus an all-branches phase (`batch_engine_demo`,
  1200/800 ms per move: eight positions, 8/8 analysed, seven winrates stored);
- analysis and a genmove reply in the UI (`ui_real_engine_demo`, 54 candidates then a
  move), Fox bridge (`ui_fox_test`) and readboard sync (`readboard_test`);
- two-engine match up to four moves (`match_engine_demo`).

## Deployment check

`cpp/scripts/verify_dropin.ps1` copies the packaged build to a temporary directory,
places the deployed Java `config.txt` next to the exe and runs `--smoke`:

```
config: ok=1 engines=10 path=.../config.txt
sound: available=1 dir=.../sound
theme: font='Lizzie Default' ...
smoke saved=1 -> .../smoke.png
[PASS] drop-in replacement works with the Java config (10 engines)
```

## Feature parity

`cpp/PARITY.md` maps each Java area to its C++ counterpart:

- core (board, rules, scoring, time, handicap, feidao), SGF/GIB, markup, clock;
- engines: GTP transport, Leelaz/KataGo, analysis, match, PK, Fox, readboard,
  batch analysis;
- UI: renderer (stones, candidates, ownership heatmap, PV replay/visits/dead-stone
  extraction, marks, drawing, player names, background blur, horizontal/vertical
  flip), main window (menus, docks, shortcuts, layout persistence with an off-screen
  guard), candidate/move lists with configurable columns, variation tree (comment
  colours, branch numbering), winrate graph (winrate/score, hover), sub-boards and
  the tabbed dialogs (engines, match, PK, parameters, Fox, console, settings, theme,
  board editor, batch analysis, tsumego, readboard, independent board, system
  information);
- flow: flash analysis (whole game/current branch/all branches + settings), gomoku
  mode, time-control systems (byo-yomi, Fischer, absolute), free handicap and fast
  engine switching;
- import/export: SGF (normal, pure main line, pure branch), GIB, clipboard, HTML
  report, board/winrate images, CSV.

Remaining differences are documented at the bottom of `PARITY.md`:

- the online contribution server, distributed-training client and the Fox/public
  kifu search depend on the author's services; the local equivalents are the
  report/image/CSV exports and local SGF files;
- the multi-board engine game count and the slow-shutdown option belong to
  workflows this port implements differently or not at all (independent boards,
  no online contribution).

These do not remove any local workflow of the Java application.
