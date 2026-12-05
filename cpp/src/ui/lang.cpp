#include "ui/lang.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QRegularExpression>
#include <QLineEdit>
#include <QAbstractSpinBox>
#include <QSpinBox>
#include <QDialog>
#include <QDockWidget>
#include <QEvent>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTranslator>
#include <QLibraryInfo>
#include <QWidget>

namespace lizzie::ui {

namespace {

constexpr auto kEnglishProperty = "_lizzie_en";

void translateAction(QAction* action, const QHash<QString, QString>& map, bool chinese) {
  if (!action) return;
  QString source = action->property(kEnglishProperty).toString();
  if (source.isEmpty()) {
    source = action->text();
    if (source.isEmpty()) return;
    action->setProperty(kEnglishProperty, source);
  }
  action->setText(chinese ? map.value(source, source) : source);
  if (!action->toolTip().isEmpty()) {
    QString tipSource = action->property("_lizzie_en_tip").toString();
    if (tipSource.isEmpty()) {
      tipSource = action->toolTip();
      action->setProperty("_lizzie_en_tip", tipSource);
    }
    action->setToolTip(chinese ? map.value(tipSource, tipSource) : tipSource);
  }
}

template <typename T>
void translateTextWidget(T* widget, const QHash<QString, QString>& map, bool chinese) {
  if (!widget) return;
  const QString object = widget->objectName();
  if (object.startsWith(QStringLiteral("status"))) return;
  QString source = widget->property(kEnglishProperty).toString();
  if (source.isEmpty()) {
    source = widget->text();
    if (source.isEmpty() ||
        QRegularExpression(QStringLiteral("%\\d")).match(source).hasMatch()) {
      return;
    }
    widget->setProperty(kEnglishProperty, source);
  }
  widget->setText(chinese ? map.value(source, source) : source);
}

void translateWindowTitle(QWidget* widget, const QHash<QString, QString>& map, bool chinese) {
  if (!widget) return;
  QString source = widget->property(kEnglishProperty).toString();
  if (source.isEmpty()) {
    source = widget->windowTitle();
    if (source.isEmpty()) return;
    widget->setProperty(kEnglishProperty, source);
  }
  widget->setWindowTitle(chinese ? map.value(source, source) : source);
}

void translateGroupBox(QGroupBox* group, const QHash<QString, QString>& map, bool chinese) {
  if (!group) return;
  QString source = group->property(kEnglishProperty).toString();
  if (source.isEmpty()) {
    source = group->title();
    if (source.isEmpty()) return;
    group->setProperty(kEnglishProperty, source);
  }
  group->setTitle(chinese ? map.value(source, source) : source);
}

void translatePlaceholder(QLineEdit* edit, const QHash<QString, QString>& map, bool chinese) {
  if (!edit) return;
  QString source = edit->property(kEnglishProperty).toString();
  if (source.isEmpty()) {
    source = edit->placeholderText();
    if (source.isEmpty()) return;
    edit->setProperty(kEnglishProperty, source);
  }
  edit->setPlaceholderText(chinese ? map.value(source, source) : source);
}

void translateSpinSpecial(QAbstractSpinBox* spin, const QHash<QString, QString>& map, bool chinese) {
  if (!spin) return;
  QString source = spin->property(kEnglishProperty).toString();
  if (!source.isEmpty() || !spin->specialValueText().isEmpty()) {
    if (source.isEmpty()) {
      source = spin->specialValueText();
      spin->setProperty(kEnglishProperty, source);
    }
    spin->setSpecialValueText(chinese ? map.value(source, source) : source);
  }
  auto* numberSpin = qobject_cast<QSpinBox*>(spin);
  if (!numberSpin) return;
  const QByteArray suffixKey = QByteArray(kEnglishProperty) + "_suffix";
  QString suffix = numberSpin->property(suffixKey.constData()).toString();
  if (suffix.isEmpty() && !numberSpin->suffix().isEmpty()) {
    suffix = numberSpin->suffix();
    numberSpin->setProperty(suffixKey.constData(), suffix);
  }
  if (!suffix.isEmpty()) {
    numberSpin->setSuffix(chinese ? map.value(suffix, suffix) : suffix);
  }
}

void translateCombo(QComboBox* combo, const QHash<QString, QString>& map, bool chinese) {
  if (!combo || combo->count() == 0) return;
  const QString srcKey = QString::fromLatin1(kEnglishProperty) + QStringLiteral("_combo_src");
  const QString appliedKey = QString::fromLatin1(kEnglishProperty) + QStringLiteral("_combo_applied");
  QStringList source = combo->property(srcKey.toUtf8().constData()).toStringList();
  QStringList applied = combo->property(appliedKey.toUtf8().constData()).toStringList();
  QStringList current;
  for (int i = 0; i < combo->count(); ++i) current << combo->itemText(i);
  if (source.size() != combo->count() || current != applied) {
    // Items changed at runtime (engine list); treat the current texts as source.
    source = current;
    combo->setProperty(srcKey.toUtf8().constData(), source);
  }
  for (int i = 0; i < combo->count() && i < source.size(); ++i) {
    const QString text = chinese ? map.value(source.at(i), source.at(i)) : source.at(i);
    combo->setItemText(i, text);
  }
  QStringList updated;
  for (int i = 0; i < combo->count(); ++i) updated << combo->itemText(i);
  combo->setProperty(appliedKey.toUtf8().constData(), updated);
}

void translateTableHeaders(QTableWidget* table, const QHash<QString, QString>& map, bool chinese) {
  if (!table) return;
  const QString key = QString::fromLatin1(kEnglishProperty) + QStringLiteral("_headers");
  QStringList source = table->property(key.toUtf8().constData()).toStringList();
  if (source.size() != table->columnCount()) {
    source.clear();
    for (int column = 0; column < table->columnCount(); ++column) {
      const QTableWidgetItem* item = table->horizontalHeaderItem(column);
      source << (item ? item->text() : QString());
    }
    table->setProperty(key.toUtf8().constData(), source);
  }
  for (int column = 0; column < table->columnCount() && column < source.size(); ++column) {
    if (source.at(column).isEmpty()) continue;
    const QString text = chinese ? map.value(source.at(column), source.at(column))
                                 : source.at(column);
    if (table->horizontalHeaderItem(column)) {
      table->horizontalHeaderItem(column)->setText(text);
    } else {
      table->setHorizontalHeaderItem(column, new QTableWidgetItem(text));
    }
  }
}

void translateDock(QDockWidget* dock, const QHash<QString, QString>& map, bool chinese) {
  if (!dock) return;
  QString source = dock->property(kEnglishProperty).toString();
  if (source.isEmpty()) {
    source = dock->windowTitle();
    if (source.isEmpty()) return;
    dock->setProperty(kEnglishProperty, source);
  }
  dock->setWindowTitle(chinese ? map.value(source, source) : source);
}

}  // namespace

Lang::Lang() {
  const QSettings settings;
  language_ = languageFromCode(settings.value(QStringLiteral("ui/language"), QStringLiteral("zh")).toString());

  zh_ = {
      {QStringLiteral("Pause"), QString::fromUtf8("暂停")},
      {QStringLiteral("Komi:"), QString::fromUtf8("贴目：")},
      {QStringLiteral("Aggression"), QString::fromUtf8("激进度")},
      {QStringLiteral("Breadth"), QString::fromUtf8("广度")},
      {QStringLiteral("Moves:"), QString::fromUtf8("选点：")},
      {QStringLiteral("Parameters"), QString::fromUtf8("参数")},
      {QStringLiteral("Board"), QString::fromUtf8("棋盘")},
      {QStringLiteral("Show policy"), QString::fromUtf8("显示策略")},
      {QStringLiteral("Custom modes"), QString::fromUtf8("自定义模式")},
      {QStringLiteral("Save custom mode 1"), QString::fromUtf8("保存自定义模式 1")},
      {QStringLiteral("Save custom mode 2"), QString::fromUtf8("保存自定义模式 2")},
      {QStringLiteral("Restore custom mode 1"), QString::fromUtf8("恢复自定义模式 1")},
      {QStringLiteral("Restore custom mode 2"), QString::fromUtf8("恢复自定义模式 2")},
      {QStringLiteral("Floating board mode"), QString::fromUtf8("浮动棋盘模式")},
      {QStringLiteral("Floating main board"), QString::fromUtf8("浮动主棋盘")},
      {QStringLiteral("Floating sub-board"), QString::fromUtf8("浮动小棋盘")},
      {QStringLiteral("Extra floating board"), QString::fromUtf8("额外浮动棋盘")},
      {QStringLiteral("Dual floating boards"), QString::fromUtf8("浮动双棋盘")},
      {QStringLiteral("Custom contents..."), QString::fromUtf8("自定义内容…")},
      {QStringLiteral("Toolbar contents"), QString::fromUtf8("工具栏内容")},
      {QStringLiteral("Engine match rounds..."), QString::fromUtf8("修改多盘引擎对局数…")},
      {QStringLiteral("Games per match"), QString::fromUtf8("每盘对局数")},
      {QStringLiteral("Variation panel max width..."), QString::fromUtf8("设置变化面板最大宽度…")},
      {QStringLiteral("Maximum width"), QString::fromUtf8("最大宽度")},
      {QStringLiteral("Visualised panel settings..."), QString::fromUtf8("可视化面板设置…")},
      {QStringLiteral("Show the candidate panel"), QString::fromUtf8("显示选点面板")},
      {QStringLiteral("Show the winrate graph"), QString::fromUtf8("显示胜率图")},
      {QStringLiteral("Rotate right"), QString::fromUtf8("向右旋转")},
      {QStringLiteral("Rotate left"), QString::fromUtf8("向左旋转")},
      {QStringLiteral("Load komi..."), QString::fromUtf8("载入贴目…")},
      {QStringLiteral("Exchange colours"), QString::fromUtf8("交换黑白")},
      {QStringLiteral("Save as..."), QString::fromUtf8("另存为…")},
      {QStringLiteral("Open URL..."), QString::fromUtf8("打开在线链接…")},
      {QStringLiteral("Stop auto analysis"), QString::fromUtf8("停止自动(批量)分析")},
      {QStringLiteral("Clear analysis (global)"), QString::fromUtf8("清除分析信息（全局）")},
      {QStringLiteral("Copy main board to clipboard"), QString::fromUtf8("复制主棋盘到剪贴板")},
      {QStringLiteral("Copy sub-board to clipboard"), QString::fromUtf8("复制小棋盘到剪贴板")},
      {QStringLiteral("Set as main branch"), QString::fromUtf8("设为主分支")},
      {QStringLiteral("Pure network"), QString::fromUtf8("纯网络")},
      {QStringLiteral("Toolbars"), QString::fromUtf8("工具栏")},
      {QStringLiteral("Top toolbar"), QString::fromUtf8("顶部工具栏")},
      {QStringLiteral("Bottom toolbar"), QString::fromUtf8("底部工具栏")},
      {QStringLiteral("KataGo settings"), QString::fromUtf8("KataGo 相关设置")},
      {QStringLiteral("Score display"), QString::fromUtf8("目数显示")},
      {QStringLiteral("Kata estimate"), QString::fromUtf8("Kata 评估")},
      {QStringLiteral("Jump to next branch"), QString::fromUtf8("跳转到下一分支")},
      {QStringLiteral("Read board options..."), QString::fromUtf8("棋盘同步工具选项…")},
      {QStringLiteral("Recognise the last move"), QString::fromUtf8("识别最后一手")},
      {QStringLiteral("Always go to the last move"), QString::fromUtf8("总是跳转到最后一手")},
      {QStringLiteral("Yike live"), QString::fromUtf8("弈客直播")},
      {QStringLiteral("Yike lobby"), QString::fromUtf8("弈客大厅")},
      {QStringLiteral("Fox kifu"), QString::fromUtf8("野狐棋谱")},
      {QStringLiteral("Add stones"), QString::fromUtf8("添加棋子")},
      {QStringLiteral("Add black stones"), QString::fromUtf8("添加黑子")},
      {QStringLiteral("Add white stones"), QString::fromUtf8("添加白子")},
      {QStringLiteral("Alternating moves"), QString::fromUtf8("交替落子")},
      {QStringLiteral("Undo delete"), QString::fromUtf8("撤销删除")},
      {QStringLiteral("Redo delete"), QString::fromUtf8("恢复删除")},
      {QStringLiteral("Set AI time..."), QString::fromUtf8("修改 AI 用时…")},
      {QStringLiteral("Stop engine game"), QString::fromUtf8("终止引擎对局")},
      {QStringLiteral("Pause / continue engine game"), QString::fromUtf8("暂停/继续引擎对局")},
      {QStringLiteral("Intervene engine game"), QString::fromUtf8("干预引擎对局")},
      {QStringLiteral("Reset interface position"), QString::fromUtf8("重置界面位置")},
      {QStringLiteral("Introduction"), QString::fromUtf8("简介")},
      {QStringLiteral("Batch analysis progress"), QString::fromUtf8("批量分析进度表")},
      {QStringLiteral("Automatic ladder completion"), QString::fromUtf8("自动补完征子")},
      {QStringLiteral("More save"), QString::fromUtf8("更多保存")},
      {QStringLiteral("Archive and load..."), QString::fromUtf8("存档与读档…")},
      {QStringLiteral("Restore auto-saved game"), QString::fromUtf8("恢复自动保存的棋谱")},
      {QStringLiteral("Main board position"), QString::fromUtf8("主棋盘/界面位置")},
      {QStringLiteral("Move left ([)"), QString::fromUtf8("左移 ([)")},
      {QStringLiteral("Move right (])"), QString::fromUtf8("右移 (])")},
      {QStringLiteral("Suggestion info"), QString::fromUtf8("选点信息")},
      {QStringLiteral("Replay interval..."), QString::fromUtf8("设置回放间隔…")},
      {QStringLiteral("Next move hint"), QString::fromUtf8("下一手提示")},
      {QStringLiteral("Hint: hidden"), QString::fromUtf8("隐藏提示")},
      {QStringLiteral("Hint: circle only"), QString::fromUtf8("仅圆圈提示")},
      {QStringLiteral("Hint: all candidates"), QString::fromUtf8("显示所有候选")},
      {QStringLiteral("Winrate graph settings"), QString::fromUtf8("胜率图设置")},
      {QStringLiteral("Winrate line"), QString::fromUtf8("显示胜率曲线")},
      {QStringLiteral("Score lead line"), QString::fromUtf8("显示目差曲线")},
      {QStringLiteral("Winrate and score"), QString::fromUtf8("胜率/目差双线")},
      {QStringLiteral("Interface mode"), QString::fromUtf8("界面模式")},
      {QStringLiteral("Default mode (Alt+1)"), QString::fromUtf8("默认模式 (Alt+1)")},
      {QStringLiteral("Classic mode (Alt+2)"), QString::fromUtf8("经典模式 (Alt+2)")},
      {QStringLiteral("Minimal mode (Alt+3)"), QString::fromUtf8("精简模式 (Alt+3)")},
      {QStringLiteral("Super hawk eye"), QString::fromUtf8("超级鹰眼")},
      {QStringLiteral("Clear Lizzie cache (global)"), QString::fromUtf8("清除 Lizzie 缓存（全局）")},
      {QStringLiteral("Initialise settings..."), QString::fromUtf8("初始化设置…")},
      {QStringLiteral("Interface font size..."), QString::fromUtf8("界面字体大小…")},
      {QStringLiteral("Interface appearance..."), QString::fromUtf8("界面外观…")},
      {QStringLiteral("Panels"), QString::fromUtf8("面板")},
      {QStringLiteral("Winrate graph"), QString::fromUtf8("胜率图")},
      {QStringLiteral("Move list"), QString::fromUtf8("手数列表")},
      {QStringLiteral("Automatically play"), QString::fromUtf8("自动播放")},
      {QStringLiteral("Main interface settings..."), QString::fromUtf8("主界面设置…")},
      {QStringLiteral("Start / stop analysis"), QString::fromUtf8("开始/停止分析")},
      {QStringLiteral("Auto analyse"), QString::fromUtf8("自动分析")},
      {QStringLiteral("Clear analysis (this move)"), QString::fromUtf8("清除分析信息（此手）")},
      {QStringLiteral("Return to main branch"), QString::fromUtf8("返回主分支")},
      {QStringLiteral("Jump to first move"), QString::fromUtf8("跳转到最前")},
      {QStringLiteral("Jump to last move"), QString::fromUtf8("跳转到最后")},
      {QStringLiteral("Delete move"), QString::fromUtf8("删除一手")},
      {QStringLiteral("Edit game info..."), QString::fromUtf8("编辑棋局信息…")},
      {QStringLiteral("Board size..."), QString::fromUtf8("设置棋盘大小…")},
      {QStringLiteral("Continue against AI"), QString::fromUtf8("人机续弈")},
      {QStringLiteral("Continue as Black (AI White)"), QString::fromUtf8("续弈（我执黑，AI 执白）")},
      {QStringLiteral("Continue as White (AI Black)"), QString::fromUtf8("续弈（我执白，AI 执黑）")},
      {QStringLiteral("Stop human vs engine"), QString::fromUtf8("终止人机对局")},
      {QStringLiteral("Play best move"), QString::fromUtf8("让 AI 落子最佳一手")},
      {QStringLiteral("Engine rules (KataGo)"), QString::fromUtf8("引擎规则（KataGo）")},
      {QStringLiteral("Force quit"), QString::fromUtf8("强制退出")},
      // Menus
      {QStringLiteral("&File"), QString::fromUtf8("文件(&F)")},
      {QStringLiteral("&Game"), QString::fromUtf8("棋局(&G)")},
      {QStringLiteral("&View"), QString::fromUtf8("显示(&V)")},
      {QStringLiteral("&Analysis"), QString::fromUtf8("分析(&A)")},
      {QStringLiteral("New game"), QString::fromUtf8("新对局")},
      {QStringLiteral("Human vs engine (analyse mode)"), QString::fromUtf8("人机对弈（分析模式）")},
      {QStringLiteral("Human vs engine (genmove mode)"), QString::fromUtf8("人机对弈（Genmove 模式）")},
      {QStringLiteral("Engine vs engine"), QString::fromUtf8("引擎对局")},
      {QStringLiteral("&Edit"), QString::fromUtf8("编辑(&E)")},
      {QStringLiteral("&Sync"), QString::fromUtf8("同步(&S)")},
      {QStringLiteral("Sub-board"), QString::fromUtf8("小棋盘")},
      {QStringLiteral("Enlarge sub-board"), QString::fromUtf8("放大小棋盘")},
      {QStringLiteral("Sub-board settings..."), QString::fromUtf8("小棋盘设置…")},
      {QStringLiteral("Sub-board settings"), QString::fromUtf8("小棋盘设置")},
      {QStringLiteral("Show variations"), QString::fromUtf8("显示变化图")},
      {QStringLiteral("Show suggestions"), QString::fromUtf8("显示选点")},
      {QStringLiteral("Read board (simple)"), QString::fromUtf8("棋盘同步工具（简易版）")},
      {QStringLiteral("Sub-board"), QString::fromUtf8("小棋盘")},
      {QStringLiteral("Enlarge sub-board"), QString::fromUtf8("放大小棋盘")},
      {QStringLiteral("&Setup"), QString::fromUtf8("设置(&T)")},
      {QStringLiteral("Delete current move"), QString::fromUtf8("删除当前手")},
      {QStringLiteral("Game info..."), QString::fromUtf8("棋局信息…")},
      {QStringLiteral("&Engine"), QString::fromUtf8("引擎(&E)")},
      {QStringLiteral("&Help"), QString::fromUtf8("帮助(&H)")},
      {QStringLiteral("Recent"), QString::fromUtf8("最近打开")},
      {QStringLiteral("Rules"), QString::fromUtf8("规则")},
      {QStringLiteral("Markup"), QString::fromUtf8("标记")},
      {QStringLiteral("Board size"), QString::fromUtf8("棋盘尺寸")},
      {QStringLiteral("Engine colour"), QString::fromUtf8("引擎执色")},
      {QStringLiteral("Language"), QString::fromUtf8("语言")},
      {QStringLiteral("Chinese"), QString::fromUtf8("中文")},
      {QStringLiteral("English"), QString::fromUtf8("英文")},

      // Actions
      {QStringLiteral("(none)"), QString::fromUtf8("（无）")},
      {QStringLiteral("About"), QString::fromUtf8("关于")},
      {QStringLiteral("Always on top"), QString::fromUtf8("窗口置顶")},
      {QStringLiteral("Auto play (engine vs engine)"), QString::fromUtf8("自动对弈（引擎对引擎）")},
      {QStringLiteral("Auto-save games"), QString::fromUtf8("自动保存棋谱")},
      {QStringLiteral("Auto-sync sub-boards"), QString::fromUtf8("自动同步副盘")},
      {QStringLiteral("Back"), QString::fromUtf8("后退")},
      {QStringLiteral("Batch analysis (files)..."), QString::fromUtf8("批量分析（文件）…")},
      {QStringLiteral("Batch analysis..."), QString::fromUtf8("批量分析…")},
      {QStringLiteral("Flash analyse whole game"), QString::fromUtf8("闪电分析（全局）")},
      {QStringLiteral("Flash analyse current branch"), QString::fromUtf8("闪电分析（当前分支）")},
      {QStringLiteral("Flash analyse all branches"), QString::fromUtf8("闪电分析（所有分支）")},
      {QStringLiteral("Flash analysis settings..."), QString::fromUtf8("闪电分析设置…")},
      {QStringLiteral("Flash analysis settings"), QString::fromUtf8("闪电分析设置")},
      {QStringLiteral("Analysis engine command"), QString::fromUtf8("分析引擎命令")},
      {QStringLiteral("Exit the engine after the analysis"), QString::fromUtf8("分析结束后退出引擎")},
      {QStringLiteral("Preload the engine at startup"), QString::fromUtf8("启动时预加载引擎")},
      {QStringLiteral("Always overwrite existing analysis"), QString::fromUtf8("总是覆盖已有分析")},
      {QStringLiteral("flash analysis settings saved"), QString::fromUtf8("闪电分析设置已保存")},
      {QStringLiteral("flash analysis needs a loaded engine"), QString::fromUtf8("闪电分析需要先加载引擎")},
      {QStringLiteral("nothing to analyse"), QString::fromUtf8("没有可分析的着法")},
      {QStringLiteral("flash analysis %1/%2"), QString::fromUtf8("闪电分析 %1/%2")},
      {QStringLiteral("flash analysis finished (%1 positions)"),
       QString::fromUtf8("闪电分析完成（%1 个局面）")},
      {QStringLiteral("flash analysis starting..."), QString::fromUtf8("闪电分析开始…")},
      {QStringLiteral("Capture tsumego..."), QString::fromUtf8("抓取死活题…")},
      {QStringLiteral("Check for updates"), QString::fromUtf8("检查更新")},
      {QStringLiteral("Manual"), QString::fromUtf8("简介")},
      {QStringLiteral("LizzieYzy C++ port"), QString::fromUtf8("LizzieYzy C++ 移植版")},
      {QStringLiteral("Version"), QString::fromUtf8("版本")},
      {QStringLiteral("Source:"), QString::fromUtf8("源代码：")},
      {QStringLiteral("Clear board"), QString::fromUtf8("清空棋盘")},
      {QStringLiteral("Clear drawing"), QString::fromUtf8("清除绘图")},
      {QStringLiteral("Clear markups"), QString::fromUtf8("清除标记")},
      {QStringLiteral("Copy analysis summary"), QString::fromUtf8("复制分析摘要")},
      {QStringLiteral("Copy board image"), QString::fromUtf8("复制棋盘图")},
      {QStringLiteral("Copy SGF"), QString::fromUtf8("复制 SGF")},
      {QStringLiteral("Copy SGF to clipboard"), QString::fromUtf8("复制棋谱到剪贴板")},
      {QStringLiteral("Count score..."), QString::fromUtf8("终局点目…")},
      {QStringLiteral("Delete from here"), QString::fromUtf8("从此处删除")},
      {QStringLiteral("Draw on board"), QString::fromUtf8("棋盘绘图")},
      {QStringLiteral("Edit comment..."), QString::fromUtf8("编辑解说…")},
      {QStringLiteral("Engine match..."), QString::fromUtf8("引擎对局…")},
      {QStringLiteral("Engine parameters..."), QString::fromUtf8("引擎参数…")},
      {QStringLiteral("Engine PK (batch)..."), QString::fromUtf8("引擎 PK（批量）…")},
      {QStringLiteral("Export report (HTML)..."), QString::fromUtf8("导出报告（HTML）…")},
      {QStringLiteral("Flatten moves (no undo)"), QString::fromUtf8("折叠已落棋子（不能撤销）")},
      {QStringLiteral("Flip board"), QString::fromUtf8("翻转棋盘")},
      {QStringLiteral("Floating board"), QString::fromUtf8("浮动棋盘")},
      {QStringLiteral("Forward"), QString::fromUtf8("前进")},
      {QStringLiteral("Fox direct..."), QString::fromUtf8("野狐直连…")},
      {QStringLiteral("Full screen"), QString::fromUtf8("全屏")},
      {QStringLiteral("Game info..."), QString::fromUtf8("对局信息…")},
      {QStringLiteral("GTP console..."), QString::fromUtf8("GTP 控制台…")},
      {QStringLiteral("Hint (best move)"), QString::fromUtf8("下一手提示")},
      {QStringLiteral("Keyboard shortcuts"), QString::fromUtf8("键盘快捷键")},
      {QStringLiteral("Load engine..."), QString::fromUtf8("加载引擎…")},
      {QStringLiteral("Manage engines..."), QString::fromUtf8("更多引擎…")},
      {QStringLiteral("Manual (online)"), QString::fromUtf8("在线手册")},
      {QStringLiteral("KataGo website"), QString::fromUtf8("KataGo 官方网站")},
      {QStringLiteral("Left / Right   previous / next move"), QString::fromUtf8("左/右方向键  上一步/下一步")},
      {QStringLiteral("Up / Down   previous / next variation"), QString::fromUtf8("上/下方向键  上一个/下一个变化")},
      {QStringLiteral("End / Home   jump to the end / start"), QString::fromUtf8("End/Home  跳到末尾/开头")},
      {QStringLiteral("Ctrl+Up / Ctrl+Down   forward / back 10 moves"), QString::fromUtf8("Ctrl+上/下  前进/后退 10 步")},
      {QStringLiteral("Space   start / pause the analysis"), QString::fromUtf8("空格  开始/暂停分析")},
      {QStringLiteral("P   pass"), QString::fromUtf8("P  停一手")},
      {QStringLiteral("C   show / hide coordinates"), QString::fromUtf8("C  显示/隐藏坐标")},
      {QStringLiteral("M   show / hide move numbers"), QString::fromUtf8("M  显示/隐藏手数")},
      {QStringLiteral("U   show / hide the suggestion list"), QString::fromUtf8("U  显示/隐藏选点列表")},
      {QStringLiteral("F   show / hide AI suggestions on the board"), QString::fromUtf8("F  显示/隐藏棋盘上的 AI 选点")},
      {QStringLiteral("I   edit the game information"), QString::fromUtf8("I  编辑对局信息")},
      {QStringLiteral("E   GTP console"), QString::fromUtf8("E  GTP 控制台")},
      {QStringLiteral("Ctrl+T   show / hide comment node colours"),
       QString::fromUtf8("Ctrl+T  显示/隐藏评论节点颜色")},
      {QStringLiteral("comment node colours on"), QString::fromUtf8("评论节点颜色：开")},
      {QStringLiteral("comment node colours off"), QString::fromUtf8("评论节点颜色：关")},
      {QStringLiteral("N   play against the engine"), QString::fromUtf8("N  与引擎对弈")},
      {QStringLiteral("V   try-play (exit with V)"), QString::fromUtf8("V  试下（再按 V 退出）")},
      {QStringLiteral("J   next-move hint (full / circle / hidden)"), QString::fromUtf8("J  下一手提示（显示/仅圈/隐藏）")},
      {QStringLiteral("G   refresh the hovered variation"), QString::fromUtf8("G  刷新悬停变化图")},
      {QStringLiteral("R   replay the hovered variation"), QString::fromUtf8("R  回放悬停变化图")},
      {QStringLiteral("Q   open an SGF URL"), QString::fromUtf8("Q  打开在线棋谱链接")},
      {QStringLiteral("O   open SGF"), QString::fromUtf8("O  打开棋谱")},
      {QStringLiteral("Ctrl+S / S   save SGF"), QString::fromUtf8("Ctrl+S / S  保存棋谱")},
      {QStringLiteral("Ctrl+C / Ctrl+V   copy / paste SGF"),
       QString::fromUtf8("Ctrl+C / Ctrl+V  复制/粘贴棋谱")},
      {QStringLiteral("Alt+S   save board image"), QString::fromUtf8("Alt+S  保存棋盘截图")},
      {QStringLiteral("Shift+S   save sub-board image"), QString::fromUtf8("Shift+S  保存小棋盘截图")},
      {QStringLiteral("Alt+C   copy sub-board image"), QString::fromUtf8("Alt+C  复制小棋盘到剪贴板")},
      {QStringLiteral("Shift+C   copy board image"), QString::fromUtf8("Shift+C  复制棋盘到剪贴板")},
      {QStringLiteral("/   estimate the position"), QString::fromUtf8("/  形势判断")},
      {QStringLiteral("Alt+M   show all move numbers in the branch"),
       QString::fromUtf8("Alt+M  分支内显示所有手数")},
      {QStringLiteral("Ctrl+Alt+Up   flip horizontally"), QString::fromUtf8("Ctrl+Alt+↑  水平翻转")},
      {QStringLiteral("Ctrl+Alt+Down   flip vertically"), QString::fromUtf8("Ctrl+Alt+↓  垂直翻转")},
      {QStringLiteral("Show coordinates"), QString::fromUtf8("显示坐标")},
      {QStringLiteral("Show last move"), QString::fromUtf8("显示最后一手")},
      {QStringLiteral("Flip horizontally"), QString::fromUtf8("水平翻转")},
      {QStringLiteral("Flip vertically"), QString::fromUtf8("垂直翻转")},
      {QStringLiteral("Move numbers from 1 in branches"),
       QString::fromUtf8("分支内从 1 开始显示手数")},
      {QStringLiteral("Show all move numbers in branch"),
       QString::fromUtf8("分支内总是显示所有手数")},
      {QStringLiteral("Ctrl+W   toggle the large winrate graph"), QString::fromUtf8("Ctrl+W  切换大胜率图")},
      {QStringLiteral("Alt+Z   show / hide the floating board"), QString::fromUtf8("Alt+Z  显示/隐藏浮动棋盘")},
      {QStringLiteral("Enter   play against the engine from here"), QString::fromUtf8("Enter  从当前局面与引擎对弈")},
      {QStringLiteral("next move hint: hidden"), QString::fromUtf8("下一手提示：隐藏")},
      {QStringLiteral("next move hint: circle only"), QString::fromUtf8("下一手提示：仅圈")},
      {QStringLiteral("next move hint: full"), QString::fromUtf8("下一手提示：显示")},
      {QStringLiteral("try-play mode"), QString::fromUtf8("试下模式")},
      {QStringLiteral("try-play mode off"), QString::fromUtf8("退出试下")},
      {QStringLiteral("Alt+W   show / hide the winrate graph"), QString::fromUtf8("Alt+W  显示/隐藏胜率图")},
      {QStringLiteral("1-9   show the variation of the numbered candidate"),
       QString::fromUtf8("1-9  显示对应编号候选的变化图")},
      {QStringLiteral("[ / ]   adjust the board margin"), QString::fromUtf8("[ / ]  调整棋盘边距")},
      {QStringLiteral("Delete / Backspace   delete the current move"), QString::fromUtf8("Delete/Backspace  删除当前着法")},
      {QStringLiteral("Ctrl+Z   undo"), QString::fromUtf8("Ctrl+Z  撤销")},
      {QStringLiteral("Ctrl+N / O / S   new / open / save"), QString::fromUtf8("Ctrl+N/O/S  新对局/打开/保存")},
      {QStringLiteral("Ctrl+Q   count score"), QString::fromUtf8("Ctrl+Q  终局点目")},
      {QStringLiteral("Play black"), QString::fromUtf8("执黑")},
      {QStringLiteral("Play white"), QString::fromUtf8("执白")},
      {QStringLiteral("Change to %1x%1? This clears the board and all analysis."),
       QString::fromUtf8("切换到 %1x%1？此操作将会清空棋盘和所有分析。")},
      {QStringLiteral("Move numbers"), QString::fromUtf8("手数")},
      {QStringLiteral("Move quality marks"), QString::fromUtf8("落子评价标记")},
      {QStringLiteral("Always"), QString::fromUtf8("是")},
      {QStringLiteral("Only while playing"), QString::fromUtf8("仅对局时")},
      {QStringLiteral("Last move only"), QString::fromUtf8("显示最后一手")},
      {QStringLiteral("Never"), QString::fromUtf8("否")},
      {QStringLiteral("New game..."), QString::fromUtf8("新对局…")},
      {QStringLiteral("New independent board..."), QString::fromUtf8("新建浮动小棋盘…")},
      {QStringLiteral("Next variation"), QString::fromUtf8("下一个变化")},
      {QStringLiteral("Off"), QString::fromUtf8("关闭")},
      {QStringLiteral("Open engine folder"), QString::fromUtf8("打开引擎目录")},
      {QStringLiteral("Open GIB..."), QString::fromUtf8("打开 GIB…")},
      {QStringLiteral("Open last game on start"), QString::fromUtf8("启动时打开上次对局")},
      {QStringLiteral("Open save folder"), QString::fromUtf8("打开保存目录")},
      {QStringLiteral("Open SGF..."), QString::fromUtf8("打开棋谱…")},
      {QStringLiteral("Ownership heatmap"), QString::fromUtf8("所有权热图")},
      {QStringLiteral("Pass"), QString::fromUtf8("停一手")},
      {QStringLiteral("Paste SGF from clipboard"), QString::fromUtf8("从剪贴板粘贴棋谱")},
      {QStringLiteral("Play against engine"), QString::fromUtf8("与引擎对弈")},
      {QStringLiteral("Play here"), QString::fromUtf8("在此落子")},
      {QStringLiteral("Play move for side to move"), QString::fromUtf8("为当前方落子")},
      {QStringLiteral("Ponder (analyse after moves)"), QString::fromUtf8("后台思考（落子后分析）")},
      {QStringLiteral("Previous variation"), QString::fromUtf8("上一个变化")},
      {QStringLiteral("Promote current line"), QString::fromUtf8("提升当前变化为主线")},
      {QStringLiteral("Quit"), QString::fromUtf8("退出")},
      {QStringLiteral("Read board..."), QString::fromUtf8("棋盘同步工具…")},
      {QStringLiteral("Reload current game"), QString::fromUtf8("重新载入当前对局")},
      {QStringLiteral("Resign"), QString::fromUtf8("认输")},
      {QStringLiteral("Restart current engine"), QString::fromUtf8("重启当前引擎")},
      {QStringLiteral("Save board image..."), QString::fromUtf8("保存棋盘图片…")},
      {QStringLiteral("Save pure branch SGF..."), QString::fromUtf8("保存纯分支 SGF…")},
      {QStringLiteral("Save pure SGF"), QString::fromUtf8("保存纯净棋谱")},
      {QStringLiteral("Save pure SGF (no comments)..."), QString::fromUtf8("保存纯净棋谱（不含评论）…")},
      {QStringLiteral("Save pure SGF (with comments)..."), QString::fromUtf8("保存纯净棋谱（含评论）…")},
      {QStringLiteral("Save SGF..."), QString::fromUtf8("保存…")},
      {QStringLiteral("Save winrate graph..."), QString::fromUtf8("保存胜率图…")},
      {QStringLiteral("Set up position..."), QString::fromUtf8("设置局面…")},
      {QStringLiteral("Settings..."), QString::fromUtf8("综合设置…")},
      {QStringLiteral("Show estimate"), QString::fromUtf8("显示形势判断")},
      {QStringLiteral("Show player names"), QString::fromUtf8("显示对局者")},
      {QStringLiteral("Show principal variation"), QString::fromUtf8("显示主要变化")},
      {QStringLiteral("Shut down all engines"), QString::fromUtf8("关闭所有引擎")},
      {QStringLiteral("Sound effects"), QString::fromUtf8("播放落子声")},
      {QStringLiteral("Start clock"), QString::fromUtf8("开始计时")},
      {QStringLiteral("Start selected engine"), QString::fromUtf8("启动所选引擎")},
      {QStringLiteral("Sync position to sub-boards"), QString::fromUtf8("同步局面到副盘")},
      {QStringLiteral("Device info"), QString::fromUtf8("设备信息")},
      {QStringLiteral("Theme settings..."), QString::fromUtf8("主题设置…")},
      {QStringLiteral("Theme..."), QString::fromUtf8("主题…")},
      {QStringLiteral("Time settings..."), QString::fromUtf8("时间设置…")},
      {QStringLiteral("Tsumego..."), QString::fromUtf8("死活题…")},
      {QStringLiteral("Undo"), QString::fromUtf8("撤销")},
      {QStringLiteral("New"), QString::fromUtf8("新建")},
      {QStringLiteral("Open SGF"), QString::fromUtf8("打开棋谱")},
      {QStringLiteral("Save SGF"), QString::fromUtf8("保存棋谱")},
      {QStringLiteral("Zoom in"), QString::fromUtf8("放大")},
      {QStringLiteral("Zoom out"), QString::fromUtf8("缩小")},

      // Docks and panels
      {QStringLiteral("Game info"), QString::fromUtf8("对局信息")},
      {QStringLiteral("New game"), QString::fromUtf8("新对局")},
      {QStringLiteral("Time settings"), QString::fromUtf8("时间设置")},
      {QStringLiteral("Comment"), QString::fromUtf8("解说")},
      {QStringLiteral("Candidates"), QString::fromUtf8("选点")},
      {QStringLiteral("Moves"), QString::fromUtf8("手数")},
      {QStringLiteral("Variations"), QString::fromUtf8("变化")},
      {QStringLiteral("Winrate"), QString::fromUtf8("胜率")},

      // Common buttons and labels
      {QStringLiteral("OK"), QString::fromUtf8("确定")},
      {QStringLiteral("Cancel"), QString::fromUtf8("取消")},
      {QStringLiteral("Close"), QString::fromUtf8("关闭")},
      {QStringLiteral("Apply"), QString::fromUtf8("应用")},
      {QStringLiteral("Add"), QString::fromUtf8("添加")},
      {QStringLiteral("Remove"), QString::fromUtf8("删除")},
      {QStringLiteral("Refresh"), QString::fromUtf8("刷新")},
      {QStringLiteral("Browse..."), QString::fromUtf8("浏览…")},
      {QStringLiteral("Open"), QString::fromUtf8("打开")},
      {QStringLiteral("Save"), QString::fromUtf8("保存")},
      {QStringLiteral("Start"), QString::fromUtf8("开始")},
      {QStringLiteral("Stop"), QString::fromUtf8("停止")},
      {QStringLiteral("Yes"), QString::fromUtf8("是")},
      {QStringLiteral("No"), QString::fromUtf8("否")},
      {QStringLiteral("Reset"), QString::fromUtf8("重置")},
      {QStringLiteral("Clear"), QString::fromUtf8("清空")},
      {QStringLiteral("Copy"), QString::fromUtf8("复制")},
      {QStringLiteral("Close"), QString::fromUtf8("关闭")},

      // Status messages
      {QStringLiteral("analysis package exported"), QString::fromUtf8("分析包已导出")},
      {QStringLiteral("analysis summary copied"), QString::fromUtf8("分析摘要已复制")},
      {QStringLiteral("auto play finished (two passes)"), QString::fromUtf8("自动对弈结束（两次停手）")},
      {QStringLiteral("auto play running"), QString::fromUtf8("自动对弈进行中")},
      {QStringLiteral("auto play stopped"), QString::fromUtf8("自动对弈已停止")},
      {QStringLiteral("batch analysis starting..."), QString::fromUtf8("批量分析开始…")},
      {QStringLiteral("board synchronised from readboard"), QString::fromUtf8("局面已从读盘同步")},
      {QStringLiteral("clipboard is empty"), QString::fromUtf8("剪贴板为空")},
      {QStringLiteral("custom position set"), QString::fromUtf8("自定义局面已设置")},
      {QStringLiteral("drag on the board to capture"), QString::fromUtf8("在棋盘上拖动以框选")},
      {QStringLiteral("engine configured"), QString::fromUtf8("引擎已配置")},
      {QStringLiteral("engine parameters applied"), QString::fromUtf8("引擎参数已应用")},
      {QStringLiteral("engine resigned"), QString::fromUtf8("引擎认输")},
      {QStringLiteral("fox: AI turn (auto-play off) - press Engine move"),
       QString::fromUtf8("野狐：轮到 AI（自动对弈关闭）— 按“引擎落子”")},
      {QStringLiteral("fox: game ended"), QString::fromUtf8("野狐：对局结束")},
      {QStringLiteral("fox: no engine loaded"), QString::fromUtf8("野狐：未加载引擎")},
      {QStringLiteral("game info updated"), QString::fromUtf8("对局信息已更新")},
      {QStringLiteral("hint: analysing..."), QString::fromUtf8("提示：分析中…")},
      {QStringLiteral("hint: no analysis"), QString::fromUtf8("提示：暂无分析")},
      {QStringLiteral("loaded record from clipboard"), QString::fromUtf8("已从剪贴板载入棋谱")},
      {QStringLiteral("main line updated"), QString::fromUtf8("主线已更新")},
      {QStringLiteral("no analysis to copy"), QString::fromUtf8("没有可复制的分析")},
      {QStringLiteral("no independent board open"), QString::fromUtf8("未打开独立副盘")},
      {QStringLiteral("nothing to flatten"), QString::fromUtf8("没有可压平的着法")},
      {QStringLiteral("position pulled from sub-board"), QString::fromUtf8("局面已从副盘拉取")},
      {QStringLiteral("set a time control first"), QString::fromUtf8("请先设置时间规则")},
      {QStringLiteral("SGF copied to clipboard"), QString::fromUtf8("SGF 已复制到剪贴板")},
      {QStringLiteral("time out"), QString::fromUtf8("超时")},
      {QStringLiteral("auto-saved %1"), QString::fromUtf8("已自动保存 %1")},
      {QStringLiteral("batch analysis %1/%2"), QString::fromUtf8("批量分析 %1/%2")},
      {QStringLiteral("board size %1x%1"), QString::fromUtf8("棋盘尺寸 %1x%1")},
      {QStringLiteral("fox: %1x%1, komi %2"), QString::fromUtf8("野狐：%1x%1，贴目 %2")},
      {QStringLiteral("hint: %1 (%2%)"), QString::fromUtf8("提示：%1（%2%）")},
      {QStringLiteral("loaded %1 moves"), QString::fromUtf8("已载入 %1 手")},
      {QStringLiteral("loaded GIB: %1 moves"), QString::fromUtf8("已载入 GIB：%1 手")},
      {QStringLiteral("move %1  %2 %3"), QString::fromUtf8("第 %1 手  %2 %3")},
      {QStringLiteral("report saved to %1"), QString::fromUtf8("报告已保存到 %1")},
      {QStringLiteral("saved %1"), QString::fromUtf8("已保存 %1")},
      {QStringLiteral("saved %1 (branch)"), QString::fromUtf8("已保存 %1（分支）")},
      {QStringLiteral("saved %1 (pure)"), QString::fromUtf8("已保存 %1（纯净）")},
      {QStringLiteral("saved %1 engines"), QString::fromUtf8("已保存 %1 个引擎")},
      {QStringLiteral("theme: %1"), QString::fromUtf8("主题：%1")},
      {QStringLiteral("%1 %2%  visits %3"), QString::fromUtf8("%1 %2%  访问 %3")},
      {QStringLiteral("komi %1  moves %2  B%3/W%4"),
       QString::fromUtf8("贴目 %1  手数 %2  黑%3/白%4")},
      {QStringLiteral("time: none"), QString::fromUtf8("时间：无")},
      {QStringLiteral("config: %1 engines"), QString::fromUtf8("配置：%1 个引擎")},
      {QStringLiteral("#%1  %2 to play   (P pass, U undo, R reset)"),
       QString::fromUtf8("#%1  %2行棋   （P 停一手，U 撤销，R 重置）")},
      {QStringLiteral("#%1  %2 to play   %3 %4  winrate %5%  visits %6"),
       QString::fromUtf8("#%1  %2行棋   %3 %4  胜率 %5%  访问 %6")},
      {QStringLiteral("Black side"), QString::fromUtf8("黑方")},
      {QStringLiteral("White side"), QString::fromUtf8("白方")},
      {QStringLiteral("winrate (black)"), QString::fromUtf8("胜率（黑）")},

      // Table headers
      {QStringLiteral("File"), QString::fromUtf8("文件")},
      {QStringLiteral("Analyzed"), QString::fromUtf8("已分析")},
      {QStringLiteral("Avg winrate"), QString::fromUtf8("平均胜率")},
      {QStringLiteral("Move"), QString::fromUtf8("手")},
      {QStringLiteral("Score"), QString::fromUtf8("得分")},
      {QStringLiteral("Visits"), QString::fromUtf8("访问数")},
      {QStringLiteral("PV"), QString::fromUtf8("主要变化")},
      {QStringLiteral("Name"), QString::fromUtf8("名称")},
      {QStringLiteral("Command"), QString::fromUtf8("命令")},
      {QStringLiteral("Default"), QString::fromUtf8("默认")},
      {QStringLiteral("Custom"), QString::fromUtf8("自定义")},
      {QStringLiteral("(no config.txt)"), QString::fromUtf8("（无 config.txt）")},
      {QStringLiteral("all"), QString::fromUtf8("全部")},
      {QStringLiteral("save (next to the executable)"), QString::fromUtf8("保存（程序目录）")},
      {QStringLiteral("unlimited"), QString::fromUtf8("不限")},
      {QStringLiteral("Skip"), QString::fromUtf8("跳过")},
      {QStringLiteral("idle"), QString::fromUtf8("空闲")},
      {QStringLiteral("finished"), QString::fromUtf8("已完成")},
      {QStringLiteral("analyzing %1 (%2/%3)"), QString::fromUtf8("正在分析 %1（%2/%3）")},
      {QStringLiteral(" s/move"), QString::fromUtf8(" 秒/手")},
      {QStringLiteral("%1 problems, %2 solved"), QString::fromUtf8("%1 道题，已解 %2 道")},
      {QStringLiteral("Problem folder"), QString::fromUtf8("题目目录")},
      {QStringLiteral("empty folder"), QString::fromUtf8("目录为空")},
      {QStringLiteral("scanning..."), QString::fromUtf8("扫描中…")},
      {QStringLiteral("cannot load image"), QString::fromUtf8("无法载入图片")},
      {QStringLiteral("Only SGF records can be loaded on the board."),
       QString::fromUtf8("只能在主盘载入 SGF 棋谱。")},
      {QStringLiteral("Record: %1"), QString::fromUtf8("棋谱：%1")},
      {QStringLiteral("Disconnect"), QString::fromUtf8("断开连接")},
      {QStringLiteral("disconnected"), QString::fromUtf8("未连接")},
      {QStringLiteral("connecting..."), QString::fromUtf8("连接中…")},
      {QStringLiteral("connected"), QString::fromUtf8("已连接")},
      {QStringLiteral("client connected"), QString::fromUtf8("客户端已连接")},
      {QStringLiteral("listening"), QString::fromUtf8("监听中")},
      {QStringLiteral("stopped"), QString::fromUtf8("已停止")},
      {QStringLiteral("! engine is not running"), QString::fromUtf8("！引擎未运行")},
      {QStringLiteral("GTP command, e.g. genmove b"), QString::fromUtf8("GTP 命令，例如 genmove b")},
      {QStringLiteral("Engine exe"), QString::fromUtf8("引擎程序")},
      {QStringLiteral("Model"), QString::fromUtf8("模型")},
      {QStringLiteral("GTP config"), QString::fromUtf8("GTP 配置")},
      {QStringLiteral("No engine is configured yet. Point to your KataGo (or Leela Zero) files:\n"
                      "you can skip this and use Engine -> Manage engines later."),
       QString::fromUtf8("尚未配置引擎。请指定 KataGo（或 Leela Zero）相关文件：\n"
                         "也可以跳过，稍后在「引擎 → 管理引擎」中设置。")},
      {QStringLiteral("root"), QString::fromUtf8("根节点")},
      {QStringLiteral("pass"), QString::fromUtf8("停一手")},
      {QStringLiteral("%1  %2 pass"), QString::fromUtf8("%1  %2 停一手")},
      {QStringLiteral("Set as main line"), QString::fromUtf8("设为主线")},
      {QStringLiteral("Delete branch"), QString::fromUtf8("删除分支")},

      // Dialog titles
      {QStringLiteral("Batch analysis (multiple SGF)"), QString::fromUtf8("批量分析（多个 SGF）")},
      {QStringLiteral("Engine match"), QString::fromUtf8("引擎对局")},
      {QStringLiteral("Engine parameters"), QString::fromUtf8("引擎参数")},
      {QStringLiteral("Engine PK"), QString::fromUtf8("引擎 PK")},
      {QStringLiteral("Floating board"), QString::fromUtf8("浮动棋盘")},
      {QStringLiteral("Fox direct"), QString::fromUtf8("野狐直连")},
      {QStringLiteral("GTP console"), QString::fromUtf8("GTP 控制台")},
      {QStringLiteral("Manage engines"), QString::fromUtf8("管理引擎")},
      {QStringLiteral("Read board"), QString::fromUtf8("棋盘同步工具")},
      {QStringLiteral("Set up position"), QString::fromUtf8("设置局面")},
      {QStringLiteral("Final score"), QString::fromUtf8("终局点目")},
      {QStringLiteral("Go to move"), QString::fromUtf8("跳转")},
      {QStringLiteral("Back 10"), QString::fromUtf8("后退10")},
      {QStringLiteral("Forward 10"), QString::fromUtf8("前进10")},
      {QStringLiteral("Back 1"), QString::fromUtf8("后退1")},
      {QStringLiteral("Forward 1"), QString::fromUtf8("前进1")},
      {QStringLiteral("Estimate"), QString::fromUtf8("形势判断")},
      {QStringLiteral("Own net"), QString::fromUtf8("纯网络")},
      {QStringLiteral("Back to main"), QString::fromUtf8("返回主分支")},
      {QStringLiteral("Set main"), QString::fromUtf8("设为主分支")},
      {QStringLiteral("Batch analysis"), QString::fromUtf8("批量分析")},
      {QStringLiteral("Auto play"), QString::fromUtf8("自动播放")},
      {QStringLiteral("Insert black"), QString::fromUtf8("插入黑子")},
      {QStringLiteral("Insert white"), QString::fromUtf8("插入白子")},
      {QStringLiteral("Add variation as branch"), QString::fromUtf8("将变化图添加为分支")},
      {QStringLiteral("Back one move"), QString::fromUtf8("回退一手")},
      {QStringLiteral("Forward one move"), QString::fromUtf8("前进一手")},
      {QStringLiteral("Find move..."), QString::fromUtf8("查找手…")},
      {QStringLiteral("Find move"), QString::fromUtf8("查找手")},
      {QStringLiteral("Delete this move"), QString::fromUtf8("删除当前手")},
      {QStringLiteral("Paste SGF"), QString::fromUtf8("粘贴棋谱")},
      {QStringLiteral("Stop engine"), QString::fromUtf8("停止引擎")},
      {QStringLiteral("Settings"), QString::fromUtf8("设置")},
      {QStringLiteral("Theme settings"), QString::fromUtf8("主题设置")},
      {QStringLiteral("Tsumego"), QString::fromUtf8("死活题")},
      {QStringLiteral("Welcome to LizzieYzy C++"), QString::fromUtf8("欢迎使用 LizzieYzy C++")},

      // Dialog buttons
      {QStringLiteral("Add board"), QString::fromUtf8("添加副盘")},
      {QStringLiteral("Add SGF files..."), QString::fromUtf8("添加 SGF 文件…")},
      {QStringLiteral("Analyze"), QString::fromUtf8("分析")},
      {QStringLiteral("Black stone"), QString::fromUtf8("黑子")},
      {QStringLiteral("Clear mark"), QString::fromUtf8("清除标记")},
      {QStringLiteral("Close board"), QString::fromUtf8("关闭副盘")},
      {QStringLiteral("Connect"), QString::fromUtf8("连接")},
      {QStringLiteral("Engine move"), QString::fromUtf8("引擎落子")},
      {QStringLiteral("Erase"), QString::fromUtf8("擦除")},
      {QStringLiteral("Export CSV..."), QString::fromUtf8("导出 CSV…")},
      {QStringLiteral("Mark solved"), QString::fromUtf8("标记已解")},
      {QStringLiteral("Open in main board"), QString::fromUtf8("在主盘打开")},
      {QStringLiteral("Random problem"), QString::fromUtf8("随机题目")},
      {QStringLiteral("Send"), QString::fromUtf8("发送")},
      {QStringLiteral("Send to main"), QString::fromUtf8("发送到主盘")},
      {QStringLiteral("Set default"), QString::fromUtf8("设为默认")},
      {QStringLiteral("White stone"), QString::fromUtf8("白子")},

      // Form rows
      {QStringLiteral("Analysis interval"), QString::fromUtf8("分析间隔")},
      {QStringLiteral("Auto-play delay"), QString::fromUtf8("自动对弈间隔")},
      {QStringLiteral("Candidate delay (s)"), QString::fromUtf8("选点延迟（秒）")},
      {QStringLiteral("Coordinate style"), QString::fromUtf8("坐标样式")},
      {QStringLiteral("With I"), QString::fromUtf8("使用 I")},
      {QStringLiteral("Fox style"), QString::fromUtf8("野狐风格")},
      {QStringLiteral("Numbers from top"), QString::fromUtf8("纯数字（左上）")},
      {QStringLiteral("Numbers from bottom"), QString::fromUtf8("纯数字（左下）")},
      {QStringLiteral("Winrate threshold (%)"), QString::fromUtf8("胜率阈值（%）")},
      {QStringLiteral("Score threshold"), QString::fromUtf8("目数阈值")},
      {QStringLiteral("Variation replay interval"), QString::fromUtf8("变化图回放间隔")},
      {QStringLiteral("Graph line"), QString::fromUtf8("曲线内容")},
      {QStringLiteral("Show PV visits"), QString::fromUtf8("显示变化图剩余计算量")},
      {QStringLiteral("Show winrate on hover"), QString::fromUtf8("显示胜率图悬停信息")},
      {QStringLiteral("Candidate info order..."), QString::fromUtf8("选点信息顺序…")},
      {QStringLiteral("Candidate info order"), QString::fromUtf8("选点信息顺序")},
      {QStringLiteral("Move up"), QString::fromUtf8("上移")},
      {QStringLiteral("Move down"), QString::fromUtf8("下移")},
      {QStringLiteral("Remove dead stones in variations"), QString::fromUtf8("显示变化图时提取死子")},
      {QStringLiteral("Don't refresh variation on hover"), QString::fromUtf8("鼠标悬停时不刷新变化图")},
      {QStringLiteral("Free handicap (KataGo)"), QString::fromUtf8("自由让子（仅支持 KataGo）")},
      {QStringLiteral("Time control"), QString::fromUtf8("时间制式")},
      {QStringLiteral("No time control"), QString::fromUtf8("不使用时间设置")},
      {QStringLiteral("Byo-yomi"), QString::fromUtf8("读秒制")},
      {QStringLiteral("Fischer"), QString::fromUtf8("加秒制")},
      {QStringLiteral("Absolute"), QString::fromUtf8("包干制")},
      {QStringLiteral("Increment"), QString::fromUtf8("每手增加")},
      {QStringLiteral("PV visits minimum"), QString::fromUtf8("剩余计算量最低值")},
      {QStringLiteral("Background blur"), QString::fromUtf8("面板背景模糊程度")},
      {QStringLiteral("Gomoku mode"), QString::fromUtf8("五子棋模式")},
      {QStringLiteral("five in a row - game over"), QString::fromUtf8("五连获胜，对局结束")},
      {QStringLiteral("gomoku: five in a row"), QString::fromUtf8("五子棋：五连获胜")},
      {QStringLiteral("Winrate"), QString::fromUtf8("胜率")},
      {QStringLiteral("Score"), QString::fromUtf8("目数")},
      {QStringLiteral("Both"), QString::fromUtf8("全部")},
      {QStringLiteral("score lead (black)"), QString::fromUtf8("目数差（黑）")},
      {QStringLiteral("winrate / score (black)"), QString::fromUtf8("胜率/目数（黑）")},
      {QStringLiteral("%1 %2%  visits %3"), QString::fromUtf8("%1 %2%  访问 %3")},
      {QStringLiteral("Q16 61.2%  visits 2681 (sample)"),
       QString::fromUtf8("Q16 61.2%  访问 2681（示例）")},
      {QStringLiteral("Auto-save folder"), QString::fromUtf8("自动保存目录")},
      {QStringLiteral("Black"), QString::fromUtf8("黑")},
      {QStringLiteral("Black engine"), QString::fromUtf8("黑方引擎")},
      {QStringLiteral("Board font"), QString::fromUtf8("棋盘字体")},
      {QStringLiteral("Board margin"), QString::fromUtf8("棋盘边距")},
      {QStringLiteral("Byo-yomi periods"), QString::fromUtf8("读秒次数")},
      {QStringLiteral("Byo-yomi time"), QString::fromUtf8("读秒时间")},
      {QStringLiteral("Date"), QString::fromUtf8("日期")},
      {QStringLiteral("Engine A"), QString::fromUtf8("引擎 A")},
      {QStringLiteral("Engine B"), QString::fromUtf8("引擎 B")},
      {QStringLiteral("Event"), QString::fromUtf8("赛事")},
      {QStringLiteral("Font scale"), QString::fromUtf8("字体缩放")},
      {QStringLiteral("Games"), QString::fromUtf8("局数")},
      {QStringLiteral("Handicap"), QString::fromUtf8("让子")},
      {QStringLiteral("Height"), QString::fromUtf8("高")},
      {QStringLiteral("Host"), QString::fromUtf8("主机")},
      {QStringLiteral("Human colour"), QString::fromUtf8("选择黑白（我）")},
      {QStringLiteral("Komi"), QString::fromUtf8("贴目")},
      {QStringLiteral("Link"), QString::fromUtf8("链接")},
      {QStringLiteral("Listen port"), QString::fromUtf8("监听端口")},
      {QStringLiteral("Main time"), QString::fromUtf8("基本时间")},
      {QStringLiteral("Max moves"), QString::fromUtf8("最大手数")},
      {QStringLiteral("Max playouts"), QString::fromUtf8("最大模拟数")},
      {QStringLiteral("Max time"), QString::fromUtf8("最长时间")},
      {QStringLiteral("Max visits"), QString::fromUtf8("最大访问数")},
      {QStringLiteral("Port"), QString::fromUtf8("端口")},
      {QStringLiteral("Quality marks (last N)"), QString::fromUtf8("质量标记（最近 N 手）")},
      {QStringLiteral("Result"), QString::fromUtf8("结果")},
      {QStringLiteral("Shadow size"), QString::fromUtf8("阴影大小")},
      {QStringLiteral("Status"), QString::fromUtf8("状态")},
      {QStringLiteral("Suggestion circles"), QString::fromUtf8("候选圆圈")},
      {QStringLiteral("Theme"), QString::fromUtf8("主题")},
      {QStringLiteral("UI font"), QString::fromUtf8("界面字体")},
      {QStringLiteral("White"), QString::fromUtf8("白")},
      {QStringLiteral("White engine"), QString::fromUtf8("白方引擎")},
      {QStringLiteral("Width"), QString::fromUtf8("宽")},

      // Check boxes
      {QStringLiteral("Auto-play AI moves"), QString::fromUtf8("自动播放 AI 落子")},
      {QStringLiteral("Auto-save finished games"), QString::fromUtf8("自动保存结束的对局")},
      {QStringLiteral("Coordinates"), QString::fromUtf8("坐标")},
      {QStringLiteral("Ponder after the engine starts"), QString::fromUtf8("引擎启动后后台思考")},
      {QStringLiteral("Pondering"), QString::fromUtf8("后台思考")},
      {QStringLiteral("Pure background colour"), QString::fromUtf8("纯色背景")},
      {QStringLiteral("Pure board colour"), QString::fromUtf8("纯色棋盘")},
      {QStringLiteral("Pure stone colour"), QString::fromUtf8("纯色棋子")},
      {QStringLiteral("Show coordinates"), QString::fromUtf8("显示坐标")},
      {QStringLiteral("Stone shadows"), QString::fromUtf8("棋子阴影")},
      {QStringLiteral("Stone sound effects"), QString::fromUtf8("落子音效")},
  };
}

Lang& Lang::instance() {
  static Lang lang;
  return lang;
}

Lang::Language Lang::languageFromCode(const QString& codeValue) {
  if (codeValue.compare(QStringLiteral("en"), Qt::CaseInsensitive) == 0) return Language::English;
  return Language::Chinese;
}

QString Lang::code(Language language) {
  return language == Language::English ? QStringLiteral("en") : QStringLiteral("zh");
}

void Lang::setLanguage(Language language) {
  language_ = language;
  QSettings settings;
  settings.setValue(QStringLiteral("ui/language"), code(language));
}

QString Lang::t(const QString& english) const {
  if (language_ == Language::English) return english;
  return zh_.value(english, english);
}

void Lang::localize(QWidget* root) const {
  if (!root) return;
  const bool chinese = language_ == Language::Chinese;
  for (QAction* action : root->findChildren<QAction*>()) translateAction(action, zh_, chinese);
  for (QDockWidget* dock : root->findChildren<QDockWidget*>()) translateDock(dock, zh_, chinese);
  for (QGroupBox* group : root->findChildren<QGroupBox*>()) translateGroupBox(group, zh_, chinese);
  translateWindowTitle(root, zh_, chinese);
  for (QDialog* dialog : root->findChildren<QDialog*>()) translateWindowTitle(dialog, zh_, chinese);
  for (QPushButton* button : root->findChildren<QPushButton*>()) {
    translateTextWidget(button, zh_, chinese);
  }
  for (QCheckBox* box : root->findChildren<QCheckBox*>()) translateTextWidget(box, zh_, chinese);
  for (QRadioButton* button : root->findChildren<QRadioButton*>()) {
    translateTextWidget(button, zh_, chinese);
  }
  for (QLabel* label : root->findChildren<QLabel*>()) translateTextWidget(label, zh_, chinese);
  for (QLineEdit* edit : root->findChildren<QLineEdit*>()) translatePlaceholder(edit, zh_, chinese);
  for (QAbstractSpinBox* spin : root->findChildren<QAbstractSpinBox*>()) translateSpinSpecial(spin, zh_, chinese);
  for (QComboBox* combo : root->findChildren<QComboBox*>()) translateCombo(combo, zh_, chinese);
  for (QTableWidget* table : root->findChildren<QTableWidget*>()) {
    translateTableHeaders(table, zh_, chinese);
  }
  for (QTabWidget* tabs : root->findChildren<QTabWidget*>()) {
    for (int i = 0; i < tabs->count(); ++i) {
      const QString tab = tabs->tabText(i);
      if (tab.isEmpty()) continue;
      tabs->setTabText(i, chinese ? zh_.value(tab, tab) : tab);
    }
  }
  // The window title is intentionally left untouched (product name).
}

namespace {
class LangFilter : public QObject {
 public:
  using QObject::QObject;

 protected:
  bool eventFilter(QObject* watched, QEvent* event) override {
    if (event->type() == QEvent::Show) {
      if (auto* dialog = qobject_cast<QDialog*>(watched)) {
        Lang::instance().localize(dialog);
      }
    }
    return QObject::eventFilter(watched, event);
  }
};
}  // namespace

void Lang::applyQtTranslations() {
  static QTranslator* translator = nullptr;
  if (!qApp) return;
  if (!translator) translator = new QTranslator(qApp);
  qApp->removeTranslator(translator);
  if (instance().language_ != Language::Chinese) return;
  const QStringList directories = {
      QCoreApplication::applicationDirPath() + QStringLiteral("/translations"),
      QLibraryInfo::path(QLibraryInfo::TranslationsPath),
  };
  for (const QString& directory : directories) {
    if (translator->load(QStringLiteral("qtbase_zh_CN"), directory)) {
      qApp->installTranslator(translator);
      return;
    }
  }
}

void Lang::installAutoLocalize() {
  static LangFilter* filter = nullptr;
  if (!filter && qApp) {
    filter = new LangFilter(qApp);
    qApp->installEventFilter(filter);
  }
}

}  // namespace lizzie::ui
