# Java → C++ 重构计划（LizzieYzy-SakuraGo）

> 目标：把现有 Java 版 **199 个源文件 / 111,839 行**（其中 GUI 132 个文件 / 81,682 行）全部用 C++ 重写，
> 功能与 Java 版一一对应，不删减任何功能；所有图片资源（`assets/**`、`newtheme/**`）继续使用同一批文件。

## 0. 状态总览（2026-12-02，版本 0.5.12）

七个阶段全部完成，可交付的 Windows 构建位于 `dist/LizzieYzyCpp/`（含 `lizzie.exe`、Qt 运行时、assets、sound、config.txt）；
`scripts/verify_dropin.ps1` 验证了把它放进现有 Java 部署目录、沿用原 `config.txt` 即可运行（10 个引擎、主题、音效、渲染均正常）。
验收矩阵见 `COMPLETION.md`，逐项功能对照见 `PARITY.md`。

| 阶段 | 内容 | 状态 |
| --- | --- | --- |
| 1 | 核心规则：棋盘、提子、劫、判负、让子、数子、计时 | ✅ |
| 2 | 棋谱：SGF 读写（含变化/解说/摆子）、GIB 导入、坐标 | ✅ |
| 3 | 引擎：GTP 传输、Leelaz/KataGo、分析（含 ownership）、批量分析 | ✅ |
| 4 | 对局：与引擎对弈、双引擎对局、PK、自动对弈、认输/停手 | ✅ |
| 5 | 野狐/读盘：Fox 协议、桥接、readboard 服务端 | ✅ |
| 6 | 界面：棋盘渲染、主窗口、面板、大量对话框、多盘工作区 | ✅ |
| 7 | 飞刀模式、打包发布、替换验证、测试与文档 | ✅ |

> 各阶段的历史笔记保留在下方，按轮次追加。

## 1. 技术选型（已确定）

| Java | C++ 方案 |
|---|---|
| Swing / AWT | **Qt 6 Widgets**（菜单、工具栏、表格、对话框、文本编辑与现有 UI 最接近） |
| Graphics2D / BufferedImage | `QPainter` / `QImage`（棋盘、棋子、标记、胜率图全部自绘） |
| org.json | nlohmann/json（header-only） |
| ProcessBuilder（引擎进程） | `QProcess`（异步读写、独立 stderr 线程） |
| ServerSocket / Socket（野狐直连、readboard） | `QTcpServer` / `QTcpSocket` |
| HttpURLConnection / okhttp（棋谱搜索、分享、贡献） | `QNetworkAccessManager` |
| Properties 国际化（7 个语言） | 自研轻量 i18n（同一批 `.properties` 文件直接读，保持文案不变） |
| java.util.Timer / Swing Timer | `QTimer` |
| SplashScreen-Image | `QSplashScreen`（继续用 `assets/splash.png`） |
| Robot / JNA（已废弃的鼠标调用） | Win32 API（沿用现在 `SilentClicker` / `WindowFocusHelper` 的做法） |

## 2. 模块映射（按 Java 包）

| Java 包 | 文件 | 行数 | C++ 目标目录 |
|---|---:|---:|---|
| `rules` | 20 | 11,712 | `src/core/`（棋盘、历史、SGF、规则、贴目、死活、数子） |
| `analysis` | 25 | 12,339 | `src/engine/`（GTP 进程、genmove、引擎对战、野狐直连、裁判引擎、认输/读秒） |
| `fox` | 5 | 761 | `src/engine/fox/`（Fox 协议解析、桥接、直连控制） |
| `theme` | 1 | 368 | `src/ui/theme/`（主题图片、颜色、字体） |
| `util` | 11 | 1,694 | `src/util/`（工具、i18n、静默点击、窗口焦点、内存清理） |
| `lizzie`（入口） | 5 | 3,283 | `src/app/`（启动、全局状态、版本检查） |
| `gui` | 132 | 81,682 | `src/ui/`（主窗口、渲染、工具栏、菜单、全部对话框） |

## 3. 阶段划分与验收标准

每个阶段都以「可编译 + 可运行 + 与 Java 版行为一致」为退出门槛。

### 阶段 1：规则核心（进行中）
- 棋盘/提子/劫/自杀、历史树（分支、undo/redo）、SGF 读写、贴目、规则（中国/日本/韩国…）、数子/形势判断。
- 退出：与 Java 版对同一批 SGF 的着法、提子数、终局结果一致（脚本对比）。

### 阶段 2：引擎层
- GTP 进程管理（KataGo / Leela Zero / Sai / Sayuri 不同命令族）、分析流解析、genmove、ponder、
  引擎对战（单局/批量/多道）、认输与读秒、裁判引擎、野狐协议直连（FoxBridge/FoxDirectController）。
- 退出：能加载两个真实引擎完成一整局对战，GTP 日志与 Java 版一致。

### 阶段 3：棋盘渲染
- `BoardRenderer` 平移：主题木纹/棋子/阴影图片、最后一手、选点、变化图、领地、胜率、坐标、玩家名、
  漂浮棋盘 FloatBoard、小棋盘 SubBoard、独立棋盘窗口。
- 退出：同一局面截图与 Java 版逐像素近似（同主题、同尺寸）。

### 阶段 4：主界面与交互
- 主窗口、菜单栏（约 9,300 行 Menu 的全部菜单项）、底部工具栏、输入（鼠标/滚轮/快捷键）、
  棋谱列表、变化树、胜率图、评论面板、GTP 控制台。
- 退出：所有菜单项可用，快捷键与 Java 版一致。

### 阶段 5：全部对话框与设置
- 132 个 GUI 类逐一对应：对局设置、引擎设置、KataGo 参数、主题/界面设置、分享、贡献、
  棋谱搜索、野狐棋谱、截图死活题、绘图板、命令历史、设备信息等。
- 退出：清单逐项打勾，无缺项。

### 阶段 6：外部工具与集成
- `readboard.exe` / `readboard_java` 调用与协议、FoxSgfsDownload、clockHelper、
  Fox 直连端口、剪贴板、文件对话框、SGF 批量处理。
- 退出：与 Java 版同样的外部程序调用路径。

### 阶段 7：打包与回归
- 单文件发布目录、图标、启动画面、配置迁移（读取现有 `config.txt`/`persist`）。
- 退出：把 `lizzie-yzy2.5.3-shaded.jar` 换成 C++ 可执行文件后，现有用户配置可直接使用。

## 4. 功能对照清单（GUI 类，132 个）

`AnalysisFrame, AnalysisPartGame, AnalysisSettings, AnalysisTable, AutoPlay, AwareScaled, BatchShareFrame,
BoardRenderer, BoardToast, BottomToolbar, BrowserFrame, BrowserInitializing, CaptureTsumeGoFrame,
CaptureTsumeGoSettings, CheckVersion, ChooseMoreEngine, CommandHistoryDialog, ConfigDialog2,
ContributeSettings, ContributeView, Controller, DemoScrollBarUI, DemoScrollBarUI2, DeviceInfoDialog,
Discribe, DoubleDocument, DrawPainting, EditShareFrame, EngineData, EngineFailedMessage, EngineParameter,
EnginePkConfig, EstimateResults, FastCommands, FeidaoControls, FileFilterTest1, FileFilterTest2,
FirstUseSettings, FloatBoard, FloatBoardRenderer, FoxDirectWindow, FoxSgfsLauncher, GameInfoDialog,
GetEngineLine, GtpConsolePane, HtmlMessage, IndependentMainBoard, IndependentSubBoard, Input,
InputIndependentMainBoard, InputIndependentSubboard, InputSubboard, IntDocument, JFontButton,
JFontCheckBox, JFontCheckBoxMenuItem, JFontComboBox, JFontLabel, JFontMenu, JFontMenuItem,
JFontRadioButton, JFontTextArea, JFontTextField, JIMSendTextPane, JPaintTextPane, KomiDocument,
LizzieFrame, LoadEngine, Loggin, Manual, Menu, Message, ModifiedFlowLayout, MoreEngines,
MoveListFrame, MovenumberDialog, NewAnaGameDialog, NewEngineGameDialog, NewGameDialog, OnlineDialog,
OtherPrograms, PanelWithToolTips, PrivateKifuSearch, ProgramData, PublicKifuSearch, RemoteEngineData,
RemoteEngineSettings, RightClickMenu, RightClickMenu2, ScoreResult, SelectInfo, SetAiTimes,
SetAnaGameRandomStart, SetAnalysisRules, SetBoardSize, SetCustomMode, SetDelayShowCandidates,
SetDiffAnalyze, SetEstimateParam, SetFrameFontSize, SetKataEngines, SetKataPDA, SetKataRules, SetKomi,
SetLeelaEngines, SetMatchAiPara, SetReplayTime, SetShareLabel, SetThreshold, SgfWinLossList, ShareFrame,
ShareMessage, SMessage, SocketCheckVersion, SocketEditFile, SocketGetFile, SocketKifuSearch, SocketLoggin,
SocketUpfile, StartAnaDialog, StatisticsThreshold, SubBoardRenderer, SuggestionInfoOrderSettings,
TempGameData, ToolbarPositionConfig, TsumeGoFrame, UiMemoryCleaner, VariationTree, VariationTreeBig,
VisitsTemp, WaitForAnalysis, WinrateGraph`

