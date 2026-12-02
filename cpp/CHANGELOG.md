# Changelog

## 0.5.12 — stability and verification

- The candidate table now lists every engine candidate (up to 200) instead of five.
- Tsumego dialog creates its problem folder and hints the accepted file types.
- Restored windows that no longer intersect the primary screen are recentred.
- Tests: Fox dialog screenshot, English dialog screenshots (--english) and a 300-move
  navigation case in game_tree_test.

## 0.5.11 — menus and file shortcuts

- File menu: open an SGF from a URL (Q), original shortcuts (O, Ctrl+S/S, Ctrl+C/V,
  Alt+S, Shift+C, Shift+S, Alt+C), sub-board screenshot/clipboard capture, and a
  dedicated pure-SGF submenu including a with-comments export.
- Help menu: Manual wording, a localised About box and a complete shortcut list.
- View menu: comment-panel toggle (Alt+T).

## 0.5.10 — display and persistence polish

- Board display: horizontal/vertical flip (Ctrl+Alt+Up/Down), last-move toggle,
  coordinate toggle (C) with persistence, three-state move quality marks, branch
  move-number options (Alt+M).
- Toolbar tooltips and the status-bar visit text are localised.
- Theme choice and theme settings (fonts, pure colours, shadows) persist; QSettings
  has a stable organisation/application identity.
- Shortcut/menu state is kept in sync for the M and F toggles.

## 0.5.9 — analysis polish

- Flash analysis: whole game (Ctrl+B), current branch and all branches, with a
  settings dialog (analysis command, visits, rules, auto exit, preload, overwrite).
- Gomoku mode (no captures, five-in-a-row win), background blur, candidate column
  order, winrate-graph hover info, dead-stone extraction, hover freeze and the
  estimate / large-graph shortcuts.
- Tests: twenty suites, ui_smoke_test at 52 assertions; batch demo verifies the
  all-branch run against KataGo.

## 0.5.8 — options and shortcuts polish

