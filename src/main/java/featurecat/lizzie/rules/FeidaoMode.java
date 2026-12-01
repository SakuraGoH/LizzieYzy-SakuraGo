package featurecat.lizzie.rules;

import featurecat.lizzie.Lizzie;
import featurecat.lizzie.gui.BoardToast;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Random;

/**
 * 飞刀围棋：11 路棋盘，黑白双方每局各有 3 把飞刀或 3 把镰刀，双方道具类型相同。
 *
 * <p>道具在固定区间内随机发动：飞刀棋谱 15~58 手，镰刀棋谱 15~64 手（平台棋谱前 4 手不计入对局手数， 所以棋谱手数比对局手数多 4，pass 也计入棋谱手数）。飞刀让该方连下
 * 2 手，镰刀连下 3 手。发动前会在对手 落子结束、轮到该方时先提示一次，然后该方连续落子（棋盘记录里就是同一方连着几个子，不插入假 pass）； 引擎那边则用 {@code play <对手>
 * pass} 让出这一手，保证 GTP 局面与棋盘一致。
 */
public final class FeidaoMode {
  /** 飞刀：连下 2 手。 */
  public static final int TYPE_DAGGER = 0;
  /** 镰刀：连下 3 手。 */
  public static final int TYPE_SICKLE = 1;

  public static final int USES_PER_SIDE = 3;
  public static final int BOARD_SIZE = 11;
  /** 平台棋谱前 4 手不计入对局手数（棋谱第 5 手才是对局第 1 手），所以棋谱手数整体比对局手数多 4。 */
  public static final int PLATFORM_MOVE_OFFSET = 4;

  /** 发动窗口从棋谱第 15 手开始（对局第 11 手）。 */
  public static final int MIN_STONE = 11 + PLATFORM_MOVE_OFFSET;

  /** 飞刀：双方各 3 次、每次 1 手 pass，共 6 手 pass，窗口到棋谱 48 + 6 + 4 = 58 手。 */
  public static final int MAX_STONE_DAGGER = 48 + 6 + PLATFORM_MOVE_OFFSET;

  /** 镰刀：双方各 3 次、每次 2 手 pass，共 12 手 pass，窗口到棋谱 48 + 12 + 4 = 64 手。 */
  public static final int MAX_STONE_SICKLE = 48 + 12 + PLATFORM_MOVE_OFFSET;

  private static final Random RANDOM = new Random();

  private static boolean running = false;
  private static int type = TYPE_DAGGER;
  private static int[] remaining = new int[] {USES_PER_SIDE, USES_PER_SIDE};
  /** 某一方还要额外连下的手数（0 表示没有）。 */
  private static int[] extra = new int[] {0, 0};
  /** 某一方已经落下的棋子数。 */
  private static int[] plays = new int[] {0, 0};

  private static int stoneCount = 0;
  private static List<List<Integer>> triggers = new ArrayList<>();
  /** 每一方下一次要检查的发动点下标（防止连下跳过某个发动点）。 */
  private static int[] triggerPos = new int[] {0, 0};
  /** 连下进行中：下一手必须由这一方落子。 */
  private static Stone forcedColor = null;
  /** 刚落子的一方还需要再下一手（供引擎对战/人机对弈继续调用 genmove）。 */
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

  /** 是否处于连下状态（下一手必须由 {@link #getForcedColor()} 落子）。 */
  public static boolean hasForcedColor() {
    return running && forcedColor != null;
  }

  public static Stone getForcedColor() {
    return forcedColor;
  }

  /** 该方是不是当前被要求连下的一方。 */
  public static boolean isForcedTurnFor(boolean isBlack) {
    return hasForcedColor() && forcedColor.isBlack() == isBlack;
  }

  /** 取走“同一方还要继续下”的标记；返回非 null 表示刚落子的一方需要再下一手。 */
  public static Stone takePendingChain() {
    Stone result = pendingChain;
    pendingChain = null;
    return result;
  }

  /** 本局道具的发动窗口上限：飞刀 54 手，镰刀 60 手（把连下产生的 pass 算进手数）。 */
  public static int maxStone() {
    return type == TYPE_SICKLE ? MAX_STONE_SICKLE : MAX_STONE_DAGGER;
  }

