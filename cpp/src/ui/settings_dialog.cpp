#include "ui/settings_dialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QVBoxLayout>

namespace lizzie::ui {

SettingsDialog::SettingsDialog(const Values& values, QWidget* parent) : QDialog(parent) {
  setWindowTitle(QStringLiteral("Settings"));
  auto* layout = new QVBoxLayout(this);
  auto* form = new QFormLayout();
  layout->addLayout(form);

  ponder_ = new QCheckBox(QStringLiteral("Ponder after the engine starts"), this);
  ponder_->setChecked(values.playPonder);
  sound_ = new QCheckBox(QStringLiteral("Stone sound effects"), this);
  sound_->setChecked(values.sound);
  autoSave_ = new QCheckBox(QStringLiteral("Auto-save finished games"), this);
  autoSave_->setChecked(values.autoSave);
  coordinates_ = new QCheckBox(QStringLiteral("Show coordinates"), this);
  coordinates_->setChecked(values.showCoordinates);
  interval_ = new QSpinBox(this);
  interval_->setRange(50, 5000);
  interval_->setSingleStep(50);
  interval_->setSuffix(QStringLiteral(" ms"));
  interval_->setValue(values.analyzeIntervalMs);

  margin_ = new QSpinBox(this);
  margin_->setRange(3, 15);
  margin_->setSuffix(QStringLiteral(" %"));
  margin_->setValue(values.marginPercent);
  fontScale_ = new QSpinBox(this);
  fontScale_->setRange(60, 200);
  fontScale_->setSingleStep(10);
  fontScale_->setSuffix(QStringLiteral(" %"));
  fontScale_->setValue(values.fontScalePercent);
  suggestions_ = new QSpinBox(this);
  suggestions_->setRange(1, 20);
  suggestions_->setValue(values.suggestionLimit);

  rankMoves_ = new QSpinBox(this);
  rankMoves_->setRange(0, 500);
  rankMoves_->setSpecialValueText(QStringLiteral("all"));
  rankMoves_->setValue(values.rankMoves);

  gomoku_ = new QCheckBox(QStringLiteral("Gomoku mode"), this);
  gomoku_->setChecked(values.gomoku);

  backgroundBlur_ = new QSpinBox(this);
  backgroundBlur_->setRange(0, 24);
  backgroundBlur_->setValue(values.backgroundBlur);

  pvHoverFreeze_ = new QCheckBox(QStringLiteral("Don't refresh variation on hover"), this);
  pvHoverFreeze_->setChecked(values.pvHoverFreeze);

  removeDeadInPv_ = new QCheckBox(QStringLiteral("Remove dead stones in variations"), this);
  removeDeadInPv_->setChecked(values.removeDeadInPv);

  graphHoverInfo_ = new QCheckBox(QStringLiteral("Show winrate on hover"), this);
  graphHoverInfo_->setChecked(values.graphHoverInfo);

  showPvVisits_ = new QCheckBox(QStringLiteral("Show PV visits"), this);
  showPvVisits_->setChecked(values.showPvVisits);
  pvVisitsMin_ = new QSpinBox(this);
  pvVisitsMin_->setRange(0, 100000);
  pvVisitsMin_->setSingleStep(100);
  pvVisitsMin_->setValue(values.pvVisitsMin);

  graphLine_ = new QComboBox(this);
  graphLine_->addItem(QStringLiteral("Winrate"), 0);
  graphLine_->addItem(QStringLiteral("Score"), 1);
  graphLine_->addItem(QStringLiteral("Both"), 2);
  graphLine_->setCurrentIndex(std::clamp(values.graphLine, 0, 2));

  replayInterval_ = new QSpinBox(this);
  replayInterval_->setRange(100, 3000);
  replayInterval_->setSingleStep(100);
  replayInterval_->setSuffix(QStringLiteral(" ms"));
  replayInterval_->setValue(values.replayIntervalMs);

  winrateThreshold_ = new QDoubleSpinBox(this);
  winrateThreshold_->setRange(1.0, 60.0);
  winrateThreshold_->setSingleStep(1.0);
  winrateThreshold_->setDecimals(1);
  winrateThreshold_->setValue(values.winrateThreshold);

  scoreThreshold_ = new QDoubleSpinBox(this);
  scoreThreshold_->setRange(0.0, 30.0);
  scoreThreshold_->setSingleStep(0.5);
  scoreThreshold_->setDecimals(1);
  scoreThreshold_->setValue(values.scoreThreshold);

  coordinateStyle_ = new QComboBox(this);
  coordinateStyle_->addItem(QStringLiteral("Default"), 0);
  coordinateStyle_->addItem(QStringLiteral("With I"), 1);
  coordinateStyle_->addItem(QStringLiteral("Fox style"), 2);
  coordinateStyle_->addItem(QStringLiteral("Numbers from top"), 3);
  coordinateStyle_->addItem(QStringLiteral("Numbers from bottom"), 4);
  coordinateStyle_->setCurrentIndex(std::clamp(values.coordinateStyle, 0, 4));

  candidateDelay_ = new QDoubleSpinBox(this);
  candidateDelay_->setRange(0.0, 10.0);
  candidateDelay_->setSingleStep(0.5);
  candidateDelay_->setDecimals(1);
  candidateDelay_->setValue(values.candidateDelaySeconds);

  autoPlayDelay_ = new QSpinBox(this);
  autoPlayDelay_->setRange(100, 10000);
  autoPlayDelay_->setSingleStep(100);
  autoPlayDelay_->setSuffix(QStringLiteral(" ms"));
  autoPlayDelay_->setValue(values.autoPlayDelayMs);

  auto* dirRow = new QHBoxLayout();
  autoSaveDir_ = new QLineEdit(values.autoSaveDir, this);
  autoSaveDir_->setPlaceholderText(QStringLiteral("save (next to the executable)"));
  auto* browse = new QPushButton(QStringLiteral("Browse..."), this);
  dirRow->addWidget(autoSaveDir_);
  dirRow->addWidget(browse);
  connect(browse, &QPushButton::clicked, this, [this]() {
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("Auto-save folder"));
    if (!dir.isEmpty()) autoSaveDir_->setText(dir);
  });

