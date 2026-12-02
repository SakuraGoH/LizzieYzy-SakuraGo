# Completion report

This document records how the C++ port of LizzieYzy-SakuraGo was verified. It is a
snapshot for the current release (0.5.2, December 2026).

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

`cpp/scripts/test.ps1` runs twenty-two suites:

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
| ui_teardown_test, ui_fox_test, ui_engine_test, ui_browser_test, ui_workspace_test, ui_panels_test, ui_smoke_test | main window, dialogs, engine flows, Fox path, record browser, tabbed workspace, 45 smoke assertions |

All suites pass. `ui_smoke_test` also exercises the SMOKE flag (renders
`smoke.png` and an HTML report).

## Real-engine checks

Verified against KataGo 1.18.2+feidao (OpenVINO build):

- analysis with ownership (`engine_analyze`), options/time/rules/params
  (`engine_options`), command round trips (`engine_command`);
- play against the engine in the UI (`ui_real_engine_demo`), feidao game drive
  (`feidao_engine_demo`);
- batch analysis of seven positions (`batch_engine_demo`, 400 ms/move with the
  extension logic);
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
- UI: renderer (stones, candidates, ownership heatmap, PV, marks, drawing,
  player names), main window (menus, docks, shortcuts, layout persistence),
  candidate/move lists, variation tree, winrate graph, sub-boards and the tabbed
  workspace, dialogs (engines, match, PK, parameters, Fox, console, settings,
  theme, board editor, batch analysis, tsumego, readboard, independent board,
  record browser, system information);
- import/export: SGF (normal, pure main line, pure branch), GIB, clipboard, HTML
  report, board/winrate images, CSV.

Remaining differences are documented at the bottom of `PARITY.md`:

- the online contribution server and the distributed-training client are external
  services; the local equivalents are the report/image/CSV exports;
- a few purely decorative board effects are simplified.

These do not remove any local workflow of the Java application.