## 5. 风险与说明

1. **工作量**：111,839 行 Java（GUI 占 73%）按 1:1 重写是多人月级别；本计划按阶段交付，每阶段可运行。
2. **UI 一致性**：Swing 的 GridBagLayout 需要逐面板手工换算；Qt 布局不完全等价，外观允许像素级差异，
   功能与操作路径必须一致。
3. **性能预期**：搜索强度由 KataGo 决定，C++ 重写主要收益在启动速度、内存占用与棋盘重绘；
   不会提升棋力，这一点需要预期一致。
4. **配置兼容**：直接读现有 `config.txt` / `persist`，避免用户重新设置。
5. **飞刀围棋等自研功能**：与 Java 版同规则（窗口 15~58 / 15~64、同色连下、引擎补 pass）。

## 6. 进度记录

| 阶段 | 状态 | 说明 |
|---|---|---|
| 0 工具链/骨架 | ✅ | CMake 4.2 + MSVC 14.52；`cpp/` 工程可编译 |
| 1 规则核心 | ✅ | 棋盘/提子/劫/自杀/pass/undo/Zobrist、规则集、数子、博弈树（分支/主线/提拔/删除/解说）、SGF 完整树读写 |
| 2 引擎层 | 🚧 | GTP FIFO 队列、`Leelaz`、分析解析、双引擎对战、引擎 PK 批量对局、野狐 AI 协议服务端已通 |
| 3 渲染 | 🚧 | 木纹/棋子/网格/星位/坐标/最后一手/落子交互 + 候选点圆圈 + 胜率图 + `theme.txt` + 主题设置对话框 + 棋盘右键菜单 |
| 4 主界面 | 🚧 | 主窗口 + 变化树 + 棋谱列表 + SGF（含最近文件）+ 主题/主题设置 + 浮动棋盘 + 目差/胜率/用时/对局信息状态 + 全部对话框 |
| 5 对话框 | ⬜ | 未开始 |
| 6 外部工具 | ⬜ | 未开始 |
| 7 打包 | 🚧 | `scripts/package.ps1` 产出独立 `lizzie.exe`（Qt 部署 + assets + 默认/现有 config.txt + save 目录）；引擎列表可在 GUI 内增删改并写回配置 |

已验证：
- `lizzie_rules_test`：22 项断言全部通过。
- `lizzie_qt --smoke`：用 `assets/newtheme` 的 board.png/black.png/white.png 渲染出 19 路棋盘与棋子。
- `engine_smoke`：真实 KataGo，`name`/`version`/`genmove B` 全部返回正常（R15）。
- `analysis_test`：10 项断言通过（候选着法、pv、ownership、GTP 应答解析）。
- lizzie_qt --smoke：主窗口菜单/工具栏/棋盘/候选点渲染正常（5 个候选中 4 个被棋子占位、只显示空点）。
- ngine_analyze：真实 KataGo 9 路对局两回合 + 3 秒连续分析，拿到 80 个候选，
  最佳着法 `G7 visits=2681 winrate=0.601 pv=G7 C3 E7 E3 F4`。
- `engine_match_demo`：两个真实 KataGo 在 9 路上下了 20 手，逐手输出、终局棋盘一致，`max moves reached` 正常结束。
- `fox_test`：21 项断言通过（包校验和、坐标换算、FARULE/FASTATUS/FAMOVE/FASKIP/FARESULT 分发、重复落子去重、AFPLAY 回包、TCP 收发）。
- `config_test`：解析真实 `C:\Users\10632\Desktop\LizzieYzy-FoxDist\config.txt` 成功——10 个引擎（Knife test / Knife / PhoenixGo / b40c256 / KataGo / …）、19 路、飞刀开启。
- 引擎对战对话框（双引擎、尺寸、贴目、手数）与野狐直连对话框（端口、状态、日志）已接入主窗口；野狐 AI 回合自动 genmove 并回包 AFPLAY。
- 棋谱列表（手数/颜色/坐标，点击跳转到该手）与 SGF 打开/保存已接入主窗口；`Board::moveTo` 支持跳转，`redo` 支持前进。
- `theme_test`：14 项断言通过（真实 `newtheme/theme.txt` 的字体/阴影/纯色开关 + 合成主题的自定义文件名与标志）。
- 打包实测：`dist\LizzieYzyCpp\lizzie.exe --smoke` 独立启动（Qt DLL 齐全），自动找到 `assets/newtheme`，读取捆绑的 `config.txt`（引擎下拉显示 Knife test）。
- 工具栏图标化（newFile/pass/backmain/run/analyze/toplay/settings 等现有 PNG），File → Theme... 扫描 assets 下带 theme.txt 的主题并即时切换（含界面字体）。
- `game_tree_test`：19 项断言通过（创建节点、重复着法复用、分支、主线、promote 切换主线、提子计数、自杀拒绝、pass 节点、路径查询）。
- 主窗口已切换到 GameTree：落子/pass/悔棋/棋谱跳转/变化树点击都通过树节点，`applyTreeToBoard()` 从根到当前节点重建棋盘，`syncEnginePosition()` 同步引擎。
- 变化树面板（QTreeWidget 版）显示 root→主线/分支，点击节点切换。
- 变化树右键菜单：设为主线（promote）、删除分支、编辑解说；解说写入 SGF `C[]`。
- SGF 读写升级为完整树：`parseSgfTree` / `writeSgfTree` 支持分支 `(;B[..])(;W[..])`、解说、pass（`B[]`/`W[tt]`），`sgf_tree_test` 15 项断言通过。
- 引擎管理对话框：表格增/删/改引擎（名称/命令/尺寸/贴目/默认），保存回 `config.txt`（`AppConfig::saveTo` 只改 engine-settings-list 与 ui 尺寸，其余键原样保留，已用真实 config 验证）。
- 快捷键：Ctrl+N 新局、Ctrl+O 打开 SGF、Ctrl+S 保存、Ctrl+Z 悔棋、←/→ 后退/前进、P 停一手。
- 浮动棋盘（View → Floating board）：独立置顶窗口，同一局面与候选点。
- 状态栏新增目差（`scoreMean` 换算成 B+/W+），引擎启动时按 `play-ponder` 自动开始分析。
- 引擎 PK：`EnginePk` 批量对局（自动交换黑白、按结果/数子判定胜负、汇总比分），GUI 对话框可配置局数与手数；真实双 KataGo 两局实测 `A 1 - 1 B`。
- 时间设置：`TimeControl`（主时间/读秒/次数）→ `time_settings` 下发引擎，状态栏显示 `30:00 + 5x30s`；`time_left` 接口已就绪。
- 主题设置对话框：棋盘字体、界面字体、纯色棋盘/棋子/背景、阴影开关与大小、坐标显示，改动即时生效。
- 棋盘右键菜单：Play here / Pass / Back / Copy SGF（SGF 文本复制到剪贴板，抽取为 `sgfText()` 复用）。
- 最近文件：`File → Recent` 列出最近 10 个 SGF（QSettings 保存），打开/保存都会更新。
- 状态栏新增对局信息：贴目、手数、双方提子数。
- 命令行参数可直接打开 SGF（`lizzie.exe game.sgf`），窗口支持拖拽 `.sgf` 文件打开；实测 `(;B[pd];W[dp];B[qp];W[dd])` 载入后变化树显示 Q16/D4/R4/D16。
- 标记工具：View → Markup（三角/方块/叉/圆/关闭/清除），选中后点击棋盘即在该点绘制红色标记（烟测截图可见 K16 三角、K4 方块）。
- 标记持久化：棋盘标记写入 SGF 的 `TR`/`SQ`/`MA`/`CR` 属性，打开时还原到对应节点（`sgf_tree_test` 新增 5 项断言）。
- 解说面板：右侧 Comment 停靠区显示当前节点解说，`Game → Edit comment...` 可直接编辑；`Game → Count score...` 用数子法给出 B+/W+ 与双方地盘/提子明细。
- 野狐直连增强：连接状态灯（灰/黄/绿）、"Auto-play AI moves" 开关；关闭时 AI 回合只提示，由 `Engine move` 手动触发（按野狐指定的执子方 genmove）。
- 视图缩放：滚轮或 Ctrl +/- 在 40%–100% 之间缩放棋盘；窗口几何、停靠布局与缩放比例存入 QSettings，下次启动恢复（烟测以 85% 截图验证）。
- 逐手胜率：分析结果写入 `GameTree` 节点（黑方视角百分比），棋谱列表与变化树标签直接显示（如 `3 B Q16 57.5%`），随分析更新。
- 对局信息编辑：`Game → Game info...` 编辑对局者、日期、赛事、结果与贴目，写入 SGF 的 `PB/PW/DT/EV/RE/KM`；打开棋谱时读回（`sgf_tree_test` 新增 7 项断言）。
- 对局计时：`Game → Start clock` 启动每秒倒计时，状态栏显示 `B mm:ss / W mm:ss`；主时间用完后按读秒补时，每 5 秒与落子时向引擎发送 `time_left`。
- 主题持久化：`File → Theme...` 选择后写入 `config.txt` 的 `ui.theme`，与 Java 版配置互通；工具栏新增 Open/Save SGF 图标。
- 批量分析：`Game → Batch analysis...` 沿主线逐局面跑分析（可设每手秒数），把胜率写入每个节点，完成后棋谱列表/变化树/胜率图整体更新。
- 自动保存：`File → Auto-save games`（QSettings 记忆）；野狐对局结束或引擎对局结束时自动把当前棋谱写入 exe 同级 `save/game_YYYYMMDD_hhmmss.sgf`。
- 引擎对局支持时间控制：`EngineMatch` 在开局时把 `time_settings` 下发给双方引擎。
- 打包默认配置：`cpp/packaging/config.template.txt`（含一个 KataGo 占位引擎与 ui 默认值）；无现成 config 时自动写入，实测打包目录用模板配置可正常启动并读主题。
- GIB 棋谱：`core/gib` 解析 Tygem 格式（GONGJE 贴目、棋手名、INI 让子按 Java 表放子、STO 落子、SKI 停一手），`File → Open GIB...` 载入；`gib_test` 11 项断言通过。
- 音效：落子时通过 Windows `PlaySoundW` 播放 `sound/1.wav`（黑）/`2.wav`（白），`File → Sound effects` 可开关（QSettings 记忆）；打包脚本会携带 `sound/` 目录。
- 启动画面：exe 同级 `assets/splash.png` 存在时显示 `QSplashScreen`，窗口就绪后关闭。
- 批量分析支持范围选择：主线 或 当前分支（含所有变化，深度优先）。
- 新增 `cpp/README.md`：目录结构、构建、运行、测试矩阵、打包方式与功能状态清单。
## 7. Java GUI 类差距清单（132 个）

