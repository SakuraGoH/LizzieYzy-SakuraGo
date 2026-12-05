from pathlib import Path

p = Path(r'C:\Users\10632\Desktop\LizzieYzy-SakuraGo-main\cpp\src\ui\main_window.cpp')
s = p.read_text(encoding='utf-8')
start = s.index('  // Original toolbar row: new game / pause')
end = s.index('\n}', s.index('toolbar->addAction(QStringLiteral("Save")', start))
block = s[start:end]
new = block.replace('toolbar->', 'originalToolBar->').replace(
    '  // Original toolbar row: new game / pause, komi, engine knobs, suggestion colours,\n  // rules / tsumego / parameters / board / save.\n',
    '''  // Original toolbar row, on its own line so every control stays visible.
  QToolBar* originalToolBar = addToolBar(QStringLiteral("Original"));
  originalToolBar->setObjectName(QStringLiteral("originalToolBar"));
  originalToolBar->setMovable(false);
  originalToolBar->addWidget(new QLabel(QStringLiteral("New game"), originalToolBar));
  originalToolBar->addAction(QStringLiteral("New game"), this, &MainWindow::onNewGameDialog);
''')
new = new.replace('const auto addEngineKnob = [originalToolBar]', 'const auto addEngineKnob = [originalToolBar]')
# strip the now duplicated New game/Pause actions added at the start of the old block
new = new.replace('''  originalToolBar->addAction(QStringLiteral("New game"), this, &MainWindow::onNewGameDialog);
  originalToolBar->addAction(QStringLiteral("Pause"), this, [this]() {''', '''  originalToolBar->addAction(QStringLiteral("Pause"), this, [this]() {''', 1) if new.count('New game') > 1 else new
s = s[:start] + new + s[end:]
p.write_text(s, encoding='utf-8')
print('ok')