- More original shortcuts: V (try-play), J (hint cycle), G (refresh), R (variation
  replay), N/Enter (play against the engine), Alt+W/Alt+Z, [ ], Ctrl+T (comment node
  colours), 1-9 (pin a candidate's variation).
- Settings: variation replay interval, graph line (winrate/score/both), PV visits
  display, hover info on the winrate graph, dead-stone extraction, hover freeze,
  time-control systems (byo-yomi/Fischer/absolute) in both time dialogs.
- Engine: fast switching from the toolbar and free handicap in the new-game dialog.
- Tests: twenty suites, ui_smoke_test at 52 assertions.

## 0.5.7 — original shortcuts and options

- Original keyboard commands: End/Home, Ctrl+Up/Down (10 moves), Space, C, F, U, M,
  I, E, N, V (try-play), J (hint cycle), G (refresh), R (replay variation), Alt+W,
  Alt+Z, Enter, 1-9 (pin candidate), [ ] (board margin), Delete/Backspace.
- Settings gained: candidate display delay, coordinate styles, statistics thresholds,
  variation replay interval, graph line (winrate/score/both) and PV visits display.
- Removed the earlier non-original entry points (tabbed workspace, record browser,
  analysis package, game statistics, go-to menu, tile/cascade, quick board size,
  node info); Help -> Device info matches 设备信息.
- Tests: twenty suites, ui_smoke_test at 52 assertions.

## 0.5.6 — back to the original feature set

- Removed entry points that the original does not have: tabbed board workspace,
  local record browser, analysis-package export, game statistics dialog, go-to-move
  menu items, tile/cascade sub-boards, quick board-size menu and node-info dialog.
- Kept the original-only additions from the previous rounds: candidate display delay,
  coordinate styles and configurable statistics thresholds.
- Renamed Help -> System information to Device info (设备信息), matching the original.
- Tests: twenty suites, ui_smoke_test at 48 assertions.

## 0.5.5 — Chinese dialogs

- Dialogs are localised: settings, engine manager, engine parameters, first use,
  theme, board editor, engine match/PK, batch analysis, tsumego, GTP console,
  readboard and Fox direct (titles, labels, buttons, placeholders, status lines).
- Spin-box suffixes/special values and line-edit placeholders participate in the
  Chinese/English switch.
- Tests: twenty-two suites, ui_smoke_test at 54 assertions; ui_dialog_shots renders
  eleven dialogs for visual checks.

## 0.5.4 — Chinese interface

- The UI starts in Chinese: menus, toolbar, actions, dialogs, table headers, status
  messages and the Qt standard buttons are localised; View -> Language switches
  between Chinese and English and the choice is remembered.
- Menu order matches the original (File, Game, View, Engine, Help); the toolbar gained
  Forward and Resign; the board status line is localised.
- Tests: twenty-two suites, ui_smoke_test at 53 assertions (language switching,
  translated menu/dialog/status strings).

## 0.5.3 — analysis package export

- File -> Export analysis package... writes report.html, board.png, winrate.png,
  record.sgf and summary.txt into one folder, the offline replacement for the Java
  contribution/share upload.
- Tests: twenty-two suites, ui_smoke_test at 47 assertions.

## 0.5.2 — board details

- Board rendering: translucent ghost stone over empty points, a yellow focus ring on
  the hovered stone and a red PASS marker for pass moves.
- Tests unchanged (twenty-two suites, 45 smoke assertions).

## 0.5.1 — drawing and deployment checks

- Freehand drawing on the board (View -> Draw on board, Clear drawing), the local
  counterpart of the Java painting tool.
- `--smoke` reports the resolved config path/engine count and sound availability;
  scripts/verify_dropin.ps1 checks a packaged build against the deployed Java config.
- Tests: twenty-two suites, including Java config compatibility and a two-engine
  KataGo match demo.

## 0.5.0 — board workspace

- Embedded board workspace: several independent boards as tabs in one window, each
  with its own engine, add/close support and safe shutdown.
- Board editor starts from the current position; record browser previews the result
  and event and no longer lists files twice.
- Tests: twenty-one suites, including ui_workspace_test and GIB/variation round trips
  (ui_smoke_test 45 assertions).

## 0.4.4 — engine robustness

- Batch analysis waits briefly after syncing a position and extends twice when no
  analysis line arrived, so short per-move settings keep their winrates (verified
  with KataGo at 400 ms/move).
- Removed the 50 ms blocking wait after every GTP command; writes are buffered
  asynchronously and the UI stays responsive during position syncs.
- Tests: engine crash detection, auto play and playing against the engine are now
  covered by ui_engine_test (12 assertions); ui_smoke_test covers GIB loading,
  variation/comment round trips and setup-only SGFs (45 assertions).
- ui: Set up position starts from the current board; the record browser de-duplicates
  its listing; test temp directories fall back to a local PID-suffixed folder.

## 0.4.3 — record browsing and navigation

- Record browser (File -> Browse records...) with SGF/GIB metadata preview.
- Navigation: Go to move (Ctrl+G), Go to start (Home), Go to end (End).
- Game statistics (moves, captures, average winrate, blunders, comments) and
  system information (Qt/OS/paths/engines) dialogs.
- Engine start failures show a diagnostic dialog; Help gained an online manual
  link; Settings gained an auto-play delay; the score dialog reports captures.
- tests: twenty suites, ui_smoke_test at 38 assertions.

## 0.4.2 — convenience features

- Save a pure SGF of the main line (Ctrl+Shift+S) or of the current branch
  (Ctrl+Alt+S); player names can be drawn on the board.
- Quick board size switch (9/11/13/19) from the View menu; tile/cascade
  arrangement for independent boards; current node information dialog.
- Command line: `--version` and `--help` (no GUI needed).
- tests: ui_smoke_test at 35 assertions, nineteen suites overall.

## 0.4.1 — polish pass

- ui: dock layout is restored together with the window geometry; Help gained a
  shortcut list and a "Check for updates" entry that opens the release page.
- ui: the board editor supports drag painting (left draws, right erases) and moving
  an existing stone by dragging it to an empty point.
- ui: ponder has an explicit persisted toggle (analysis after moves).
- fix: SGF records that only carry `AB[]` setup stones can be loaded, and a
  handicap position round-trips through save/reload (covered by ui_smoke_test).
- tests: nineteen suites, ui_smoke_test at 32 assertions.

## 0.4.0 — feidao and rendering fixes

- Feidao (飞刀围棋): ported the item state machine (11x11, three daggers/sickles per
  side, random trigger window, forced chains) and wired it into the UI with a
  status readout; engine replays insert opponent passes to keep GTP alternation.
- Fixed: the board renderer ignored root stones, so handicap/setup/flattened
  positions appeared empty; added `Board::replaceData` and now root positions are
  applied before replaying moves.
- Added: Game -> Flatten moves (no undo); 11x11 New Game preset.
- Tests: nineteen suites, including `feidao_test`, the feidao UI demo and
  root-position coverage in `ui_smoke_test`; the engine-facing path was verified
  against real KataGo (18 forced-aware moves, genmove still working).

## 0.3.1 — stability pass

- Fixed: KataGo analysis now requests `ownership` so the heatmap and hover
  ownership receive data from the real engine (verified with KataGo 1.18.2).
- Fixed: board-editor positions are replayed to the engine instead of leaving it
  on an empty board.
- Fixed: Fox moves resynchronise the engine and restart analysis; Fox board size
  changes clear the engine board; both "promote" entry points resynchronise.
- Fixed: closing the main window (or a sub-board/batch dialog) while an engine is
  running no longer crashes; teardown stops engines first.
- Tests: 17 suites, including Fox UI, teardown, engine round trip and real-engine
  verification tools (`engine_analyze`, `engine_options`, `ui_real_engine_demo`).

## 0.3.0 — milestone 100

The C++ port now covers the daily-use feature set of the Java build and ships a
working Windows distribution.

Core

- Board rules (captures, ko, suicide, pass), game tree with variations, SGF
  (including `HA`/`AB` handicap setup), GIB import, scoring and territory maps,
  rule sets (Chinese/Japanese/Korean/AGA) and handicap placement.
- Clock/time control, game info editing, automatic game end on two passes and
  resign.

Engine

- GTP transport with a FIFO reply queue, KataGo/Leela Zero handshake, genmove,
  continuous analysis, ownership parsing, engine parameters (`kata-set-param`),
  engine match, engine PK and self-play, GTP console, engine exit detection.
- Fox Weiqi protocol server with auto-play, readboard protocol client, batch
  analysis (single and multi-file with CSV export).

Interface

- Themed board renderer: coordinates, last move, candidates, markups, territory,
  ownership heatmap and hover ownership, hints, PV ghost stones, move numbers,
  move quality marks, flipping, zoom, stone sounds.
- Docks: moves, variations, comment, winrate graph, candidates; independent
  boards (multiple, modeless, with their own engine, analysis and two-way sync).
- Dialogs: new game (with handicap), game info, engine manager, match, PK, Fox,
  readboard, tsumego browser with progress, settings, theme, board editor, batch
  analysis, first-use.
- Import/export: SGF open/save, GIB, clipboard SGF, HTML report, board/winrate
  images, HTML report with embedded board.

Packaging

- `scripts/package.ps1` builds a runnable directory and an optional zip
  (~15 MB), `scripts/test.ps1` runs fifteen test suites.

## 0.2.0

- Multiple independent boards, two-way syncing, sub-board analysis.
- Move numbers, quality marks, candidate list with score column, PV ghosts.
- Handicap games end-to-end, game info editor, CSV export, winrate image export.

## 0.1.0

- First complete vertical slice: rules, game tree, SGF/GIB, GTP engine, analysis
  panel, engine match/PK, Fox protocol, packaging script.
