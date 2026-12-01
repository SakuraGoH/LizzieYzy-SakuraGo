package featurecat.lizzie.rules;

import featurecat.lizzie.Lizzie;
import featurecat.lizzie.util.Utils;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Random;

/**
 * 飞刀围棋：使用 11 路棋盘，黑白双方每局各有 3 把飞刀或 3 把镰刀，双方道具类型相同。
 *
 * <p>道具在第 11~48 手之间随机发动：飞刀连下 2 手，镰刀连下 3 手。连下通过让对手跳过一手来 实现（在棋谱里插入一个 dummy
 * pass），这样棋盘历史仍然黑白交替，引擎也能收到对应的 pass 命令。
 */
public final class FeidaoMode {
  /** 飞刀：连下 2 手。 */
  public static final int TYPE_DAGGER = 0;
  /** 镰刀：连下 3 手。 */
  public static final int TYPE_SICKLE = 1;

  public static final int USES_PER_SIDE = 3;
  public static final int BOARD_SIZE = 11;
  /** 发动窗口：第 11~48 手（只数落子，不数 pass）。 */
  public static final int MIN_STONE = 11;

  public static final int MAX_STONE = 48;

  private static final Random RANDOM = new Random();

  private static boolean running = false;
  private static int type = TYPE_DAGGER;
  private static int[] remaining = new int[] {USES_PER_SIDE, USES_PER_SIDE};
  private static int[] extra = new int[] {0, 0};
  private static int[] plays = new int[] {0, 0};
  private static int stoneCount = 0;
  private static List<List<Integer>> triggers = new ArrayList<>();
  private static Stone pendingChain = null;

  private FeidaoMode() {}

  public static boolean isRunning() {
    return running;
  }

  public static int getType() {
    return type;
  }

  /** 本局道具名称。 */
  public static String typeName() {
    return type == TYPE_SICKLE ? "镰刀" : "飞刀";
  }

  /** 连下总手数：飞刀 2 手，镰刀 3 手。 */
  public static int chainLength() {
    return type == TYPE_SICKLE ? 3 : 2;
  }

  /** 某一方还剩几把道具。 */
  public static int remaining(Stone color) {
    return remaining[color.isBlack() ? 0 : 1];
  }

  /** 某一方是否还有没下完的连下手数。 */
  public static boolean hasExtra(Stone color) {
    return extra[color.isBlack() ? 0 : 1] > 0;
  }

  /** 取走“同一方还要继续下”的标记；返回非 null 表示刚落子的一方需要再下一手。 */
  public static Stone takePendingChain() {
    Stone result = pendingChain;
    pendingChain = null;
    return result;
  }

  /** 开始新的一局：随机决定道具类型，并随机决定双方各 3 次的发动时机。 */
  public static void startGame() {
    resetState();
    if (!Lizzie.config.feidaoEnabled) return;
    type = Lizzie.config.feidaoType >= 0 ? Lizzie.config.feidaoType : RANDOM.nextInt(2);
    generateTriggers();
    running = true;
    toast(
        "飞刀围棋：本局道具【"
            + typeName()
            + "】，双方各 "
            + USES_PER_SIDE
            + " 把，将在第 "
            + MIN_STONE
            + "~"
            + MAX_STONE
            + " 手随机发动",
        8);
  }

  /** 结束本局（清盘、退出对局时调用）。 */
  public static void stopGame() {
    resetState();
  }

  private static void resetState() {
    running = false;
    pendingChain = null;
    type = TYPE_DAGGER;
    remaining = new int[] {USES_PER_SIDE, USES_PER_SIDE};
    extra = new int[] {0, 0};
    plays = new int[] {0, 0};
    stoneCount = 0;
    triggers = new ArrayList<>();
    triggers.add(new ArrayList<Integer>());
    triggers.add(new ArrayList<Integer>());
  }

  /**
   * 记录一颗刚落下的棋子，判断是否触发道具。
   *
   * <p>触发时把本方的“额外手数”设为 {@link #chainLength()} 减 1，由调用方在落子后插入对手 pass。
   */
  public static void onStonePlaced(Stone color) {
    if (!running) return;
    stoneCount++;
    int idx = color.isBlack() ? 0 : 1;
    plays[idx]++;
    if (stoneCount < MIN_STONE || stoneCount > MAX_STONE) return;
    if (remaining[idx] <= 0) return;
    if (!triggers.get(idx).contains(plays[idx])) return;
    remaining[idx]--;
    extra[idx] = chainLength() - 1;
    toast(
        (color.isBlack() ? "黑方" : "白方")
            + typeName()
            + "！接下来连下 "
            + chainLength()
            + " 手（剩余 "
            + remaining[idx]
            + " 把）",
        6);
  }

  /** 落子可能发生在引擎读线程上，提示统一丢回 EDT。 */
  private static void toast(String message, int seconds) {
    javax.swing.SwingUtilities.invokeLater(
        new Runnable() {
          public void run() {
            Utils.showMsgNoModalForTime(message, seconds);
          }
        });
  }

  /** 消耗一次“额外手”，返回 true 表示同一方还要再下一手。 */
  public static boolean consumeExtra(Stone color) {
    int idx = color.isBlack() ? 0 : 1;
    if (extra[idx] <= 0) return false;
    extra[idx]--;
    return true;
  }

  /** 标记同一方还要继续下一手，供引擎对战/人机对弈的调用方取用。 */
  public static void markPendingChain(Stone color) {
    pendingChain = color;
  }

  /**
   * 为每一方随机挑 3 个发动点。
   *
   * <p>发动点按“该方自己的第几手”计算：11~48 手大致对应每方第 7~21 手，因此在这个区间里挑 3 个 互相至少隔 3 手的点。
   */
  private static void generateTriggers() {
    for (int c = 0; c < 2; c++) {
      List<Integer> list = new ArrayList<>();
      int guard = 0;
      while (list.size() < USES_PER_SIDE && guard++ < 2000) {
        int k = 7 + RANDOM.nextInt(15);
        boolean ok = true;
        for (int t : list) {
          if (Math.abs(t - k) < 3) {
            ok = false;
            break;
          }
        }
        if (ok) list.add(k);
      }
      Collections.sort(list);
      triggers.get(c).addAll(list);
    }
  }
}
