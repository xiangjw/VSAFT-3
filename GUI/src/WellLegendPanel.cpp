#include "WellLegendPanel.h"
#include "ThemeLoader.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <QFrame>

WellLegendPanel::WellLegendPanel(QWidget* parent)
  : QGroupBox("Well Status", parent) {
  setupUI();
  Theme::makeCollapsible(this);
  setChecked(false);
}

void WellLegendPanel::setupUI() {
  mainLayout_ = new QVBoxLayout(this);
  mainLayout_->setContentsMargins(5, 5, 5, 5);
  mainLayout_->setSpacing(4);

  allCheckbox_ = new QCheckBox("All", this);
  allCheckbox_->setChecked(true);
  allCheckbox_->setToolTip("Toggle all wells visibility");
  mainLayout_->addWidget(allCheckbox_);

  // Connect "All" checkbox
  connect(allCheckbox_, &QCheckBox::toggled, this, [this](const bool checked) {
    // Update all category checkboxes
    
      for (auto& row : items_) {
      row.checkbox->setChecked(checked);
    }
  });

  // Create legend items for each category
  for (const auto category : kCategories) {
    auto& row = item(category);
    auto* itemLayout = new QHBoxLayout();
    itemLayout->setSpacing(4);
    itemLayout->setContentsMargins(12, 2, 2, 2);

    // The key matches what VTKView and saved projects expect.
    const QString key = WellClassifier::visibilityKey(category);
    row.checkbox = new QCheckBox(this);
    row.checkbox->setObjectName("legend-visible-" + key);
    row.checkbox->setChecked(true);
    row.checkbox->setFixedSize(20, 20);
    row.checkbox->setToolTip("Toggle visibility");

    row.colorButton = new QPushButton(this);
    row.colorButton->setFixedSize(20, 10);
    row.colorButton->setEnabled(false); // Color is fixed for well categories
    const QColor color = WellClassifier::color(category);
    row.colorButton->setStyleSheet(QString(
        "QPushButton {"
        "  background-color: rgb(%1, %2, %3);"
        "  border: 1px solid #888;"
        "  border-radius: 5px; padding: 0; min-height: 0;"
        "}").arg(color.red()).arg(color.green()).arg(color.blue()));

    row.nameLabel = new QLabel(WellClassifier::legendLabel(category), this);
    row.nameLabel->setObjectName("legend-name-" + key);
    row.countLabel = new QLabel("(0)", this);
    row.countLabel->setObjectName("legend-count-" + key);
    Theme::setRole(row.countLabel, "muted");

    itemLayout->addWidget(row.checkbox);
    itemLayout->addWidget(row.colorButton);
    itemLayout->addWidget(row.nameLabel, 1);
    itemLayout->addWidget(row.countLabel);
    mainLayout_->addLayout(itemLayout);

    connect(row.checkbox, &QCheckBox::toggled, this, [this, category](const bool checked) {
      emit wellTypeVisibilityChanged(WellClassifier::visibilityKey(category), checked);
      updateAllCheckboxState();
    });
  }

  mainLayout_->addStretch();
}

void WellLegendPanel::updateCounts(const WellClassifier::Counts& counts) {
  for (const auto category : kCategories)
    item(category).countLabel->setText(QString("(%1)").arg(counts.count(category)));

  const bool hasWells = counts.total() > 0;
  if (hasWells_ != hasWells) {
    hasWells_ = hasWells;
    setChecked(hasWells);
  }
}

void WellLegendPanel::updateAllCheckboxState() const {
  // Update "All" checkbox based on individual checkboxes
  // If all are checked, "All" should be checked
  // If none are checked, "All" should be unchecked
  // If some are checked, "All" should be unchecked

  bool allChecked = true;
  for (const auto& row : items_) {
    if (!row.checkbox->isChecked()) {
      allChecked = false;
      break;
    }
  }

  // Block signals to avoid recursion
  allCheckbox_->blockSignals(true);
  allCheckbox_->setChecked(allChecked);
  allCheckbox_->blockSignals(false);
}

// Every row is built by setupUI() in the constructor, before any accessor can run, so the
// checkboxes are never null here and the enum-indexed items_ array needs no range check.
// The constructor is the only place that creates the panel, so no caller can run earlier.
// Covered by wellLegend_visibilityStatesRoundTripWithoutSignals and wellLegend_toggleEmitsSavedKey.

// Get visibility states
QMap<QString, bool> WellLegendPanel::getVisibilityStates() const {
  QMap<QString, bool> states;
  for (const auto category : kCategories)
    states[WellClassifier::visibilityKey(category)] = item(category).checkbox->isChecked();
  return states;
}

// Set visibility states
void WellLegendPanel::setVisibilityStates(const QMap<QString, bool>& states) const {
  // Silence every row, not only the ones in `states`, so a partial map cannot emit toggles.
  for (const auto& row : items_) row.checkbox->blockSignals(true);
  for (const auto category : kCategories) {
    const auto key = WellClassifier::visibilityKey(category);
    if (states.contains(key)) item(category).checkbox->setChecked(states[key]);
  }
  for (const auto& row : items_) row.checkbox->blockSignals(false);

  updateAllCheckboxState();
}