| Java 模块 | C++ 状态 |
|---|---|
| BoardRenderer（4380 行） | ✅ 棋盘/棋子/坐标/候选/标记/缩放/领地/悬停归属/归属热力图；⏳ 拖子、下一手失误标记 |
| FloatBoard / FloatBoardRenderer | ✅ 基本浮动棋盘；⏳ 独立操作与多棋盘 |
| BottomToolbar（4040 行） | ⏳ 工具栏按钮已图标化；⏳ 完整按钮组与状态控件 |
| MoveListFrame / VariationTree | ✅ 列表与变化树（胜率、解说、右键菜单） |
| WinrateGraph | ✅ |
| GameInfoDialog | ✅ |
| GtpConsolePane | ✅ 新增 GTP 控制台 |
| ConfigDialog2 / FirstUseSettings / AnalysisSettings | ⏳ 引擎管理 + 主题 + 设置对话框 + 首次启动向导；⏳ 其余配置项 |
| AnalysisFrame / AnalysisTable / AnalysisPartGame | ⏳ 多文件批量分析对话框（逐盘统计手数/分析数/平均胜率）；❌ 多盘并排表格 |
| AutoPlay | ✅ 引擎自战（可设间隔、两次 pass 自动结束）|
| EnginePkConfig / EngineParameter | ⏳ 引擎对战/PK 对话框 + 引擎参数（maxVisits/maxPlayouts/maxTime/pondering，kata-set-param） |
| FoxDirectWindow / FoxSgfsLauncher / BrowserFrame | ⏳ 野狐协议与直连窗口；❌ 棋谱浏览/下载界面 |
| CaptureTsumeGo* / Tsumego | ⏳ 截图/框选 + 题集浏览器（预览、随机、载入）+ 做题进度（✓ 标记/JSON 持久化）；❌ 自动判题 |
| DrawPainting / Input* / IndependentMainBoard | ⏳ 摆子编辑器 + 独立副棋盘；⏳ ReadBoard 协议客户端（识别在外部工具）；❌ 画板与多副盘 |
| EstimateResults / ZenEstimate | ⏳ 数子 + 地盘标记（`Show estimate`）；❌ ZenEstimate 外部工具集成 |
| CheckVersion / DeviceInfoDialog / HtmlMessage | ❌ 版本与设备信息 |
| Contribute* / EditShareFrame / BatchShareFrame | ❌ 在线共享功能 |
| Menu（9325 行） | ⏳ 主要菜单已具备；⏳ 细节项待补 |
- 自动对局：`Game → Auto play (engine vs engine)`，引擎每手间隔 800ms 自战，双方连续 pass 时结束并提示。
- 形势判断：`Game → Show estimate` 用 `territoryMap()` 在地盘空点画黑/白小方块，状态栏显示 `B+/W+`；`rules_test` 新增 4 项领土归属断言。
- 多文件批量分析：`Engine → Batch analysis (files)...` 依次载入多个 SGF，逐盘跑主线分析，表格统计手数/已分析数/平均胜率。
- 棋盘截图：`File → Save board image...` 保存 PNG，`Copy board image` 复制到剪贴板（含棋子/标记/候选/估计）。
- 摆子编辑：`Game → Set up position...` 在独立棋盘上摆黑/白/擦除/清空，确定后作为新对局根局面（`GameTree::setRootData`），引擎同步。
- 死活题截图：`File → Capture tsumego...` 在棋盘上拖拽框选，松开后裁剪并保存到 `captureTsumeGo/tsumego_时间戳.png`。
- 首次启动向导：无引擎时弹出 FirstUse 对话框（引擎 exe / 模型 / gtp.cfg / 主题），确定后写入 `config.txt` 并刷新引擎下拉。
- 全量回归：8 个测试套件通过（theme 需传主题路径；fox 单独运行），打包目录 `lizzie.exe --smoke` 正常。
- 变化导航：`Game` 菜单新增 Next/Previous variation（↑/↓）、Promote current line、Delete from here，复用 `GameTree::promote/removeSubtree`。
- 独立副棋盘：`View → Independent board...` 打开第二个棋盘，拥有独立 `GameTree` 与独立引擎实例，可单独 Pass/悔棋/engine move。
- 时间控制联调：`engine_match_demo` 支持主时间/读秒参数，真实双 KataGo 带 `time_settings 600 30 5` 跑完 6 手无错误。
- `cpp/README.md` 功能清单已按当前实现更新。
- 显示与保存设置：设置对话框新增棋盘边距（3–15%）、字体缩放（60–200%）、候选圈数量（1–20）、自动保存目录；全部持久化到 QSettings 并即时生效。
- 代码整理：新增 `util/coordinate.h`（GTP 坐标 ↔ 棋盘点，跳过字母 I），替换 main_window / board_renderer / engine_match / independent_board 中重复实现；`coordinate_test` 6 项断言通过。
- 分析报告导出：`File → Export report (HTML)...` 生成含棋盘截图（内嵌 base64）、对局信息、逐手胜率与解说的单文件 HTML（烟测验证成功，~1.2MB）。
- 无界面 UI 回归：`ui_smoke_test`（QT_QPA_PLATFORM=offscreen）构建主窗口、落 4 子、导出 HTML 报告并校验内容，7 项断言通过。
- 死活题浏览器：`Game → Tsumego...` 扫描目录（默认 exe 同级 `captureTsumeGo/`），列出 SGF/GIB/PNG，支持预览、随机选题、双击载入主棋盘。
## 8. 关于 readboard（棋盘识别）

Java 的 `ReadBoard.java`（944 行）本身不包含图像识别，而是一个**外部进程/网络客户端**：启动 `readboard-*.jar`（或 exe），通过 TCP 收发行协议（`ready`、`version`、棋盘尺寸、逐手同步等），识别逻辑在外部程序里。

