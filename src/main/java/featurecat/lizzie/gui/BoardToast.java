package featurecat.lizzie.gui;

import featurecat.lizzie.Config;
import featurecat.lizzie.Lizzie;
import java.awt.Color;
import java.awt.Dimension;
import java.awt.Font;
import java.awt.GraphicsEnvironment;
import java.awt.Toolkit;
import javax.swing.BorderFactory;
import javax.swing.JLabel;
import javax.swing.JWindow;
import javax.swing.SwingConstants;
import javax.swing.SwingUtilities;
import javax.swing.Timer;

/**
 * 轻量提示条：无标题栏、不抢焦点、自动消失。
 *
 * <p>用于飞刀围棋这类“看一眼就行”的提示，避免弹出带关闭按钮的对话框打断落子。
 */
public final class BoardToast {
  private static JWindow window;
  private static Timer timer;

  private BoardToast() {}

  /** 显示一条提示，{@code millis} 毫秒后自动消失。 */
  public static void show(final String text, final int millis) {
    SwingUtilities.invokeLater(
        new Runnable() {
          public void run() {
            try {
              hideNow();
              if (GraphicsEnvironment.isHeadless()) return;
              JWindow w = new JWindow();
              w.setFocusableWindowState(false);
              w.setAlwaysOnTop(true);
              JLabel label = new JLabel(text, SwingConstants.CENTER);
              label.setOpaque(true);
              label.setBackground(new Color(38, 38, 38));
              label.setForeground(Color.WHITE);
              label.setFont(
                  new Font(
                      Config.sysDefaultFontName, Font.BOLD, Math.max(14, Config.frameFontSize)));
              label.setBorder(BorderFactory.createEmptyBorder(8, 18, 8, 18));
              w.add(label);
              w.pack();
              Dimension screen = Toolkit.getDefaultToolkit().getScreenSize();
              int x;
              int y;
              if (Lizzie.frame != null && Lizzie.frame.isVisible()) {
                x = Lizzie.frame.getX() + (Lizzie.frame.getWidth() - w.getWidth()) / 2;
                y = Lizzie.frame.getY() + 64;
              } else {
                x = (screen.width - w.getWidth()) / 2;
                y = screen.height / 4;
              }
              w.setLocation(Math.max(0, x), Math.max(0, y));
              w.setVisible(true);
              window = w;
              timer =
                  new Timer(
                      millis,
                      e -> {
                        hideNow();
                      });
              timer.setRepeats(false);
              timer.start();
            } catch (Throwable ignored) {
            }
          }
        });
  }

  /** 立刻收起当前提示。 */
  public static void hide() {
    SwingUtilities.invokeLater(
        new Runnable() {
          public void run() {
            hideNow();
          }
        });
  }

  private static void hideNow() {
    if (timer != null) {
      timer.stop();
      timer = null;
    }
    if (window != null) {
      window.dispose();
      window = null;
    }
  }
}
