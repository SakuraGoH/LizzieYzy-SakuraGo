# Java → C++ parity status

Scope reference: the Java build in `src/main/java` (199 files, ~112k lines) and its
GUI (132 classes, ~82k lines). Status legend: ✅ ported, ⏳ partial, ➖ intentionally
not applicable (external service or platform specific), ❌ not ported.

## Core rules and records

| Java area | Status | C++ counterpart |
|---|---|---|
| Board / BoardData / history | ✅ | `core/board` (captures, ko, suicide, pass, moveTo, resetSize, replaceData) |
| BoardHistoryNode / variations | ✅ | `core/game_tree` (play/pass/back/forward/nextSibling/promote/removeSubtree) |
| SGF read/write, variations, comments, markups | ✅ | `core/sgf` (linear + tree, `HA`/`AB`, comments, TR/SQ/MA/CR) |
| GIB import | ✅ | `core/gib` (GONGJE, INI handicap table, STO, SKI) |
| Scoring / territory | ✅ | `core/scoring` (area/territory, result strings) |
| Rule sets | ✅ | `core/rules` (Chinese/Japanese/Korean/AGA, kata-set-rules) |
| Handicap placement | ✅ | `core/handicap` |
| Feidao items | ✅ | `core/feidao_mode` (11x11, dagger/sickle, triggers, chains) |
| Time control | ✅ | `core/time_control` (GTP time_settings, display, countdown) |

## Engine

| Java area | Status | Notes |
|---|---|---|
| Leelaz transport, GTP handshake | ✅ | `engine/gtp_engine`, `engine/leelaz` (FIFO queue) |
| Analysis parsing (winrate/pv/ownership) | ✅ | `engine/analysis` |
| Genmove, pass, resign, hint, start failures | ✅ | via `Leelaz::genmove` + UI; engine start failures show a diagnostic dialog |
| Engine match / PK / self-play | ✅ | `engine/engine_match`, `engine/engine_pk` |
| Engine parameters | ✅ | `kata-set-param` dialog |
| Batch analysis (single/multi, CSV) | ✅ | `engine/batch_analysis` + dialog |
| Flash analysis (whole game / branch / all branches) | ✅ | `MainWindow::startFlashAnalysis` via GTP batch analysis |
| GTP console | ✅ | `ui/gtp_console_dialog` |
| Ponder / auto-analysis | ✅ | Engine → Ponder toggle (persisted) starts analysis after moves; Java's extra ponder sub-modes are folded into this toggle |
| Readboard (external tool client) | ✅ | `engine/readboard_client` (protocol subset) |
| Fox Weiqi AI protocol | ✅ | `engine/fox_bridge` (FARULE/FASTATUS/FAMOVE/AFPLAY/...) |

## Interface

| Java area | Status | Notes |
|---|---|---|
| Variation preview | ✅ | hovering a candidate shows that candidate's PV (鼠标悬停显示变化图) |
| BoardRenderer | ⏳ | freehand drawing, board/stones/coords/candidates/markups/territory/heatmap/hover with ghost stone and focus ring/PV/quality marks/flip, pass marker, player names, editor drag painting, moving stones and a gradient fallback for pure stones; remaining decorations are cosmetic |
| LizzieFrame (main window) | ✅ | menus, docks, toolbars, shortcuts, drag&drop, recent files, geometry and dock layout persistence |
| FloatBoard | ✅ | `ui/float_board` |
| IndependentMainBoard (array) | ✅ | multiple modeless boards with their own engines and two-way sync, as in the original |
| MoveListFrame / VariationTree / MovenumberDialog | ✅ | move list, variation tree, go-to-move and start/end navigation |
| WinrateGraph | ✅ | series, save as image |
| Candidate list / analysis panel | ✅ | table with winrate, score, visits, PV |
| Comment / game info / node info / statistics | ✅ | comment edit, game info, current-node information and game statistics |
| Tsumego capture + browser + progress | ✅ | capture region, browser, progress JSON |
| Record browser | ✅ | folder list with SGF/GIB preview (players, komi, moves, result, event) |
| Board editor / board size | ✅ | set up position, drag painting, quick 9/11/13/19 size switch |
| Keyboard shortcuts (original commands) | ✅ | End/Home, Ctrl+Up/Down x10, Space, C, F, U, M, I, E, N, V, J, G, R, Alt+W, Alt+Z, Enter, Ctrl+T, Ctrl+B, Ctrl+W, Alt+M, Ctrl+Alt+Up/Down, O, Ctrl+S/S, Ctrl+C/V, Alt+S, Shift+C, Shift+S, Alt+C, Alt+T, Q, /, 1-9, [ ], Delete/Backspace |
| Menus: New/Open/Save/Export/Share helpers | ✅ | SGF (normal, pure main line, pure branch), GIB import, clipboard, HTML report, images, CSV |
| Theme + config | ✅ | theme.txt assets, config.txt engine list and ui keys, settings incl. auto-play delay |
| Language | ✅ | Chinese by default, English switchable from View -> Language; dictionary covers menus/actions/buttons/status/table headers, dialogs localize when shown |
| First use / about / manual / shortcuts / system info / update | ✅ | first-use dialog, About, online manual link, shortcut list, system information and Check for updates |
| Feidao UI (menu, status, engine pass) | ✅ | `Game → Feidao game` |

