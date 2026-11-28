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
    
      for (auto& item : items_) {
      item.checkbox->setChecked(checked);
    }
  });

  // Create legend items for each category
  for (int i = 0; i < 4; ++i) {
    auto* itemLayout = new QHBoxLayout();
    itemLayout->setSpacing(4);
    itemLayout->setContentsMargins(12, 2, 2, 2);

    // Checkbox
    items_[i].checkbox = new QCheckBox(this);
    items_[i].checkbox->setChecked(true);
    items_[i].checkbox->setFixedSize(20, 20);
    items_[i].checkbox->setToolTip("Toggle visibility");

    // Color button
    items_[i].colorButton = new QPushButton(this);
    items_[i].colorButton->setFixedSize(20, 10);
    items_[i].colorButton->setEnabled(false); // Color is fixed for well categories
    items_[i].color = getDefaultColor(i);

    QString colorStyle = QString(
        "QPushButton {"
        "  background-color: rgb(%1, %2, %3);"
        "  border: 1px solid #888;"
        "  border-radius: 5px; padding: 0; min-height: 0;"
        "}"
        ).arg(items_[i].color.red()).arg(items_[i].color.green()).arg(items_[i].color.blue());
    items_[i].colorButton->setStyleSheet(colorStyle);

    // Name label
    items_[i].nameLabel = new QLabel(getCategoryName(i), this);

    // Count label
    items_[i].countLabel = new QLabel("(0)", this);
    Theme::setRole(items_[i].countLabel, "muted");

    itemLayout->addWidget(items_[i].checkbox);
    itemLayout->addWidget(items_[i].colorButton);
    itemLayout->addWidget(items_[i].nameLabel, 1);
    itemLayout->addWidget(items_[i].countLabel);

    mainLayout_->addLayout(itemLayout);

    // FIXED: Connect checkbox to emit wellTypeVisibilityChanged with correct type name
    connect(items_[i].checkbox, &QCheckBox::toggled, this, [this, i](const bool checked) {
      // Emit signal with well type name (matches VTKView expectations)
      QString typeName = getCategoryTypeName(i);
      emit wellTypeVisibilityChanged(typeName, checked);

      // ✅ Update "All" checkbox state based on individual checkboxes
      updateAllCheckboxState();
    });
  }

  mainLayout_->addStretch();
}

void WellLegendPanel::updateCounts(const int notUsed, const int pumpingOnly, const int monitoringOnly,
                                   const int both) {
  updateCategoryCount(PumpingOnly, pumpingOnly);
  updateCategoryCount(MonitoringOnly, monitoringOnly);
  updateCategoryCount(Both, both);
  updateCategoryCount(NotUsed, notUsed);

  const bool hasWells = notUsed + pumpingOnly + monitoringOnly + both > 0;
  if (hasWells_ != hasWells) {
    hasWells_ = hasWells;
    setChecked(hasWells);
  }
}

void WellLegendPanel::updateCategoryCount(const int category, const int count) const {
  if (category >= 0 && category < 4) {
    items_[category].countLabel->setText(QString("(%1)").arg(count));
  }
}

QString WellLegendPanel::getCategoryName(const int category) {
  switch (category) {
    case PumpingOnly:
      return "Pumping Wells";
    case MonitoringOnly:
      return "Monitoring Wells";
    case Both:
      return "Pumping & Monitoring";
    case NotUsed:
      return "Not Assigned"; // ✅ CHANGED: Display name to match semantics
    default:
      return "Unknown";
  }
}

QString WellLegendPanel::getCategoryTypeName(const int category) {
  switch (category) {
    case PumpingOnly:
      return "Pumping";
    case MonitoringOnly:
      return "Monitoring";
    case Both:
      return "Both";
    case NotUsed:
      return "NotAssigned"; // ✅ CRITICAL FIX: Must match VTKView logic
    default:
      return "";
  }
}

QColor WellLegendPanel::getDefaultColor(const int category) {
  switch (category) {
    case PumpingOnly:
      return {255, 0, 0}; // Red - pumping
    case MonitoringOnly:
      return {0, 0, 255}; // Blue - monitoring
    case Both:
      return {255, 128, 0}; // Orange - both
    case NotUsed:
      return {128, 128, 128}; // Gray - not assigned
    default:
      return {0, 0, 0};
  }
}

void WellLegendPanel::updateAllCheckboxState() const {
  // ✅ Update "All" checkbox based on individual checkboxes
  // If all are checked, "All" should be checked
  // If none are checked, "All" should be unchecked
  // If some are checked, "All" should be unchecked

  bool allChecked = true;
  for (const auto& item : items_) {
    if (!item.checkbox->isChecked()) {
      allChecked = false;
      break;
    }
  }

  // Block signals to avoid recursion
  allCheckbox_->blockSignals(true);
  allCheckbox_->setChecked(allChecked);
  allCheckbox_->blockSignals(false);
}

// ✅ ADD: Get visibility states
QMap<QString, bool> WellLegendPanel::getVisibilityStates() const {
  QMap<QString, bool> states;

  states["NotAssigned"] = items_[NotUsed].checkbox ? items_[NotUsed].checkbox->isChecked() : true;
  states["Pumping"] = items_[PumpingOnly].checkbox ? items_[PumpingOnly].checkbox->isChecked() : true;
  states["Monitoring"] = items_[MonitoringOnly].checkbox ? items_[MonitoringOnly].checkbox->isChecked() : true;
  states["Both"] = items_[Both].checkbox ? items_[Both].checkbox->isChecked() : true;

  return states;
}

// ✅ ADD: Set visibility states
void WellLegendPanel::setVisibilityStates(const QMap<QString, bool>& states) const {
  // Block signals
  for (const auto& item : items_) {
    if (item.checkbox) {
      item.checkbox->blockSignals(true);
    }
  }

  // Set states
  if (items_[NotUsed].checkbox && states.contains("NotAssigned")) {
    items_[NotUsed].checkbox->setChecked(states["NotAssigned"]);
  }
  if (items_[PumpingOnly].checkbox && states.contains("Pumping")) {
    items_[PumpingOnly].checkbox->setChecked(states["Pumping"]);
  }
  if (items_[MonitoringOnly].checkbox && states.contains("Monitoring")) {
    items_[MonitoringOnly].checkbox->setChecked(states["Monitoring"]);
  }
  if (items_[Both].checkbox && states.contains("Both")) {
    items_[Both].checkbox->setChecked(states["Both"]);
  }

  // Unblock signals
  for (const auto& item : items_) {
    if (item.checkbox) {
      item.checkbox->blockSignals(false);
    }
  }

  updateAllCheckboxState();
}
