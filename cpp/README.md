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

## Packaging

```powershell
pwsh cpp/scripts/package.ps1
```

Produces `dist/LizzieYzyCpp/` with `lizzie.exe`, the deployed Qt DLLs, the
theme/assets, a `config.txt` (existing or template) and a `save/` folder.

## Feature status

Implemented: board rendering from the existing images, coordinates/star points,
last-move marker, candidate overlay with winrates, variation tree (promote /
delete / comment), markups written to SGF (TR/SQ/MA/CR), SGF and GIB load/save,
recent files, drag & drop and command-line open, engine analysis with winrate
graph and per-move winrate history, engine move, engine vs engine matches, engine
PK batches, Fox AI protocol server, time settings + clock with `time_left`,
themes (theme.txt + live theme settings), floating board, zoom, sound effects,
splash screen, batch analysis over the main line or the current branch.

Still to port: tsumego/capture helpers, readboard (board photo recognition),
ZenEstimate integration, remaining specialised dialogs from the Java UI.