## Intentionally not ported

- **Contribute / EditShareFrame / BatchShareFrame / ContributeMain**: the Java build uploads to the author's server. The C++ port replaces this with local exports (HTML report, board/winrate images, clipboard SGF and text analysis summary).
- **KataGo distributed training visualization**: requires the author's external training service.
- **Platform-specific helpers** (e.g. `SilentClicker`, desktop capture): not needed by the C++ UI.

## Tests

Twenty suites (`cpp/scripts/test.ps1`): rules, game tree, SGF tree, GIB,
coordinates, feidao items, handicap, analysis parsing, theme, tsumego progress,
readboard protocol, GTP transport, Leelaz wrapper, UI panels, UI engine round
trip, Fox UI, teardown, smoke (55 assertions), plus a feidao end-to-end demo.
Real-engine runs (`engine_analyze`, `engine_options`, `ui_real_engine_demo`,
`feidao_engine_demo`) are executed manually against KataGo.

## Java GUI class coverage

The 132 Java GUI classes are either ported directly or replaced by a Qt equivalent.
The main mappings for classes that do not have a one-to-one C++ file:

| Java GUI classes | C++ equivalent | Status |
|---|---|---|
| LizzieFrame, Menu, Controller, BottomToolbar | `ui/main_window` | ✅ |
| BoardRenderer, FloatBoard(Renderer), BoardToast | `ui/board_renderer`, `ui/float_board`, status bar | ✅ |
| MoveListFrame, AnalysisPartGame, PVTable, WinrateGraph, EstimateResults | `ui/move_list`, `ui/candidate_list`, `ui/winrate_graph`, score dialog | ✅ |
| ConfigDialog2, AnalysisSettings, EngineParameter, LoadEngine, MoreEngines, ChooseMoreEngine | settings / engine manager / parameters dialogs | ✅ |
| EnginePkConfig, NewEngineGameDialog, NewGameDialog, GameInfoDialog, MovenumberDialog, Input* | game info, go-to-move and new-game dialogs | ✅ |
| CaptureTsumeGoFrame/Settings, BrowserFrame (tsumego) | tsumego dialog with capture and browser | ✅ |
| ReadBoard*, GtpConsolePane, CommandHistoryDialog | readboard and GTP console dialogs | ✅ |
| DeviceInfoDialog, FirstUseSettings, CheckVersion, Manual, EngineFailedMessage | system information, first-use, update link, online manual, engine failure dialog | ✅ |
| DrawPainting | freehand drawing (View -> Draw on board) | ✅ |
| IndependentMainBoard, IndependentSubBoard, InputIndependent* | independent modeless boards | ✅ |
| FoxDirectWindow, FoxSgfsLauncher, BrowserFrame, OnlineDialog, AnalysisFrame, AnalysisTable | batch analysis dialog, release page (online parts not applicable) | ⏳/➖ |
| Contribute*, EditShareFrame, BatchShareFrame, JIMSendTextPane, JPaintTextPane | local HTML/image/CSV exports | ➖ external server |
| AwareScaled, DemoScrollBarUI, ModifiedFlowLayout, JFont* | Qt layout/fonts/DPI handling | ✅ (toolkit replacement) |
| DoubleDocument, IntDocument, KomiDocument, Discribe, AutoPlay, GetEngineLine, Loggin | Qt widgets / `ui/game_tree` / logging | ✅ |