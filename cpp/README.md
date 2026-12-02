# LizzieYzy-SakuraGo — C++ port

C++20 + Qt 6 Widgets rewrite of the Java LizzieYzy-SakuraGo. The goal is feature
parity with the Java build while reusing the existing image assets
(`assets/newtheme`, UI icons), `theme.txt` and `config.txt`.

## Layout

```
cpp/
  src/core/     rules, history, game tree, SGF/GIB, scoring, time control
  src/engine/   GTP transport, Leelaz wrapper, analysis, engine match/PK,
                Fox protocol server, batch analysis
  src/ui/       theme, board renderer, main window, dialogs, move list,
                variation tree, winrate graph, float board, sound
  src/app/      config.txt reader/writer, entry point
  tests/        console test programs (no Qt widgets required except ui tests)
  scripts/      package.ps1 (build + windeployqt + assets + config)
  packaging/    config template shipped with a fresh distribution
```

## Build

```powershell
cmake -S cpp -B cpp/build -G "Visual Studio 18 2026" -A x64 `
  -DLIZZIE_WITH_QT=ON -DCMAKE_PREFIX_PATH="D:/Qt/6.8.0/msvc2022_64"
cmake --build cpp/build --config Release
```

Without `-DLIZZIE_WITH_QT=ON` only the framework-independent core and its tests
are built.

## Run

```powershell
cpp\build\Release\lizzie_qt.exe <theme-dir> [game.sgf]
```

The theme can be omitted when `assets/newtheme` sits next to the executable
(the packaged build does this). `config.txt` is read from the executable
directory first, then the working directory — an existing Java installation can
be reused as is.

## Tests

| target | scope |
|---|---|
| `lizzie_rules_test` | captures, ko, suicide, SGF, scoring, rules, time control |
| `game_tree_test` | variations, promote, captures, suicide, pass, paths |
| `sgf_tree_test` | variations, comments, markups, DT/EV/RE, round trip |
| `gib_test` | Tygem GIB records |
| `analysis_test` | kata-analyze parsing |
| `theme_test` | theme.txt fonts / shadows / pure colours |
| `config_test` | real config.txt parse + write-back |
| `fox_test` | Fox protocol over a real TCP socket |
| `engine_smoke` / `engine_analyze` / `engine_match_demo` / `engine_pk_test` | real KataGo integration |

## Completion report

See [COMPLETION.md](COMPLETION.md) for the verification matrix (build, twenty-two test
suites, real-engine checks and the drop-in replacement run).

## Status

Version 0.5.12 covers the daily-use feature set of the Java build (see
[CHANGELOG.md](CHANGELOG.md) and the per-area [PARITY.md](PARITY.md)). Fifteen test suites cover rules, trees, SGF/GIB,
handicap, analysis parsing, GTP/Leelaz transport, the readboard protocol, the UI
panels and an end-to-end UI run.

## Recent additions

- Multiple modeless independent boards with two-way position sync and their own
  analysis.
- Handicap games (placement, `HA`/`AB` in SGF, 0.5 komi default).
- Game info editor, automatic game end on two passes, resign.
- Move numbers, move quality marks (A-E), candidate list with scores, PV ghost
  stones, ownership heatmap and hover ownership, hints.
- Rule set selection (Chinese/Japanese/Korean/AGA) and KataGo engine parameters.
- Batch analysis CSV export, HTML report export, clipboard SGF import/export.

## Drop-in check

`cpp/scripts/verify_dropin.ps1` copies the packaged build to a temporary folder,
places the deployed Java `config.txt` next to `lizzie.exe` and runs `--smoke`,
asserting that the config (engines), theme and rendering all work.

## Command line

```
lizzie.exe [theme-directory] [record.sgf] [--smoke] [--version] [--help]
```

`--version` prints the build version, `--help` prints this usage, `--smoke` runs
the headless self-test that writes `smoke.png`.

## Test suite

```powershell
pwsh cpp/scripts/test.ps1
```

Builds in Release and runs every test (rules, game tree, SGF tree, GIB,
coordinates, feidao items, handicap placement, analysis parsing, theme, tsumego progress,
readboard protocol, GTP transport and the Leelaz wrapper against a fake engine,
the UI panels/dialogs, the Fox move path, teardown safety, the UI engine round
trip and the the feidao end-to-end demo and the headless UI smoke test). All nineteen suites
currently pass.

## Packaging

```powershell
pwsh cpp/scripts/package.ps1
```

Produces `dist/LizzieYzyCpp/` with `lizzie.exe`, the deployed Qt DLLs, the
theme/assets, a `config.txt` (existing or template) and a `save/` folder.

## Feature status

Implemented:

- Board: images from `assets`, coordinates, star points, last-move marker,
  candidate circles with winrates, markups (triangle/square/cross/circle) saved
  as SGF `TR/SQ/MA/CR`, territory/estimate overlay, zoom, floating board and an
  independent second board with its own engine.
- Records: SGF (variations, comments, markups, PB/PW/DT/EV/RE, pass) and Tygem
  GIB, open/save, recent files, drag & drop, command line, board image export
  and tsumego region capture.
- Analysis: live engine analysis with winrate graph, score lead, per-move
  winrate history and blunder markers, ownership heatmap and hover ownership,
  hints, batch analysis over the main line / current branch, multi-file batch
  analysis, GTP console, engine parameters (kata-set-param), engine match,
  engine PK, engine self-play.
- Fox: AI protocol server (FARULE/FASTATUS/FAMOVE/FASKIP/FARESULT/AFPLAY/
  AFSKIP/AFGIVEUP) with auto-play toggle and connection indicator, auto-save.
- Readboard: client for the external recognition tool (TCP line protocol) plus
  a connection dialog that loads a recognised position into the tree.
- Rules: Chinese / Japanese / Korean / AGA forwarded with kata-set-rules and used
  by the scorer; automatic game end on two passes and resign.
- Config: reads the Java `config.txt` (engines, board size, theme, feidao flags),
  writes back engines/board/theme/play-ponder, first-run assistant, settings and
  theme dialogs, time control with a countdown clock, sound effects, splash.

Still to port: dedicated tsumego problem management, readboard (board photo
recognition), ZenEstimate integration, the online/sharing dialogs and some
specialised configuration pages from the Java UI.