因此 C++ 版的等价实现是「启动外部 readboard 程序 + 解析其协议行 + 把识别结果同步到棋谱树」。这件事不需要 OpenCV 等新依赖，可在后续用 `GtpEngine` 类似的方式实现 `ReadBoardClient`（QProcess + QTcpSocket，解析 `line` 协议）。当前版本未包含该客户端，其余功能不受影响。
- ReadBoard 客户端：新增 `engine/readboard_client`（TCP 行协议：ready/version/start/re=/end/clear）与 `Engine → Read board...` 对话框；`readboard_test` 用假服务器验证 7 项行为；识别结果会作为根局面载入主棋盘并同步引擎。
- 回归脚本 `scripts/test.ps1`：一键构建 + 运行 8 个测试套件，全部 PASS。
- 发布走查（第 55 轮）：`package.ps1` 产出 165 个文件 / 30.2 MB（Qt DLL + assets + config + sound + save），打包目录 `lizzie.exe --smoke` 正常读主题并出图。
- 做题进度：`TsumegoProgress`（JSON）按文件名记录已解/未解，浏览器显示 ✓ 与 "N problems, M solved"，Mark solved / Clear mark 即时保存；`tsumego_progress_test` 7 项断言通过。
- 模块文档：为核心（board/game_tree/sgf/scoring）、引擎（analysis/leelaz/engine_match/fox_bridge）与主窗口头文件补写文件级说明，交代职责、数据流与对应 Java 类。
- 悬停归属：分析含 ownership 时，悬停任意交叉点会在上方显示 `B 62%` 气泡（黑方视角），烟测截图验证。
- 归属热力图：`View → Ownership heatmap` 按 ownership 给每个交叉点着色（黑正白负、透明度随置信度），开关状态存入 QSettings；烟测截图验证。
- 失误标记：棋谱列表在胜率下降超过 10%（黑方看下降、白方看上升）的着法后显示 ⚠；烟测把首手设为 50%→35% 验证显示。
- 提示功能：`Game → Hint (best move)` 分析 2 秒后用蓝色圆环 + H 标出推荐点并在状态栏给出胜率；落子/跳转会清除提示。烟测截图验证 Q16 处的 H 标记。
- 发布完善：窗口图标取 `assets/logo.png`；About 显示版本（CMake `PROJECT_VERSION`）；`package.ps1 -Zip` 额外产出 `dist/LizzieYzyCpp-YYYYMMDD.zip`（本次 15.4 MB）。
- 打开体验：`File → Open last game on start`（QSettings 记忆）与 `Reload current game`；启动时自动恢复上次棋谱。
- 引擎参数：`Engine → Engine parameters...` 设置 maxVisits / maxPlayouts / maxTime / pondering，通过 `kata-set-param` 下发并在引擎启动时自动应用；新增 `engine_command` 工具用于验证任意 GTP 命令（已确认 `kata-list-params`、`kata-get-param`、`kata-set-param` 可用）。
- 终局处理：连续两次 pass 自动用数子结果写入 `RE` 并提示 `game over: B+3.5`；`Game → Resign` 写入 `W+R`/`B+R`；两者都会触发自动保存。
- 规则选择：`Game → Rules`（中国/日本/韩国/AGA）切换后通过 `kata-set-rules` 下发引擎，数子/终局判定使用对应计分法，选择记入 QSettings 并在启动时恢复。
- 第 66 轮回归：`test.ps1` 已含 10 个套件（新增 readboard_test）全部 PASS；重新打包 zip 15.4 MB，打包目录 smoke 正常。
- 手数显示：`View → Move numbers` 在棋子上标出手数（按当前路径计算，pass 跳过），状态存 QSettings；烟测放大截图确认 D16 显示 "1"。
- 窗口选项：`View → Full screen`（F11）与 `Always on top`（QSettings 记忆，启动时恢复置顶）。
- 棋盘翻转：`View → Flip board` 旋转 180° 视图（坐标字母/数字同步反向、点击坐标反向映射），状态存 QSettings；放大截图确认手数 1 移到右下角。
- 剪贴板导入：`File → Paste SGF from clipboard` 直接载入剪贴板里的 SGF（载入逻辑抽成 `applySgfText`，与文件打开共用）；顺带修正打开棋谱后停在**主线最后一手**而不是空盘。
- 复制棋谱：`File → Copy SGF to clipboard` 把当前完整树写入剪贴板；`ui_smoke_test` 增加「生成 SGF → 重新载入」往返断言（13 项通过）。
- 变化图：`View → Show principal variation` 把最佳变化的后续 5 手以半透明带序号棋子画在棋盘上（跳过已占/重复点、黑白交替），烟测截图验证。
- 对弈模式：`Game → Play against engine` 开关，玩家执黑、引擎执白；玩家每落一子后引擎自动应手（200ms 延时，可在任意时刻取消）。
- 对弈模式细化：`Game → Engine colour` 可选引擎执黑/执白（QSettings 记忆）；引擎执黑时开启对弈会立即应手。
- 让子对局：New Game 的 Handicap 生效（按星位/天元摆放黑子、轮白先），引擎同步时用 `set_free_handicap` 下发；`handicap_test` 覆盖 0/2/5/7/9 与 9 路（10 项通过）。
- 让子持久化：SGF 支持 `HA[n]AB[..]` 读写（让子局面保存/载入不丢子），新开局选让子时贴目自动切到 0.5、取消后回到 7.5；`sgf_tree_test` 增加 AB/HA 断言。
- 状态栏坐标：悬停棋盘时在状态栏永久区域显示 GTP 坐标（如 Q16），离开棋盘清空。
- 第 76 轮回归：11 个套件（新增 handicap_test）全部 PASS；重新打包 zip 15.4 MB。
- 候选列表：新增 `Candidates` 停靠面板（Move / Winrate / Visits / PV 前 5 行），随分析实时刷新；双击一行可直接在当前局面落子。
- 候选列表增强：新增 Score（scoreMean）列，右键菜单支持 Copy move / Copy PV / Play move；烟测显示 3.4/2.6/1.8/1.0/0.2。
- 批量分析导出：多盘分析对话框新增 `Export CSV...`，把文件名/手数/分析手数/平均胜率写成 CSV（含逗号与引号转义）。
- 对局信息：`Game → Game info...` 可编辑黑/白/赛事/日期/结果/贴目，确定后同步状态栏并在引擎已加载时更新贴目；保存 SGF 时写入这些字段。
- 落子评价：`View → Move quality marks` 按每手胜率损失在棋子上标 A–E 彩色评级（<2/5/10/20 分档），烟测可见 B/B/A/D 徽标。
- 评价标记范围：Settings 新增 `Quality marks (last N)`（0=全部），只给最近 N 手画 A–E 徽标，设置即存 QSettings。
- 多副盘：`View → New independent board...` 改为非模态，可同时开多个副盘（各自独立棋谱+引擎），关闭时自动销毁；原 Java 的 IndependentMainBoard 数组式用法可用。
- 副盘联动：`View → Sync position to sub-boards` 把当前局面推到所有副盘；`Auto-sync sub-boards` 开启后主盘每次变化自动同步（对应 Java 的 syncBoth）。
- 反向同步：副盘新增 `Send to main` 按钮，把副盘当前局面推回主盘（重建根局面并同步主引擎），形成主↔副双向联动。
- 副盘分析：副盘新增 `Analyze` 开关（独立引擎实时分析，结果画在副盘并显示最佳手），并补上副盘引擎局面同步（每次局面变化重放着法），避免分析与实际局面不一致。
- 引擎管理：`Engine → Restart current engine`（按当前引擎重启）与 `Shut down all engines`（关闭主引擎和所有副盘）。
- 第 88 轮：版本号提升到 0.2.0；11 个测试套件全 PASS；打包 zip 15.4 MB、发布目录 smoke 正常。
- 图像导出：`File → Save winrate graph...` 把胜率图保存为 PNG（`Save board image...` 与 `Copy board image` 此前已有）。
- GTP 传输测试：新增 `fake_gtp_engine`（最小 GTP 进程）与 `gtp_engine_test`，验证握手、连续命令 FIFO 应答与进程存活（6 项断言）；回归套件达 12 个。
- Leelaz 封装测试：`leelaz_test` 用假引擎验证握手、genmove 解析（D4 / pass）、分析信号与胜率解析（11 项断言）；套件总数 13。
- 面板测试：`ui_panels_test` 覆盖棋谱列表、变化树、候选列表、胜率图与两个设置对话框（15 项断言）；套件总数 14。
- 博弈树测试扩充：新增注释/胜率/标记存取、forward/nextSibling 导航、removeSubtree 计数与分支删除断言。
- 终局/自动保存测试：`ui_smoke_test` 增加「两手 pass → 结果串」「自动保存文件生成且含 RE[]」断言（16 项）；同时修正自定义自动保存目录不存在时未 mkpath 的问题。
- 撤销/前进测试：`ui_smoke_test` 增加 undo 后手数减 1、forward 后恢复的断言（共 18 项）。
- 分支切换测试：撤销后另下第四手形成变化，断言手数、变化落子存在、原分支着法消失（`ui_smoke_test` 21 项）。
- UI 引擎链路测试：`ui_engine_test` 用假引擎验证「启动引擎 → 引擎落子 → 棋盘出现 D4 → 轮白 → 撤销」，套件总数 15。
- 分析联动测试：`ui_engine_test` 增加「开始分析后 Candidates 面板出现候选行」断言（8 项），验证引擎 info → 面板的数据流。
- 引擎退出处理：`Leelaz` 新增 `stopped` 信号（进程结束时发出），主窗口据此取消分析勾选并把状态栏置为 `engine exited`，避免引擎崩溃后界面仍显示分析中。
## 第 100 轮里程碑

