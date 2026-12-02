# 原版功能清单（对照用）

范围：Java 版 `DisplayStrings_zh_CN.properties` 与 GUI 类中可本地复现的功能。
只列**尚未完成**或**部分完成**的条目；已完成项见 `PARITY.md`。

| 原版功能 | 原版入口/键 | C++ 状态 | 说明 |
| --- | --- | --- | --- |
| 闪电分析（全局 Ctrl+B / 当前分支 / 所有分支） | `Menu.flashAnalyzeAllGame` 等 | ✅ | 三个入口均用 GTP 批量分析实现（全局 Ctrl+B、当前分支、所有分支）；独立 analysis 引擎设置未做 |
| 闪电分析设置 / 规则设置 | `AnalysisSettings`、`SetAnalysisRules` | ✅ | Game→闪电分析设置…：分析引擎命令（预加载用）、单步计算量、规则、自动退出、预加载、覆盖已有分析 |
| 棋谱查询（野狐在线） / 公开棋谱查询 | `PrivateKifuSearch`、`PublicKifuSearch`、`Menu.shareSearch` | ➖ | 依赖 lizzieyzy.cn 服务与 Socket 查询协议，未引入外部服务 |
| 变化图回放间隔 | `Menu.setReplayInterval`、`ConfigDialog2.lblVariationReplayInterval` | ✅ | 设置→变化图回放间隔（100–3000ms），R 键按该间隔逐手回放 |
| 鼠标悬停显示变化图（含不刷新） | `Menu.showVariationOnMouse`、`noRefreshOnMouse` | ✅ | 悬停切换候选 PV；可选「不刷新」（G 刷新） |
| 选点延迟显示 | `SetDelayShowCandidates` | ✅ | 本轮前已完成 |
| 选点信息显示顺序自定义 | `SuggestionInfoOrderSettings`、`Menu.customInfoOrdr` | ✅ | 视图→选点信息顺序…，上下移动五列并持久化 |
| 统计阈值（胜率/目数波动） | `StatisticsThreshold` | ✅ | 设置→胜率阈值/目数阈值，用于落子评价与失误统计 |
| 坐标样式（默认/含 I/野狐/纯数字） | `ConfigDialog2.SpecialCoords*` | ✅ | 设置→坐标样式：默认/使用I/野狐/纯数字（左上/左下） |
| 显示变化图剩余计算量 / 最低值 | `lblShowPvVisits`、`lblPvVisitsLimit` | ✅ | 设置开关+最低值，变化图石头上显示对应 pvVisits |
| 显示胜率/目数曲线（胜率/目数/全部） | `lblShowWinRateOrScoreLeadLine` | ✅ | 设置→曲线内容（胜率/目数/全部），目数曲线按黑方目差绘制 |
| 面板背景模糊程度 | `lblBackgroundFilter` | ✅ | 设置→面板背景模糊程度；棋盘背景图按强度降采样近似模糊 |
| 引擎快速切换 | `lblEngineFastSwitch` | ✅ | 工具条下拉切换引擎时自动停止旧引擎并启动所选引擎 |
| 多盘引擎对局数 | `Menu.changeEngineGameNumbers` | ➖ | 原版针对多盘引擎循环对局；本实现多盘为独立副盘、各自启停，不适用统一对局数 |
| 顺序结束（延迟） | `ContributeSettings.lblEnableSlowShutdown` | ➖ | 分布式跑谱附属功能，未引入在线跑谱 |
| 自由让子（KataGo） | `NewGameDialog.useFreeHandicap` | ✅ | 新对局对话框勾选后使用 set_free_handicap，否则 fixed_handicap |
| 时间设置（读秒/加秒/包干/每手增加） | `NewGameDialog.kataTime.*`、`AdvanceTimeSettings` | ✅ | 新对局与 Game→时间设置均可选 读秒制/加秒制/包干制/不使用，含每手增加 |
| 五子棋模式 | `ConfigDialog2.lblGomoku` | ✅ | 设置→五子棋模式：禁提子、五连判胜并提示 |
| 胜率图鼠标悬停信息 | `lblShowMouseOverWinrateGraph` | ✅ | 悬停显示手数/胜率/目数虚线指引，可在设置关闭 |
| 变化图提取死子 | `lblVariationRemoveDeadChain` | ✅ | 设置开关；变化图在棋盘副本上模拟 PV，被提掉的位置不再显示 |

## 约定

- 只新增上表（或 `PARITY.md`）中**原版存在**的功能，不再另造入口。
- 在线服务类（跑谱贡献、分布式训练、野狐棋谱查询）保持 💬 说明，不引入私有服务依赖。
