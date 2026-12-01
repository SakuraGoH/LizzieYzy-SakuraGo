# LizzieYzy-SakuraGo

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
[![Language: Java](https://img.shields.io/badge/language-Java%208%2B-orange.svg)](https://www.java.com/)
[![Platform: Windows](https://img.shields.io/badge/platform-Windows%2010%2F11-0078D4.svg)]()
[![KataGo](https://img.shields.io/badge/engine-KataGo-2ea44f.svg)](https://github.com/lightvector/KataGo)
[![Fox Weiqi](https://img.shields.io/badge/Fox%20Weiqi-%E9%87%8E%E7%8B%90%E5%9B%B4%E6%A3%8B-e05a2b.svg)](https://www.foxwq.com/)
[![Stars](https://img.shields.io/github/stars/SakuraGoH/LizzieYzy-SakuraGo?style=flat&color=yellow)](https://github.com/SakuraGoH/LizzieYzy-SakuraGo/stargazers)

A fork of [LizzieYzy](https://github.com/yzyray/lizzieyzy) focused on:

- direct Fox Weiqi (野狐围棋) AI-protocol support,
- independent multi-game engine matches,
- Fox kifu search/download integration,
- practical GUI, analysis and startup improvements.

The project remains a desktop Swing application and keeps the original LizzieYzy board, SGF, variation tree and engine-analysis features.

> **中文：** 基于 LizzieYzy 与 KataGo 的围棋 AI 分析界面优化版，新增野狐围棋协议直连对弈、多引擎并行对战、野狐棋谱下载与低内存快速启动。
> **日本語：** LizzieYzy と KataGo を使った囲碁 AI 解析 GUI の最適化版。野狐（Fox）プロトコル直接対局、並列エンジン対戦、棋譜ダウンロード、低メモリ起動に対応。
> **한국어:** LizzieYzy와 KataGo 기반 바둑 AI 분석 GUI 최적화 버전. 야호(Fox) 프로토콜 직접 대국, 병렬 엔진 대국, 기보 다운로드, 저메모리 빠른 시작 지원.

---

## Features

### Fox Direct (野狐协议直连)

- Listen on a configurable local TCP port; no hard-coded port.
- Separate **Fox Direct** window containing the port, start/stop and status.
- The Fox menu item is a check box item and reflects the running state.
- Parses `FARULE`, `FASTATUS`, `FAMOVE`, `FASKIP`, `FATIMELEFT`, `FARESULT` and `FASCORE`.
- Keeps the board in sync, forwards engine moves as `AFPLAY` / `AFSKIP` / `AFGIVEUP`.
- Manual board placement is locked during a Fox game; the prompt is localized.
- Reconnect replay de-duplicates repeated `FAMOVE` messages.
- Choose which loaded engine plays in double-engine mode.

### Feidao Go (飞刀围棋)

- 11x11 board variant for **human vs engine (Genmove mode)** and **engine matches (Genmove mode)**.
- Enable it in **Game → 飞刀围棋(11路)**; the item type is picked at game start, or fixed in **Game → 飞刀道具**.
- Both sides carry three items of the same type: 飞刀 (flying dagger) plays 2 stones in a row, 镰刀 (sickle) plays 3 in a row.
- Items fire at random between record move 15 and 58 for 飞刀 (6 passes) or 15 and 64 for 镰刀 (12 passes). The platform does not count the first 4 moves, so record numbers run 4 higher than game numbers; each side gets exactly three uses.
- The prompt appears right after the opponent's last stone, i.e. just before the item takes effect, as a non-blocking toast that disappears by itself.
- A chain is recorded as the same side placing consecutive stones; the engines stay in sync through a compensating `play <opponent> pass`, so no fake move appears in the game record.
- Analysis-mode games are not supported yet; feidao is skipped there and a notice is shown.

### Engine matches

- Start several games at the same time; the count is user-configurable and cannot exceed the batch count.
- Every lane/game owns its own board, engine processes, command queue and GTP response loop, so commands never cross between games.
- Page through running games with the bottom **<局 / 局>** controls.
- **结束本局** stops only the game currently being viewed.
- Winrate curves are recorded independently for every lane, including while a lane is in the background.
- Batch/match results are written to the usual `EngineGames/<batch>/结果<timestamp>.txt` statistics file (wins, score, win rate, black/white wins, double-pass, max-move, referee, draw and aborted counts).
- Multi-game no longer writes per-lane startup/move GTP logs; only SGF and the final result file are produced.
- Referee engine: when a game ends with two passes, the configured referee engine replays the game and uses GTP `final_score` to decide black/white/draw.
- If an engine fails to start during a match, the game state is left automatically and the toolbar/menu/input are restored.
- Saving engine settings while a game or Fox Direct is running does **not** restart engines or interrupt games. Restart engines manually to apply changes.

### Command history

- Command lines are saved as timestamped history nodes in `commandHistory.json`.
- History is separated by channel:
  - main engine slot (`engine:0`, `engine:1`, ...)
  - analysis engine
  - estimate engine
  - referee engine
- Each engine's **历史** button only shows and edits its own channel.

### Kifu search and download

- **Sync → Fox kifu (野狐棋谱)** launches the bundled `FoxSgfsDownload-Pro.exe` as a separate desktop tool, in the same way `readboard.exe` is used.
- The exe is copied from the jar to `foxSgfsDownload/` on first use.
- Full Fox kifu history search and batch SGF download are handled by that tool.
- Existing Fox kifu query code also supports H5 latest games and official qipu search, with streaming display and metadata completion.

### Analysis UI

- **Display → KataGo related settings → Kata evaluation display → Show ownership on hover**:
  - hover any intersection (not only engine candidate points) to show the current KataGo ownership estimate;
  - displays the dominant side as e.g. `黑 60%` / `白 80%`;
  - uses the same ownership array, coordinate mapping and side-to-move convention as the transparent ownership squares.
- **Display → Suggestion info → Precision**: 0–3 decimal places for win rate and score lead. Precision is applied after the raw engine value, not after pre-rounding.
- **Help → About** includes links to KataGo releases and KataGo distributed training.
- **Help → Device information** detects CPU, cores, physical memory, GPU, VRAM and driver version (using `nvidia-smi`, then WMI/PowerShell fallback).
- Main window position and maximized/normal state are restored from the last exit.
- The main board window is brought to the foreground on startup.
- Startup defers non-critical GUI work (GTP console, clock helper, comments) and reuses the off-screen paint buffer for a faster first screen.

### Misc

- Capture-tsumego steps window can be skipped next time via a check box in the 死活题 window; the default is to show the steps every time.
- Dead code and large obsolete comment blocks were removed across the project.
- Background/foreground colors for Fox menu check items, input locks and controller state are kept in sync.

---

## Requirements

| Component | Version |
|-----------|---------|
| Java | 8 or newer |
| Maven | 3.6+ for building |
| KataGo | 1.10+ recommended |
| OS | Windows 10/11 (tested) |

The shaded jar already includes JNA for Windows native window handling.

---

## Fox Direct

1. Open **Sync → Fox Direct (协议直连)**.
2. Set the listen port in the Fox Direct window (default `6000`) and click **Start**.
3. In the Fox client, set the AI address to `127.0.0.1:<port>`.
4. Start a game on Fox. The board, engine and result reporting stay in sync.
5. Stop the listener from the same window, or close LizzieYzy.

The Fox menu item is checked while the listener is running.

---

## Engine matches

Open the engine-game settings from the engine-match panel:

- **Black/White engine**: select the two engines.
- **Simultaneous games**: number of lanes; must not exceed the batch game count.
- **Referee engine command line**: full command line including weights; used for `final_score` on double pass.
- **Batch games**: total games.

While a match runs:

- use the bottom paging buttons to switch lanes;
- **结束本局** aborts only the current lane;
- the global stop command still ends the whole match;
- pending old genmove responses are discarded by a per-lane generation counter.

---

## Fox kifu

Click **Sync → Fox kifu (野狐棋谱)**. The bundled Pro executable opens as its own window. It supports full history search and batch download, with concurrency, progress and skip-existing behavior.

If the exe is missing, LizzieYzy reports the expected path under `foxSgfsDownload/`.

---

## Building

```bash
mvn clean package -DskipTests
```

Output:

```text
target/lizzie-yzy2.5.3-shaded.jar
```

Copy the jar into the LizzieYzy distribution directory.

---

## Important source locations

| Area | Files |
|------|-------|
| Fox direct | `analysis/fox/FoxDirectController.java`, `FoxBridge.java`, `FoxClientServer.java`, `LizzieFoxHost.java`, `gui/FoxDirectWindow.java` |
| Engine matches | `analysis/EngineGameArena.java`, `EngineGameSession.java`, `EngineGameInfo.java`, `gui/EnginePkConfig.java` |
| Referee | `analysis/RefereeEngine.java` |
| Command history | `analysis/CommandHistory.java`, `gui/CommandHistoryDialog.java` |
| Fox kifu | `analysis/GetFoxRequest.java`, `gui/FoxKifuDownload.java`, `gui/FoxSgfsLauncher.java` |
| Window focus/state | `util/WindowFocusHelper.java`, `gui/LizzieFrame.java` |
| Device information | `gui/DeviceInfoDialog.java` |

---

## Configuration keys

| Key | Meaning |
|-----|---------|
| `fox-direct-port` | Fox Direct TCP port |
| `engine-pk-parallel-games` | Number of simultaneous engine games |
| `refereeEngineCommand` | Referee engine command line |
| `suggestion-info-precision` | Win rate/score precision (0–3) |
| `show-katago-ownership-on-hover` | Ownership tooltip on hover |
| `capture-tsume-go-skip-hint` | Skip the capture-tsumego steps window next time |

---

## Known limitations

- Fox protocol variants are not exhaustive; new or changed Fox commands may be ignored.
- Undo / clear-board menu items are not locked during Fox games; only direct board clicks are locked.
- Windows is the tested platform. JNA window foreground handling is Windows-specific.
- The bundled `FoxSgfsDownload-Pro.exe` is an external tool; its own network behavior and rate limits apply.
- Full qipu search can take a long time for players with a very large history.

---

## Safety notes

- The manual placement lock is intentional: an accidental click would desynchronize the local board and the Fox server.
- Use a dedicated Fox AI account; do not use a personal account for automated play.
- The bridge only uses the standard local Fox AI socket, not memory reading or packet injection.
- No Fox credentials are stored by the bridge.
- `FASCORE` comes from the engine's `final_score`; rules disagreements can produce different scores.

---

## Credits

- **LizzieYzy** — yzyray: <https://github.com/yzyray/lizzieyzy>
- **KataGo** — David J. Wu and contributors: <https://github.com/lightvector/KataGo>
- **KataGo releases**: <https://github.com/lightvector/KataGo/releases>
- **KataGo distributed training**: <https://katagotraining.org/>
- **Leela Zero**: <https://github.com/leela-zero/leela-zero>
- **SakuraGTP**: <https://github.com/SakuraGoH/SakuraGTP>
- **Original Lizzie**: <https://github.com/featurecat/lizzie>
- **Fox Weiqi**: <https://www.foxwq.com/>

---

## License

GNU General Public License v3.0, same as upstream LizzieYzy. See `LICENSE`.

The software is provided “as is”, without warranty. Use at your own risk.

---

## Topics / 关键词

`go` · `weiqi` · `baduk` · `igo` · `围棋` · `게임` · `囲碁`

`katago` · `katago-gui` · `katago-review` · `katago-analysis` · `leela-zero` · `lizzie` · `lizzieyzy`

`foxwq` · `fox-weiqi` · `野狐围棋` · `fox-kifu` · `fox-protocol` · `fox-nickname`

`engine-match` · `engine-vs-engine` · `self-play` · `gtp` · `gtp-gui` · `ai-vs-ai`

`sgf` · `game-review` · `move-analysis` · `winrate` · `ownership` · `score-lead`

`java` · `swing` · `desktop-app` · `windows` · `portable`

`go-ai` · `go-analysis` · `go-review` · `weiqi-gui` · `baduk-gui`
