package featurecat.lizzie.util;

import com.sun.jna.Library;
import com.sun.jna.Native;
import com.sun.jna.Pointer;
import com.sun.jna.Structure;
import com.sun.jna.ptr.IntByReference;

/**
 * 不移动鼠标的 Windows 点击。
 *
 * <p>使用 WindowFromPoint + ScreenToClient 找到目标窗口，再向其消息队列发送 WM_LBUTTONDOWN/UP。
 * 这样自动落子不会占用或移动用户当前鼠标，也不会打断用户的其他点击。
 *
 * <p>注意：绝不能用 java.awt.Robot / SetCursorPos / mouse_event，那会把系统光标拽走。
 */
public final class SilentClicker {
  private static final int WM_MOUSEMOVE = 0x0200;
  private static final int WM_LBUTTONDOWN = 0x0201;
  private static final int WM_LBUTTONUP = 0x0202;
  private static final int GA_ROOT = 2;
  private static final boolean WINDOWS =
      System.getProperty("os.name", "").toLowerCase().contains("win");

  private static final User32 USER32 = WINDOWS ? Native.load("user32", User32.class) : null;
  private static final Kernel32 KERNEL32 = WINDOWS ? Native.load("kernel32", Kernel32.class) : null;

  private SilentClicker() {}

  public interface User32 extends Library {
    Pointer WindowFromPoint(POINT.ByValue point);

    boolean ScreenToClient(Pointer hwnd, POINT point);

    boolean PostMessageW(Pointer hwnd, int msg, long wParam, long lParam);

    int GetWindowThreadProcessId(Pointer hwnd, IntByReference processId);

    Pointer GetAncestor(Pointer hwnd, int flags);

    boolean IsWindow(Pointer hwnd);
  }

  public interface Kernel32 extends Library {
    int GetCurrentProcessId();
  }

  @Structure.FieldOrder({"x", "y"})
  public static class POINT extends Structure {
    public int x;
    public int y;

    public POINT() {}

    public POINT(int x, int y) {
      this.x = x;
      this.y = y;
    }

    public static class ByValue extends POINT implements Structure.ByValue {
      public ByValue(int x, int y) {
        super(x, y);
      }
    }
  }

  private static boolean isWindowsReady() {
    return WINDOWS && USER32 != null && KERNEL32 != null;
  }

  private static int processIdOf(Pointer hwnd) {
    if (hwnd == null) return 0;
    IntByReference pid = new IntByReference();
    USER32.GetWindowThreadProcessId(hwnd, pid);
    return pid.getValue();
  }

  /** 屏幕坐标处是否是我们自己进程的窗口（比如浮在野狐棋盘上的浮动棋盘）。 */
  public static boolean isOwnWindowAt(int screenX, int screenY) {
    if (!isWindowsReady()) return false;
    try {
      Pointer hwnd = USER32.WindowFromPoint(new POINT.ByValue(screenX, screenY));
      if (hwnd == null) return false;
      int pid = processIdOf(hwnd);
      return pid != 0 && pid == KERNEL32.GetCurrentProcessId();
    } catch (Throwable ignored) {
      return false;
    }
  }

  /**
   * 在屏幕坐标处静默点击。返回 false 表示没有找到目标窗口或发送失败。
   *
   * <p>点击只以窗口消息的形式投递，系统光标完全不动。先投递给落点处的子窗口，失败再投递给它的顶层窗口。
   */
  public static boolean click(int screenX, int screenY) {
    if (!isWindowsReady()) return false;
    try {
      Pointer hit = USER32.WindowFromPoint(new POINT.ByValue(screenX, screenY));
      if (hit == null) return false;
      int selfPid = KERNEL32.GetCurrentProcessId();
      // 落点上是自己的窗口（浮动棋盘等）：不能点自己，交给调用方先隐藏浮窗再重试。
      if (processIdOf(hit) == selfPid) return false;
      if (postClick(hit, screenX, screenY)) return true;
      Pointer root = USER32.GetAncestor(hit, GA_ROOT);
      return root != null
          && !root.equals(hit)
          && processIdOf(root) != selfPid
          && postClick(root, screenX, screenY);
    } catch (Throwable ignored) {
      return false;
    }
  }

  private static boolean postClick(Pointer hwnd, int screenX, int screenY) {
    try {
      if (hwnd == null || !USER32.IsWindow(hwnd)) return false;
      POINT client = new POINT(screenX, screenY);
      if (!USER32.ScreenToClient(hwnd, client)) return false;
      // 子窗口的客户端坐标可能为负，按 Windows 消息的 16 位有符号坐标打包。
      long lParam =
          (((long) (short) client.y) & 0xFFFFL) << 16 | (((long) (short) client.x) & 0xFFFFL);
      USER32.PostMessageW(hwnd, WM_MOUSEMOVE, 0L, lParam);
      boolean down = USER32.PostMessageW(hwnd, WM_LBUTTONDOWN, 1L, lParam);
      boolean up = USER32.PostMessageW(hwnd, WM_LBUTTONUP, 0L, lParam);
      return down && up;
    } catch (Throwable ignored) {
      return false;
    }
  }
}