  form->addRow(QString(), ponder_);
  form->addRow(QString(), sound_);
  form->addRow(QString(), autoSave_);
  form->addRow(QString(), coordinates_);
  form->addRow(QStringLiteral("Analysis interval"), interval_);
  form->addRow(QStringLiteral("Board margin"), margin_);
  form->addRow(QStringLiteral("Font scale"), fontScale_);
  form->addRow(QStringLiteral("Suggestion circles"), suggestions_);
  form->addRow(QStringLiteral("Quality marks (last N)"), rankMoves_);
  form->addRow(QStringLiteral("Auto-play delay"), autoPlayDelay_);
  form->addRow(QStringLiteral("Candidate delay (s)"), candidateDelay_);
  form->addRow(QStringLiteral("Coordinate style"), coordinateStyle_);
  form->addRow(QStringLiteral("Winrate threshold (%)"), winrateThreshold_);
  form->addRow(QStringLiteral("Score threshold"), scoreThreshold_);
  form->addRow(QStringLiteral("Variation replay interval"), replayInterval_);
  form->addRow(QStringLiteral("Graph line"), graphLine_);
  form->addRow(QStringLiteral("PV visits minimum"), pvVisitsMin_);
  form->addRow(QStringLiteral("Background blur"), backgroundBlur_);
  layout->addWidget(showPvVisits_);
  layout->addWidget(graphHoverInfo_);
  layout->addWidget(removeDeadInPv_);
  layout->addWidget(pvHoverFreeze_);
  layout->addWidget(gomoku_);
  form->addRow(QStringLiteral("Auto-save folder"), dirRow);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

SettingsDialog::Values SettingsDialog::values() const {
  Values result;
  result.playPonder = ponder_->isChecked();
  result.sound = sound_->isChecked();
  result.autoSave = autoSave_->isChecked();
  result.showCoordinates = coordinates_->isChecked();
  result.analyzeIntervalMs = interval_->value();
  result.marginPercent = margin_->value();
  result.fontScalePercent = fontScale_->value();
  result.suggestionLimit = suggestions_->value();
  result.rankMoves = rankMoves_->value();
  result.autoPlayDelayMs = autoPlayDelay_->value();
  result.candidateDelaySeconds = candidateDelay_->value();
  result.coordinateStyle = coordinateStyle_->currentData().toInt();
  result.winrateThreshold = winrateThreshold_->value();
  result.scoreThreshold = scoreThreshold_->value();
  result.replayIntervalMs = replayInterval_->value();
  result.graphLine = graphLine_->currentData().toInt();
  result.showPvVisits = showPvVisits_->isChecked();
  result.pvVisitsMin = pvVisitsMin_->value();
  result.graphHoverInfo = graphHoverInfo_->isChecked();
  result.removeDeadInPv = removeDeadInPv_->isChecked();
  result.pvHoverFreeze = pvHoverFreeze_->isChecked();
  result.backgroundBlur = backgroundBlur_->value();
  result.gomoku = gomoku_->isChecked();
  result.autoSaveDir = autoSaveDir_->text().trimmed();
  return result;
}

}  // namespace lizzie::ui