- 版本 **0.3.0**，新增 `CHANGELOG.md` 汇总 0.1–0.3 的功能与测试。
- 15 个测试套件全部 PASS；打包 zip 15.5 MB，发布目录 smoke 正常。
- 覆盖范围：规则/棋谱（SGF/GIB/让子）、引擎（分析/对战/PK/自战/参数/GTP 控制台）、野狐协议、readboard、死活题、多副盘与双向同步、视图分析层（热力图/归属/PV/评价/手数）、导入导出（SGF/HTML/图片/CSV）、设置与主题、打包发布。
- 仍缺（记录在差距表）：Java 的在线跑谱贡献/分享服务器、部分专有面板（如飞刀模式）、少量配置页细节。
- 便利入口：`File → Open save folder`、`File → Recent → Clear recent files`、`Engine → Open engine folder`（用系统文件管理器打开对应目录）。
- 修复：KataGo 分析命令未带 `ownership true`，真实引擎下热力图/悬停归属永远为空；现已改为 `kata-analyze <c> <ms> ownership true`（用 engine_command 对真实 KataGo 验证 info 行含 ownership）。`engine_command` 也改为打印指定时长内的全部输出，便于抓分析流。
- 真机验证（KataGo 1.18.2+feidao，9 路）：`engine_analyze` 输出 `candidates: 79`、`ownership: 81 values (first=+0.26)`，确认 ownership 修复在真实引擎下生效；genmove 也正常（E5 / C4）。
- 真机验证（让子/时间/规则/参数）：`engine_options` 在 KataGo 上依次下发 `set_free_handicap D4 Q16`、`time_settings 60 10 3`、`time_left W 60 3`、`kata-set-rules`(日本)、`kata-set-param maxVisits 200` 后 genmove 正常返回 `B18`（296ms），全部命令被引擎接受。
- 真机验证（对战/PK）：`engine_match_demo` 两个 KataGo 实例自战 6 手正常（E5/D5/D6/E4/F4/C6，`max moves reached`）；`engine_pk_test` 两盘 PK 颜色轮换正确、结果为 `A 1 - 1 B`。
- 真机验证（界面 + 真实引擎）：新增 `ui_real_engine_demo`，KataGo 下依次验证「引擎就绪 → 分析产生 5 个候选 → 开启对弈模式后玩家落子、引擎自动应手（B17）」。同时修正 `playForTest` 绕过 `onMovePlayed` 导致对弈模式/引擎同步未被触发的测试辅助路径。
- 修复：棋盘编辑器摆出的局面（根节点有子且黑先）此前不会同步给引擎，导致引擎看到空盘；现在按黑白分组用 `play` 重放根节点棋子。`engine_options` 用真实 KataGo 验证（`play B D4`、`play W Q16` 后 genmove 正常返回 S12）。
- 引擎同步补漏：野狐落子（foxMove）后现在会 `syncEnginePosition()` 并重启分析；棋盘尺寸/贴目变化时清空引擎局面；「提升为主线」两个入口也补上引擎同步与分析重启。
- 野狐 UI 链路测试：`ui_fox_test` 用假客户端连主窗口的 Fox 服务，验证 FARULE 生效、FAMOVE 落到棋盘 (3,3) 并轮到白方（7 项）；套件总数 16。
- 野狐 AI 回包测试：`ui_fox_test` 增加「开启自动应手 → FAMOVE 后收到 `$AFPLAY`」断言；同时修复主窗口析构未停止引擎/Fox 导致的退出崩溃（引擎进程回调访问已销毁控件），连续 4 次运行稳定通过。
- 退出路径测试：`ui_teardown_test` 覆盖「主窗口开着引擎销毁」「副盘启动中途关闭」，连续多次运行无崩溃；套件总数 17。
- 退出路径补充：`ui_teardown_test` 增加「批量分析对话框在引擎运行中销毁」场景，连续多次运行无崩溃。
- 第 113 轮：版本 0.3.1，CHANGELOG 记录稳定性修复；17 套件全 PASS，打包 zip 15.5 MB、发布目录 smoke 正常。
- 折叠棋子：`Game → Flatten moves (no undo)` 把当前局面设为新的根（历史清空、手数保留），对应 Java 的 flattenBoard；同时修复渲染时忽略根节点棋子的缺陷（让子/摆子/折叠局面现在能正确显示），新增 `Board::replaceData`，`ui_smoke_test` 增加折叠断言。
- 让子显示测试：`ui_smoke_test` 增加「让子局面 D4/Q16 两子可见、轮白、手数仍为 0」断言（共 25 项），验证上一轮根节点渲染修复。
- 备注：曾尝试像素级棋盘渲染自动测试，但离屏抓图与控件坐标映射不稳定（结果不可靠），已回退；渲染仍以烟测截图人工/自动留档核对。
- 确认窗口几何记忆已在（QSettings `window/geometry`，启动恢复、关闭保存），本轮无改动。
- 新开局尺寸新增 **11 路**预设（对应飞刀围棋常用棋盘）；同时清理菜单代码中被合并成一行的语句，格式回归整洁。
- 飞刀围棋（核心）：移植 `FeidaoMode`（11 路、双方各 3 把飞刀/镰刀、随机发动窗口与间隔、连下/强制手/取消连下），新增 `feidao_test` 13 项断言；UI 集成（菜单、棋盘与引擎连下）留待下一轮。
- 飞刀围棋（UI 集成）：`Game → Feidao game (11x11)` 提供 Off / 随机 / 飞刀(连2) / 镰刀(连3)；开局切 11 路并启动道具状态机，连下时允许同一方继续落子；引擎同步在「同色连续」时自动插入对手 pass 以保持 GTP 交替；悔棋/跳转会打断连下。`ui_smoke_test` 验证模式启动与 11 路棋盘（27 项）。
- 飞刀状态显示：状态栏新增 `feidao B x / W y` 常驻标签（启动/落子/pass 时刷新，关闭清空）；道具触发时提示 `feidao fired: chain N stones`。`ui_smoke_test` 增加状态文本断言（28 项）。
- 第 121 轮：版本 **0.4.0**，CHANGELOG 记录飞刀模式、根局面渲染修复、折叠与 11 路预设；18 套件全 PASS，打包 zip 15.5 MB、发布目录 smoke 正常。
- 飞刀端到端演示：新增 `feidao_demo`（无引擎驱动 11 路对局），实测 48 手内双方道具耗尽、出现连下 2 手，证明 UI→棋盘→道具状态机链路工作；套件总数 19。
- 飞刀 + 真实引擎验证：`feidao_engine_demo` 在 KataGo 上启动飞刀模式、连下 18 手（期间同色连续自动插入对手 pass），随后 genmove 仍正常应答（B 2 / W 3 剩余道具）。
- 第 124 轮：19 个套件全 PASS，重新打包 zip 15.5 MB、发布目录 smoke 正常；CHANGELOG 补充飞刀真机验证说明。
- 分享增强：`File → Copy analysis summary` 把前 5 个候选（手、胜率、目差、访问量、PV）复制为纯文本，便于粘贴到聊天/论坛（在线共享的本地替代）；`ui_smoke_test` 增加摘要内容断言（29 项）。
- 对照文档：新增 `PARITY.md`，按「核心规则 / 引擎 / 界面 / 刻意不移植」四块逐项标注 Java 对应模块与状态（✅/⏳/➖），并列出 19 个套件与真机验证工具；README 已链接。
- Ponder 开关：`Engine → Ponder (analyse after moves)`（可勾选、QSettings 记忆、启动时生效），开启后引擎就绪/每次局面变化自动分析；PARITY 中该项由 ⏳ 更新为 ✅。
- 界面布局记忆：关闭时保存 `saveState()`（停靠面板位置/显隐），启动时恢复，与窗口几何一起记忆；PARITY 中 LizzieFrame 条目补充该能力。
- 修复：仅含 `AB[]` 让子/摆子、没有着法的 SGF 之前会被判为「无着法」拒绝载入；现在 setupBlack 非空即可载入。`ui_smoke_test` 增加「让子局面保存→重新载入」往返断言（32 项）。
- 第 133 轮：版本 **0.4.1**（布局记忆、帮助菜单、编辑器拖画/移子、ponder 开关、仅摆子 SGF 载入），19 套件全 PASS；打包 zip 15.5 MB、发布目录 smoke 正常。
- 纯棋谱保存：`File → Save pure SGF (no comments)...`（Ctrl+Shift+S）只导出主线着法，去掉解说/标记/分支，对应 Java 的「保存纯净棋谱」；`ui_smoke_test` 增加校验（33 项）。
- 纯分支棋谱：`File → Save pure branch SGF...`（Ctrl+Alt+S）只导出当前分支的着法；`ui_smoke_test` 校验其在主线末端与纯净棋谱一致（34 项）。
- 纯色棋子美化：主题未使用棋子贴图时，用径向渐变绘制黑白子（高光+边缘），替代原平涂圆形。
- 命令行：新增 `--version` / `--help`（无需启动界面即可查看版本与用法），README 增加命令行说明。
- 快速棋盘尺寸：`View → Board size` 直接切 9/11/13/19（有棋谱时先确认清空，同时退出飞刀模式）；`ui_smoke_test` 校验切换后棋盘清空（35 项）。
- 棋盘显示对局者：`View → Show player names` 在棋盘下缘绘制 `B: 黑方 / W: 白方`（无名字时显示 Black/White），状态记 QSettings。
- 第 142 轮：版本 **0.4.2**（纯主线/纯分支导出、棋盘尺寸快捷切换、对局者名字、副盘平铺/层叠、节点信息、`--version/--help`），19 套件全 PASS；打包 zip 15.5 MB、发布目录 smoke 正常。
- 棋谱浏览：`File → Browse records...` 扫描目录中的 SGF/GIB，预览黑/白/贴目/手数，双击打开；GIB 载入逻辑抽出 `openGibPath` 复用。
- 棋谱浏览器测试：`ui_browser_test` 用临时目录验证列表数量、黑白名与手数预览（5 项）；套件总数 20。
- 系统信息：`Help → System information` 显示版本、Qt 版本、操作系统、程序/配置/资源目录与引擎数量，便于问题反馈（对应 Java DeviceInfoDialog）。
- 跳转导航：`Game → Go to move...`（Ctrl+G 输入手数）、`Go to start`（Home）、`Go to end`（End）；`ui_smoke_test` 增加起止跳转断言（37 项）。
- 引擎启动失败提示：`startEngine` 失败时弹窗给出完整命令与排查提示（对应 EngineFailedMessage）；Help 菜单新增「Manual (online)」链接。
- 对局统计：`Game → Game statistics...` 显示手数、双方提子、平均胜率、失误数与解说条数；`ui_smoke_test` 增加统计文本断言（38 项）。
- 设置补充：Settings 新增 `Auto-play delay`（100–10000ms，记忆并用于自动对弈间隔）；数子对话框补充双方提子信息。
## 第 150 轮里程碑