  /** 开始新的一局：随机决定道具类型，并随机决定双方各 3 次的发动时机。 */
  public static void startGame() {
    resetState();
    if (!Lizzie.config.feidaoEnabled) return;
    type = Lizzie.config.feidaoType >= 0 ? Lizzie.config.feidaoType : RANDOM.nextInt(2);
    generateTriggers();
    running = true;
    BoardToast.show(
        "飞刀围棋：本局道具【"
            + typeName()
            + "】，双方各 "
            + USES_PER_SIDE
            + " 把，第 "
            + MIN_STONE
            + "~"
            + maxStone()
            + " 手随机发动",
        3000);
  }

  /** 结束本局（清盘、退出对局时调用）。 */
  public static void stopGame() {
    resetState();
  }

  /** 悔棋/回退时打断连下状态，避免下一手仍被强制由同一方落子。 */
  public static void cancelChain() {
    forcedColor = null;
    pendingChain = null;
    extra = new int[] {0, 0};
  }

  /** 当前是否应该提示“下一手轮到谁用道具”等状态。 */
  public static boolean isArmed(Stone color) {
    return running && extra[color.isBlack() ? 0 : 1] > 0;
  }

  private static void resetState() {
    running = false;
    type = TYPE_DAGGER;
    remaining = new int[] {USES_PER_SIDE, USES_PER_SIDE};
    extra = new int[] {0, 0};
    plays = new int[] {0, 0};
    stoneCount = 0;
    triggerPos = new int[] {0, 0};
    forcedColor = null;
    pendingChain = null;
    triggers = new ArrayList<>();
    triggers.add(new ArrayList<Integer>());
    triggers.add(new ArrayList<Integer>());
  }

  /**
   * 记录一颗刚落下的棋子。
   *
   * <p>如果本方还有连下手数，就消耗一次并把本方设为“必须继续落子的一方”；否则结束连下，并检查 下一手是否轮到对手发动道具（在对手落下这一手之后提示，也就是本手之后）。
   */
  public static void onStonePlaced(Stone color) {
    if (!running) return;
    pendingChain = null;
    stoneCount++;
    int idx = color.isBlack() ? 0 : 1;
    plays[idx]++;
    if (extra[idx] > 0) {
      extra[idx]--;
      forcedColor = color;
      pendingChain = color;
      return;
    }
    forcedColor = null;
    armForNext(color.opposite());
  }

  /**
   * 检查某一方的下一手是否应该发动道具，并在此时提示。
   *
   * <p>提示时机就是“轮到该方之前的一瞬间”，也就是对手刚落完最后一子的时候。
   */
  private static void armForNext(Stone color) {
    int idx = color.isBlack() ? 0 : 1;
    int nextStoneNumber = stoneCount + 1;
    if (nextStoneNumber < MIN_STONE) return;
    if (remaining[idx] <= 0) return;
    List<Integer> list = triggers.get(idx);
    int pos = triggerPos[idx];
    if (pos >= list.size()) return;
    // 到达这个发动点就发动；连下时该方可能一手接一手地走，把发动点“越过”了，
    // 这里用 >= 判断，让被越过的发动点落在下一手补发，保证每方 3 次都能用完。
    if (plays[idx] + 1 < list.get(pos)) return;
    triggerPos[idx] = pos + 1;
    remaining[idx]--;
    extra[idx] = chainLength() - 1;
    BoardToast.show(
        (color.isBlack() ? "黑方" : "白方")
            + typeName()
            + "！接下来连下 "
            + chainLength()
            + " 手（剩余 "
            + remaining[idx]
            + " 把）",
        3000);
  }

  /**
   * 为每一方随机挑 3 个发动点。
   *
   * <p>发动点按“该方自己的第几手”计算：飞刀窗口 15~58 手大致对应每方第 7~29 手，镰刀窗口 15~64 手 大致对应第 7~32 手，因此在这个区间里挑 3 个互相至少隔 3
   * 手的点。
   */
  private static void generateTriggers() {
    int minOrdinal = MIN_STONE / 2;
    int maxOrdinal = (maxStone() + 1) / 2;
    for (int c = 0; c < 2; c++) {
      List<Integer> list = new ArrayList<>();
      int guard = 0;
      while (list.size() < USES_PER_SIDE && guard++ < 2000) {
        int k = minOrdinal + RANDOM.nextInt(maxOrdinal - minOrdinal + 1);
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
