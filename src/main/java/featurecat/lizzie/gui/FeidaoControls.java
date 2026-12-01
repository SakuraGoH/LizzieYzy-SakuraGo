package featurecat.lizzie.gui;

import featurecat.lizzie.Lizzie;
import java.awt.FlowLayout;
import javax.swing.JPanel;

/**
 * 「飞刀围棋」勾选项：在人机对弈 / 引擎对战的对局设置窗口里使用。
 *
 * <p>勾选即启用 11 路飞刀围棋，右侧下拉框选择本局道具（随机 / 飞刀 / 镰刀）。设置会立即写入配置， 因此窗口点确定后开始的对局就会生效。
 */
public final class FeidaoControls {
  private FeidaoControls() {}

  public static JPanel create() {
    JPanel panel = new JPanel(new FlowLayout(FlowLayout.LEFT, 6, 0));
    panel.setOpaque(false);
    final JFontCheckBox chkFeidao =
        new JFontCheckBox(Lizzie.resourceBundle.getString("Menu.feidaoMode"));
    chkFeidao.setSelected(Lizzie.config.feidaoEnabled);
    final JFontComboBox<String> cmbType = new JFontComboBox<String>();
    cmbType.addItem(Lizzie.resourceBundle.getString("Menu.feidaoRandom"));
    cmbType.addItem(Lizzie.resourceBundle.getString("Menu.feidaoDagger"));
    cmbType.addItem(Lizzie.resourceBundle.getString("Menu.feidaoSickle"));
    int idx = Lizzie.config.feidaoType + 1;
    cmbType.setSelectedIndex(Math.max(0, Math.min(2, idx)));
    cmbType.setEnabled(Lizzie.config.feidaoEnabled);
    chkFeidao.addActionListener(
        e -> {
          Lizzie.config.feidaoEnabled = chkFeidao.isSelected();
          Lizzie.config.uiConfig.put("feidao-enabled", Lizzie.config.feidaoEnabled);
          cmbType.setEnabled(Lizzie.config.feidaoEnabled);
        });
    cmbType.addActionListener(
        e -> {
          Lizzie.config.feidaoType = cmbType.getSelectedIndex() - 1;
          Lizzie.config.uiConfig.put("feidao-type", Lizzie.config.feidaoType);
        });
    panel.add(chkFeidao);
    panel.add(cmbType);
    return panel;
  }
}