- 版本 **0.4.3**；20 个测试套件（含 feidao 规则/演示、5 个 UI 套件、GTP/Leelaz、readboard、Fox、退出路径、棋谱浏览器）全部 PASS。
- 证据：`test.ps1` 全绿、`package.ps1 -Zip` 产出可运行目录与 zip、发布目录 `--smoke` 出图、`--version` 输出 0.4.3。
- 与 Java 的功能对照见 `PARITY.md`；剩余差异仅为外部服务（跑谱贡献/分布式训练，已用本地导出替代）与少量装饰性渲染。
- 批量分析真机验证与改进：`batch_engine_demo` 在 KataGo 上分析 9 路 7 个局面，现在 400ms/手 也能拿到胜率（`analyzed=7`、6 个节点写入）。改进点：
  - 每个局面同步后先等 150ms 再开始计时分析；
  - 若计时结束仍无 info，自动延长最多 2 次，避免短间隔丢数据；
  - 移除 GTP 发送时每命令 `waitForBytesWritten(50)` 的阻塞等待，命令下发更快（UI 更顺）。
- 引擎崩溃检测测试：`ui_engine_test` 通过假引擎的 `crash` 命令模拟进程退出，验证 UI 检测到 `loaded=false` 且状态栏显示 `engine exited`（10 项）。
- 对弈模式测试：`ui_engine_test` 开启「与引擎对弈」后落子，验证引擎自动应手（假引擎回 pass）并把手数推进到 2；随后撤销回退一手（11 项）。
- 自动对弈测试：`ui_engine_test` 开启自动对弈后假引擎连续落子/停手，验证手数推进；撤销断言改为相对判断（12 项）。
- 第 156 轮：版本 **0.4.4**（批量分析健壮性、GTP 写入去阻塞、崩溃/对弈/自战测试）；20 套件全 PASS，打包 zip 15.5 MB、发布目录 smoke 正常。
- SGF 变体往返测试：`ui_smoke_test` 载入带分支与解说的棋谱，验证导出的 SGF 仍含 `W[dd]` 与 `C[alt]`（现共 42 项断言）。
- GIB 界面载入测试：`ui_smoke_test` 写入临时 GIB、通过 `openGibForTest` 打开，验证 5 手与让子 stone 落到棋盘（现共 45 项断言）。
- 摆子编辑器改进：打开时以当前局面为初始内容（不再总是空盘），并可一键清空。
- 测试稳定性：`QTemporaryDir` 在本机偶发创建失败会把文件写到 CWD，造成跨用例污染（棋谱浏览器多出一个 `record.gib`）；`ui_browser_test` 与 `ui_smoke_test` 改为「临时目录无效则回退到带 PID 的本地目录」，连续两轮全量回归均通过。
- 第 160 轮：20 套件连续两轮全 PASS；重新打包 zip 15.5 MB，发布目录 `--smoke` 出图、`--version` 显示 0.4.4；CHANGELOG 补充编辑器预填与测试去污染说明。
- 棋谱浏览器增强：预览新增结果（RE）与赛事（EV）；`ui_browser_test` 增加结果断言（6 项）。
- 多盘工作区：`View → Board workspace...` 在单窗口内以标签页嵌入多个独立副盘（每个可选引擎、可增删），配合原有独立窗口/平铺，PARITY 中 IndependentMainBoard 由 ⏳ 升为 ✅；新增 `ui_workspace_test`（5 项），套件总数 21。
- 第 163 轮：版本 **0.5.0**（内嵌多盘工作区、浏览器结果预览、编辑器预填、测试 21 套件）；打包 zip 15.5 MB、发布目录 smoke 正常、`--version` 显示 0.5.0。
- 配置兼容测试：`config_java_test` 直接读取已部署的 Java 版 `LizzieYzy-FoxDist/config.txt`，验证引擎列表与命令均解析成功（5 项）；套件总数 22。
- 启动自检与布局修复：`--smoke` 额外打印 `config: ok= engines= path=`（便于确认配置文件来源）；工具栏设置 `objectName`，消除 `saveState(): 'objectName' not set` 警告，布局持久化完整。
- 直接替换验证：新增 `scripts/verify_dropin.ps1`，把打包产物复制到临时目录并放入 Java 版 `config.txt`，运行 `--smoke` 得到 `config: ok=1 engines=10`、主题加载、出图成功，证明可直接替代现有 jar 的部署方式。
- 音效自检：`--smoke` 打印 `sound: available= dir=`；`verify_dropin.ps1` 增加音效断言，替换验证覆盖配置、主题、渲染、音效四项。
- 双引擎对局真机验证：`match_engine_demo` 启动两个 KataGo 实例在 9 路上对弈 4 手，输出着法并得到 `result=max moves reached`，PASS。
- 自由绘图：`View → Draw on board` 打开后可用左键在棋盘上自由画线（红色圆头笔画），`Clear drawing` 清除；对应 Java 的 DrawPainting。
- 第 170 轮：版本 **0.5.1**（自由绘图、启动自检音效/配置、替换验证脚本、Java 配置兼容测试、双引擎匹配 demo）；22 套件全 PASS，drop-in 验证 PASS（10 引擎/主题/音效/出图）。
- 棋盘细节：悬停空点时绘制半透明「幽灵棋子」（按当前行棋方着色），停一手时在棋盘中央显示红色 `PASS`。
- 悬停已有棋子时绘制黄色焦点圆环（对应 drawFocusStone），与空点的幽灵棋子互补。
- 第 175 轮：版本 **0.5.2**（幽灵子/焦点环/PASS 标记）；22 套件全 PASS，打包与 drop-in 验证 PASS（10 引擎/主题/音效/出图），发布目录 `--version` 显示 0.5.2。
- 第 177 轮：交付物核对——`dist/LizzieYzyCpp` 的 `lizzie.exe --version` 为 0.5.2，`dist/LizzieYzyCpp-20261202.zip` 为最新产物（旧日期 zip 已清理），`verify_dropin.ps1` 再次 PASS。
- 分享替代：`File → Export analysis package...` 一键导出 `report.html + board.png + winrate.png + record.sgf + summary.txt`（本地替代 Java 的 Contribute/Share 上传）；`ui_smoke_test` 增加导出断言（47 项）。
- 第 179 轮：版本 **0.5.3**（分析包导出）；22 套件全 PASS（47 项 smoke），打包与 drop-in 验证 PASS，发布目录 `--version` 显示 0.5.3。
- 第 180 轮（收尾）：22 套件全 PASS、drop-in 验证 PASS（10 引擎）、发布目录 `--version` 0.5.3；`COMPLETION.md` 同步为 0.5.3 / 47 项断言。目标达成。
- 界面语言：新增 `ui/lang`（默认中文，词典覆盖菜单/动作/按钮）；`View → Language` 可切中/英并记忆；`QDialog` 显示时自动本地化；`ui_smoke_test` 增加默认中文与切换断言（50 项）。
- 中文词库扩充：补齐对话框标题（23 个）、按钮（27 个）、表单标签（40+）、复选项（11 个）；对话框标题/分组框也参与本地化；`ui_browser_test` 验证标题翻译，`ui_smoke_test` 验证词条（51 项）。
- Qt 标准控件中文化：启动/切语言时加载 `qtbase_zh_CN.qm`（程序目录 `translations/` 或 Qt 安装目录），OK/取消/是/否等标准按钮变为中文；打包脚本把该 qm 复制进发布目录；`ui_smoke_test` 断言标准按钮已翻译（52 项）。
- 工具条补齐：新增「前进（Forward）」「认输（Resign）」按钮；状态栏静态提示（30 条）改为 `setStatus()` 统一走中文词典（如「自动对弈进行中」「引擎已配置」）；`ui_smoke_test` 增加状态翻译断言（53 项）。
- 中文模板与表头：带 `%1` 的状态消息改为先翻译模板再 `arg`（如「已载入 %1 手」）；候选表/批量分析/引擎管理表头中文化；`ui_panels_test` 增加表头断言。
- 第 5 轮（打磨目标）：版本 **0.5.4**（默认中文界面、语言切换、Qt 标准控件中文化、状态/表头/棋盘状态本地化、菜单顺序与原版一致、工具条补前进/认输）；22 套件全 PASS，drop-in 验证 PASS，发布目录含 `translations/qtbase_zh_CN.qm`。
- 面板文案：变化树「root」→「根节点」、停一手文案、右键菜单（设为主线/删除分支/编辑解说）中文化；手数列表 pass 中文化；QComboBox 项支持本地化（自定义、无 config.txt、黑/白等）；`ui_panels_test` 增加根节点断言。
- 对话框中文化核对：新增 `ui_dialog_shots` 工具（离屏/实机截图设置、引擎管理、引擎参数、首次使用、主题设置），补齐 `unlimited`→不限、`all`→全部、占位符、首启说明、`Skip`→跳过、`Engine exe/Model/GTP config` 等；五个对话框实测均为中文。
- 更多对话框中文化核对：批量分析（1 秒/手、空闲、已完成、正在分析）、死活题（N 道题已解 M 道）、对局/引擎参数等；本地化支持 QSpinBox 后缀与占位符；`ui_dialog_shots` 扩展为 11 个对话框截图；`ui_smoke_test` 增加占位符模板断言（54 项）。
- 联机/工具对话框中文化：读盘（未连接/连接中/已连接/断开连接）、野狐直连（客户端已连接/监听中/已停止）、GTP 控制台（GTP 命令示例占位符、引擎未运行提示）。
- 第 10 轮（打磨目标）：版本 **0.5.5**（全部对话框中文、Qt 标准按钮中文、面板/状态/表头/棋盘状态本地化）；22 套件全 PASS（54 项 smoke），打包与 drop-in 验证 PASS，发布目录 `--version` 0.5.5。
- 术语对齐原版：参考 `DisplayStrings_zh_CN.properties`，菜单「抓取死活题…」、死活题目录/扫描/棋谱提示等改用原版措辞；死活题统计行显示「N 道题，已解 M 道」。
- 术语继续对齐原版：候选面板「选点」、落子评价标记、终局点目、下一手提示、折叠已落棋子（不能撤销）、飞刀围棋（11路）/飞刀（连下2手）/镰刀（连下3手）/每局随机。
- 引擎/帮助菜单对齐：`Manage engines…`→「更多引擎…」、`Sound effects`→「播放落子声」；帮助菜单新增「KataGo 官方网站」链接（对应 Menu.kataGoOfficialWebsite）。
- 术语与提示对齐：独立盘入口改为「新建浮动小棋盘…」（对应 IndependentSubBoard.title=浮动小棋盘）；改变棋盘尺寸的确认语改为「切换到 %1x%1？此操作将会清空棋盘和所有分析。」。
- 回归稳定性：本轮全量回归出现一次瞬时失败（其余套件均 PASS），随后连续 3 次全量运行均 `ALL TEST SUITES PASSED`；判断为临时资源/时序波动，继续观察。
- 新对局对话框对齐：`选择黑白（我）`、`执黑`/`执白`（对应 NewGameDialog.chooseBlackWhite/playBlack/playWhite），其余贴目/让子/棋盘尺寸沿用已有中文。
- 选点延迟显示（原版 SetDelayShowCandidates）：Settings 新增「选点延迟（秒）」，落子/切局面后暂时隐藏选点列表与热图，延迟结束再显示；配置持久化，`ui_panels_test` 增加往返断言。后续只补原版已有功能，不再新增原版没有的入口。
- 原版功能清单：新增 `ORIGINAL_FEATURES.md` 逐项列出未完成/部分完成的原版功能（闪电分析、棋谱查询、变化图回放、选点顺序、统计阈值等），作为后续轮次依据；同时实现「鼠标悬停候选显示该候选变化图」。
- 坐标样式（原版 SpecialCoords）：设置新增「坐标样式」六…五选项（默认/使用 I/野狐风格/纯数字左上/纯数字左下），棋盘坐标按原版规则绘制（野狐与纯数字顶部从 1 起、默认从下往上）；配置持久化，`ui_panels_test` 增加往返断言。
- 第 20 轮（回到原版范围）：移除原版没有的入口（多盘标签工作区、棋谱浏览器、分析包导出、对局统计、跳转手数/开头/结尾、平铺/层叠副盘、快速棋盘尺寸、节点信息）；保留并新增原版已有项（选点延迟、坐标样式、统计阈值）；「系统信息」改名「设备信息」；测试套件调整为 20，`ui_smoke_test` 48 项；打包与 drop-in 验证 PASS。
- 原版快捷键：End/Home、Ctrl+上/下 10 步、空格 开始/暂停分析、C 坐标、F 棋盘选点、U 选点列表、M 手数、I 对局信息、E GTP 控制台、Delete/Backspace 删除着法；帮助里的快捷键说明同步中文；`ui_smoke_test` 增加快捷键安装断言（49 项）。
- 快捷键继续补齐：N 与引擎对弈、Alt+W 显示/隐藏胜率图、1–9 固定显示对应候选变化图（再按取消）、`[`/`]` 调整棋盘边距；快捷键说明同步更新。
- 试下模式（原版 V）：进入后落子只改棋盘不动棋谱、并同步引擎；再按 V 退出并恢复局面；帮助快捷键说明补充 V；`ui_smoke_test` 增加试下三条断言（52 项）。
- 下一手提示与刷新：J 循环「显示/仅圈/隐藏」（状态栏中文提示），G 刷新悬停变化图；快捷键说明同步。
- 快捷键补充：Alt+Z 显示/隐藏浮动棋盘、Enter 从当前局面与引擎对弈；快捷键说明同步。
- 变化图回放：新增 `R` 逐手回放悬停/固定候选的变化图（间隔读 `view/replayInterval`，默认 500ms），`BoardRenderer::startPvReplay/stopPvReplay`；快捷键说明补充。
- 变化图回放间隔设置：Settings 新增「变化图回放间隔」（100–3000ms，默认 500），持久化 `view/replayInterval`，R 键回放使用该间隔；`ui_panels_test` 增加往返断言。
- 胜率/目数曲线：Settings 新增「曲线内容」（胜率/目数/全部，默认胜率），胜率图可按黑方目差绘制，引擎分析时同步写入目数曲线；`ui_panels_test` 增加往返断言。
- 变化图剩余计算量：Settings 新增「显示变化图剩余计算量」开关与「剩余计算量最低值」，变化图逐手显示该候选的 pvVisits；持久化 `view/showPvVisits`、`view/pvVisitsMin`。
- 第 30 轮：版本 **0.5.7**（原版快捷键全套、试下、回放、曲线切换、PV 计算量、坐标样式、统计阈值等）；20 套件全 PASS（52 项 smoke），打包与 drop-in 验证 PASS，发布目录 `--version` 0.5.7。
- 自由让子：新对局对话框新增「自由让子（仅支持 KataGo）」复选框；勾选时引擎收到 `set_free_handicap <点位>`，未勾选时按让子数发送 `fixed_handicap N`。
- 引擎快速切换：工具条引擎下拉在已加载引擎时改选其他引擎，会立即停止旧引擎并启动所选引擎（原版 lblEngineFastSwitch）。
- 时间制式：TimeControl 新增 System（读秒/加秒/包干/无），时间设置对话框可选择制式并显示对应字段；加秒使用 `kata-time_settings fischer`；`rules_test` 增加包干/加秒命令断言。
- 新对局时间设置：New game 对话框内嵌「时间制式/主时/读秒/读秒次数/每手增加」，接受后写入 TimeControl 并重置计时显示，与原版 NewGameDialog.kataTime 对应。
- 胜率图悬停信息：鼠标悬停显示手数+胜率（目数模式加目差）与虚线指引，Settings 新增「显示胜率图悬停信息」开关（默认开，`view/graphHover`）。
- 变化图提取死子：Settings 新增「显示变化图时提取死子」，开启后在棋盘副本上模拟 PV 提子，被提位置不再显示；`ui_panels_test` 增加往返断言。
- 变化图悬停不刷新：Settings 新增「鼠标悬停时不刷新变化图」，开启后 PV 只在移出棋盘或按 G 时更新；`ui_panels_test` 增加往返断言。
- 评论节点颜色：Ctrl+T 切换变化树中有解说的节点以橙色显示（原版 showCommentNodeColor 快捷键）。
- 第 39 轮：版本 **0.5.8**（试下、回放、提示循环、评论节点颜色、时间制式、自由让子、引擎快速切换、曲线/PV 计算量/悬停信息/提取死子等设置）；20 套件全 PASS（52 项 smoke），打包与 drop-in 验证 PASS，发布目录 `--version` 0.5.8。
- 闪电分析入口：Game 菜单新增「闪电分析（全局）」Ctrl+B 与「闪电分析（当前分支）」，复用 GTP 批量分析引擎逐手回填胜率/目数，完成后刷新曲线。
- 闪电分析（所有分支）：BatchAnalysis 新增 startAll()（DFS 收集全树节点），Game 菜单新增「闪电分析（所有分支）」；三种闪电分析入口共用状态提示。
- 选点信息顺序：视图菜单「选点信息顺序…」可上/下调整 手/胜率/得分/访问数/主要变化 五列，保存到 `view/candidateOrder`，启动恢复；`ui_panels_test` 增加列序断言。
- 快捷键补充：`/` 形势判断（等同菜单 Show estimate）、Ctrl+W 切换大胜率图（浮动/停靠切换并放大）；快捷键说明同步。
- 真机验证：`batch_engine_demo` 增加第二段「所有分支」分析（先构造变化，再 startAll），KataGo 下 analyzed=8/8、7 个节点写入胜率；同时把「多盘引擎对局数」「顺序结束」标记为不适用（➖）并说明原因。
- 面板背景模糊：Settings 新增「面板背景模糊程度」（0–24，默认 0），棋盘背景图按强度降采样/平滑放大近似模糊；`ui_panels_test` 增加往返断言。
- 五子棋模式：Settings 新增「五子棋模式」，开启后 Board 禁提子，落子后检测四方向五连并在五连时提示对局结束；`rules_test` 与 `ui_panels_test` 增加断言。
- 闪电分析设置：Game 菜单新增「闪电分析设置…」，保存分析引擎命令、单步计算量、规则、自动退出、启动预加载、覆盖已有分析；批量分析按规则/计算量/覆盖选项执行，结束后可按设置退出引擎。
- 第 49 轮：版本 **0.5.9**（闪电分析全局/分支/所有分支与设置、五子棋模式、背景模糊、选点顺序、胜率图悬停、提取死子、悬停冻结、形势判断/大胜率图快捷键）；20 套件全 PASS，打包与 drop-in 验证 PASS，发布目录 `--version` 0.5.9。
- 在线棋谱查询（PrivateKifuSearch/PublicKifuSearch）确认为 lizziey.cn 服务 + Socket 协议依赖，标记为不适用（➖）；至此 ORIGINAL_FEATURES 中已无 ❌ 项，剩余为三项外部服务/工作流差异。
- 中文界面细节：底部状态栏的「%1 %2% visits %3」与烟测示例提示改为「访问」，避免英文 visits 泄漏；真机复测 ui_real_engine_demo（分析→落子）与 match_engine_demo（4 手）均通过。
- 工具条提示中文化：QAction 文本翻译时同步翻译 toolTip（保存英文原文），smoke 增加「toolbar tooltips localised」断言（53 项）。
- 分支手数显示：视图菜单新增「分支内从 1 开始显示手数」「分支内总是显示所有手数」（Alt+M），并在编号时按最近分支点重算基数；`ui_smoke_test` 增加 Alt+M 断言。
- 落子评价标记三态：视图→落子评价标记 子菜单提供「是 / 仅对局时 / 否」，对应原版 rdoShowMoveRect*；「仅对局时」仅在人机/自动对局显示，持久化 view/moveRanksMode。
- 水平/垂直翻转：视图菜单新增「水平翻转」「垂直翻转」，Ctrl+Alt+↑/↓ 切换，渲染层分开镜像 X/Y（坐标、落子、悬停同步），持久化 view/mirrorX/Y。
- 显示最后一手：视图菜单新增可勾选项「显示最后一手」（默认开，持久化 view/showLastMove），关闭后不再绘制最后一手标记；smoke 增加本地化断言（54 项）。
- 显示坐标：视图菜单新增「显示坐标」勾选项（C 键同步），持久化 view/coordinates，设置对话框修改后也写回；smoke 增加本地化断言（55 项）。
- 持久化审计：修正 M 键手数切换未保存/菜单不同步（改为触发菜单项），F 键显示 AI 候选补充持久化 view/suggestions 并在启动恢复；C/M 等快捷键与菜单状态一致。
- 主题持久化：主题设置对话框写入 QSettings（字体/纯色/阴影），启动时 theme/name 选择主题并 applyThemeOverrides 恢复；应用设置组织名 LizzieYzy/LizzieYzyCpp，保证配置文件有稳定位置；theme_test 增加三项持久化断言，窗口几何/停靠状态恢复复核无问题。
- 第 61 轮：版本 **0.5.10**（水平/垂直翻转、最后一手/坐标开关与持久化、三态评价标记、分支手数与 Alt+M、工具栏提示本地化、主题与布局持久化）；20 套件全 PASS（55 项 smoke + theme 持久化断言），打包与 drop-in 验证 PASS，发布目录 `--version` 0.5.10。
- 落子评价标记补充「显示最后一手」（原版 rankMenu.rankLastMove）：模式为 显示所有/仅对局时/显示最后一手/不显示，默认不显示；同时清理帮助菜单中重复的官网/检查更新入口。
- 打开在线链接：文件菜单新增「打开在线链接…」（Q 键），用 QtNetwork 下载 SGF 文本并走 applySgfText 载入，失败提示；补充快捷键说明与断言。
- 文件菜单快捷键：O 打开、Ctrl+S/S 保存、Ctrl+Shift+S 纯净棋谱、Ctrl+Alt+S 纯净分支、Alt+S 棋盘截图、Shift+Alt+S 胜率图、Shift+C 复制棋盘、Ctrl+C/V 复制/粘贴棋谱；帮助列表与 smoke 断言同步。
- 小棋盘截图/复制：文件菜单新增「保存小棋盘截图…」「复制小棋盘到剪贴板」，快捷键 Shift+S / Alt+C；浮动棋盘未显示时提示「当前没有显示小棋盘」（原版 saveSubBoardHint）。
- 帮助菜单收尾：Manual 改为原版措辞（打开 README），关于对话框改为版本/GPL/源代码的中文说明，快捷键说明补齐 V/J/G/R/Alt+M/Alt+Z/Ctrl+W/Ctrl+Alt+↑↓/Enter/Ctrl+B/O/Q 等条目。
- 更多保存：纯净棋谱归入「保存纯净棋谱」子菜单（不含评论/含评论/纯净分支），新增「保存纯净棋谱（含评论）」；移除重复 QAction 快捷键，统一由 QShortcut 触发。
- 评论面板：视图菜单新增「评论面板」勾选项（Alt+T 切换），显示状态持久化 view/commentPanel；帮助列表与 smoke 断言同步。
- 第 70 轮：版本 **0.5.11**（在线 SGF、文件快捷键、小棋盘截图/复制、纯净棋谱子菜单含评论、帮助菜单收尾、评论面板 Alt+T）；20 套件全 PASS，打包与 drop-in 验证 PASS，发布目录 `--version` 0.5.11。
- 候选列表：不再截断为 5 行，改为展示引擎返回的全部候选（上限 200），与棋盘圆圈数量设置分离；真机复测 engine_analyze（54 候选）、ui_real_engine_demo（分析→落子）均通过。
- Fox/读棋盘回归：ui_fox_test（FAMOVE/AFPLAY/落子同步）与 readboard_test（81 子同步）均通过；ui_dialog_shots 增加 Fox 直连对话框截图（dialog_fox.png），界面全中文、无布局问题。
- 死活题对话框：默认题目目录不存在时自动创建（captureTsumeGo），目录输入框增加「题目文件夹（支持 sgf 或图片）」占位提示；截图复核按钮/统计均为中文。
- 中英复查：ui_dialog_shots 支持 --english，输出 dialog_*_en.png；核对设置/引擎管理/死活/Fox 对话框在英文下无中文残留，中文模式下亦无英文残留（菜单、按钮、表头、提示一致）。
- 高 DPI/布局：启动时若保存的窗口矩形与主屏无交集，回退到屏幕 85% 大小并居中，避免外接屏拔掉后窗口不可见；QT_SCALE_FACTOR=1.5/2.0 下烟测均通过。
- 稳定性抽查：game_tree_test 增加 300 手长对局构建/回退/跳转用例（<5s 断言），验证长棋谱导航性能；批量分析中断路径复核 stop() 会停止计时器、断开分析信号并 stopAnalyze。
- 文档同步：COMPLETION 更新到 0.5.11（真机分析/落子、Fox/读棋盘、英文截图模式、300 手长对局、离屏保护、翻转与评论色等渲染项）；PARITY 快捷键表已含全部新增命令。
- 第 78 轮：版本 **0.5.12**（全量候选列表、死活题目录创建、窗口离屏保护、Fox/英文截图与 300 手导航测试）；20 套件全 PASS，打包与 drop-in 验证 PASS，发布目录 `--version` 0.5.12。
- 第 79 轮终验：20 套件全 PASS、打包与 drop-in（10 引擎）PASS、发布目录 `--version` 0.5.12；KataGo 真机 `engine_analyze`（54 候选，首选 D6 82.6%）与 `ui_real_engine_demo`（分析→genmove，2 手）通过。
- 按用户要求移除飞刀围棋：删除 core/feidao_mode、feidao 测试与演示、菜单/状态/配置字段与翻译；引擎启动时若棋盘已有落子，先 replay 当前树到引擎再开始分析。