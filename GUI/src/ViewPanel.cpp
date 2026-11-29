#include "ViewPanel.h"
#include "ThemeLoader.h"
#include "Types.h"
#include "GridLayers.h"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QSpinBox>
#include <algorithm>

ViewPanel::ViewPanel(QWidget* parent) : QWidget(parent) {
  setupUI();
}

void ViewPanel::addAssignmentControls(QLayout* controls) {
  auto* selectionLayout = static_cast<QVBoxLayout*>(selectionGroup_->layout());
  selectionLayout->insertLayout(selectionLayout->count() - 1, controls);
}

void ViewPanel::addVisibilityControls(QVBoxLayout* layout) {
  auto* group = new QGroupBox(tr("Visibility"), this);
  group->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
  auto* groupLayout = new QVBoxLayout(group);
  groupLayout->addWidget(chkShowGridLines_);
  Theme::makeCollapsible(group);
  layout->addWidget(group);
}

void ViewPanel::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);
  mainLayout->setSpacing(Theme::sidebarSectionSpacing);
  mainLayout->setContentsMargins(0, 0, 0, 0);

  // ========== Camera Controls ==========
  cameraGroup_ = new QGroupBox("Camera", this);
  auto* cameraLayout = new QFormLayout(cameraGroup_);

  // Camera controls row: combobox on left, reset button on right
  auto* cameraRowLayout = new QHBoxLayout();
  cameraRowLayout->setSpacing(Theme::sidebarFieldSpacing);

  // View direction combobox
  cmbViewDirection_ = new QComboBox(this);
  cmbViewDirection_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  cmbViewDirection_->addItem("Top", static_cast<int>(ViewDirection::Top));
  cmbViewDirection_->addItem("Bottom", static_cast<int>(ViewDirection::Bottom));
  cmbViewDirection_->addItem("Front", static_cast<int>(ViewDirection::Front));
  cmbViewDirection_->addItem("Back", static_cast<int>(ViewDirection::Back));
  cmbViewDirection_->addItem("Left", static_cast<int>(ViewDirection::Left));
  cmbViewDirection_->addItem("Right", static_cast<int>(ViewDirection::Right));
  cmbViewDirection_->addItem("Custom", -1); // shown after a rotation, not a view to pick
  cmbViewDirection_->setCurrentIndex(0); // Default to Top
  cmbViewDirection_->setToolTip("Select camera view direction");
  cameraRowLayout->addWidget(cmbViewDirection_, 1); // Stretch factor 1

  // Reset Camera button with expand icon
  btnDefaultView_ = new QPushButton(QIcon(":/icons/expand.png"), "", this);
  Theme::setRole(btnDefaultView_, "cameraReset");  // dark/blue themes swap in a light icon
  btnDefaultView_->setToolTip("Reset camera to default view");
  btnDefaultView_->setIconSize(QSize(18, 18));
  btnDefaultView_->setFixedWidth(32);
  btnDefaultView_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Ignored);

  btnDefaultView_->setAccessibleName("Reset camera to default view");
  cameraRowLayout->addWidget(btnDefaultView_);
  cameraLayout->addRow("View:", cameraRowLayout);

  spinMinLayer_ = new QSpinBox(this);
  spinMinLayer_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
  spinMinLayer_->setMinimum(1);
  spinMinLayer_->setMaximum(1);
  spinMinLayer_->setValue(1);
  spinMinLayer_->setToolTip("First visible layer");
  spinMinLayer_->setAccessibleName(tr("First visible layer"));

  spinMaxLayer_ = new QSpinBox(this);
  spinMaxLayer_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
  spinMaxLayer_->setMinimum(1);
  spinMaxLayer_->setMaximum(1);
  spinMaxLayer_->setValue(1);
  spinMaxLayer_->setToolTip("Last visible layer");
  spinMaxLayer_->setAccessibleName(tr("Last visible layer"));

  auto* layerRange = new QHBoxLayout();
  layerRange->setSpacing(Theme::sidebarFieldSpacing);
  layerRange->addWidget(spinMinLayer_, 1);
  layerRange->addWidget(new QLabel(tr("to"), this));
  layerRange->addWidget(spinMaxLayer_, 1);
  cameraLayout->addRow(tr("Layers:"), layerRange);
  Theme::alignSidebarForm(cameraLayout);
  mainLayout->addWidget(cameraGroup_);

  connect(btnDefaultView_, &QPushButton::clicked, this, &ViewPanel::signalDefaultView);
  connect(cmbViewDirection_, QOverload<int>::of(&QComboBox::currentIndexChanged),
          this, &ViewPanel::onViewDirectionChanged);
  connect(spinMinLayer_, QOverload<int>::of(&QSpinBox::valueChanged),
          this, &ViewPanel::onMinLayerChanged);
  connect(spinMaxLayer_, QOverload<int>::of(&QSpinBox::valueChanged),
          this, &ViewPanel::onMaxLayerChanged);

  // ========== Display Options ==========
  chkShowGridLines_ = new QCheckBox(tr("Cell edges"), this);
  chkShowGridLines_->setAccessibleName(tr("Show Cell Boundaries"));
  chkShowGridLines_->setChecked(true);
  chkShowGridLines_->setToolTip("Toggle visibility of cell edges");
  connect(chkShowGridLines_, &QCheckBox::toggled, this, &ViewPanel::signalToggleCellBoundaries);

  // ========== Selection Controls ==========
  selectionGroup_ = new QGroupBox(tr("Pick and Assign"), this);
  auto* selectionLayout = new QVBoxLayout(selectionGroup_);
  selectionLayout->setSpacing(Theme::sidebarRowSpacing);
  auto* pickingModes = new QHBoxLayout();
  pickingModes->setSpacing(Theme::sidebarRowSpacing);
  selectionLayout->addLayout(pickingModes);

  btnPickNode_ = new QPushButton(tr("Nodes"), this);
  btnPickNode_->setAccessibleName(tr("Node Picking"));
  btnPickNode_->setToolTip(tr("Pick nodes to assign boundary conditions"));
  btnPickNode_->setCheckable(true);
  Theme::setRole(btnPickNode_, "pickMode");
  pickingModes->addWidget(btnPickNode_, 1);

  btnPickCell_ = new QPushButton(tr("Cells"), this);
  btnPickCell_->setAccessibleName(tr("Cell Picking"));
  btnPickCell_->setToolTip(tr("Pick cells to assign material"));
  btnPickCell_->setCheckable(true);
  Theme::setRole(btnPickCell_, "pickMode");
  pickingModes->addWidget(btnPickCell_, 1);

  btnPolygonSelect_ = new QPushButton(tr("Polygon"), this);
  btnPolygonSelect_->setAccessibleName(tr("Polygon Selection"));
  btnPolygonSelect_->setEnabled(false);
  btnPolygonSelect_->setCheckable(true);
  Theme::setRole(btnPolygonSelect_, "pickMode");
  pickingModes->addWidget(btnPolygonSelect_, 1);

  btnClearSelection_ = new QPushButton(tr("Clear"), this);
  btnClearSelection_->setAccessibleName(tr("Clear Selection"));
  Theme::setRole(btnClearSelection_, "quiet");

  // NEW: Apply to all layers checkbox
  chkApplyAllLayers_ = new QCheckBox(tr("Apply to all layers"), this);
  chkApplyAllLayers_->setToolTip(tr("Extend the assignment from the selection through the visible layers"));
  chkApplyAllLayers_->setChecked(false);
  auto* scopeRow = new QHBoxLayout();
  scopeRow->addWidget(chkApplyAllLayers_, 1);
  scopeRow->addWidget(btnClearSelection_);
  selectionLayout->addLayout(scopeRow);
  showPickingMode(SelectionMode::None, SelectionMode::None);

  mainLayout->addWidget(selectionGroup_);

  connect(btnPickNode_, &QPushButton::clicked, this, &ViewPanel::onSelectionModeChanged);
  connect(btnPickCell_, &QPushButton::clicked, this, &ViewPanel::onSelectionModeChanged);
  connect(btnPolygonSelect_, &QPushButton::clicked, this, &ViewPanel::onSelectionModeChanged);
  connect(btnClearSelection_, &QPushButton::clicked, this, &ViewPanel::signalClearSelection);
  connect(chkApplyAllLayers_, &QCheckBox::toggled, this, &ViewPanel::signalApplyToAllLayersChanged);

  // ========== Well Legend ==========
  wellLegendGroup_ = new QGroupBox("Well Status", this);
  auto* wellLegendLayout = new QVBoxLayout(wellLegendGroup_);
  wellLegendLayout->setSpacing(5);

  lblNotAssignedWells_ = new QLabel("Not Assigned: 0", this);
  lblPumpingWells_ = new QLabel("Pumping: 0", this);
  lblMonitoringWells_ = new QLabel("Monitoring: 0", this);
  lblBothWells_ = new QLabel("Both: 0", this);

  wellLegendLayout->addWidget(lblNotAssignedWells_);
  wellLegendLayout->addWidget(lblPumpingWells_);
  wellLegendLayout->addWidget(lblMonitoringWells_);
  wellLegendLayout->addWidget(lblBothWells_);

  wellLegendGroup_->hide(); // duplicate of the counts in the Well Status legend below
  mainLayout->addWidget(wellLegendGroup_);

}

void ViewPanel::onSelectionModeChanged() {
  const auto* button = qobject_cast<QPushButton*>(sender());
  if (button == btnPolygonSelect_ && !button->isChecked()) {
    setPickingMode(btnPickNode_->isChecked() ? SelectionMode::Node : SelectionMode::Cell);
  } else if (!button || (!button->isChecked() && !btnPolygonSelect_->isChecked())) {
    setPickingMode(SelectionMode::None);
  } else if (button == btnPickNode_) {
    setPickingMode(SelectionMode::Node);
  } else if (button == btnPickCell_) {
    setPickingMode(SelectionMode::Cell);
  } else {
    setPickingMode(SelectionMode::Polygon);
  }
}

void ViewPanel::onViewDirectionChanged(int index) {
  const int data = cmbViewDirection_->itemData(index).toInt();
  if (data < 0) return; // "Custom" is a label for the current rotation
  emit signalSetView(static_cast<ViewDirection>(data));

  // Update max layer range based on view direction
  // This would require knowing the grid dimensions
  // For now, just emit the signal
}

void ViewPanel::onMinLayerChanged(const int value) {
  if (!spinMaxLayer_)
    return;

  spinMaxLayer_->setMinimum(value);
  refreshFullRange();
  emit signalLayerRangeChanged(value, spinMaxLayer_->value());
}

void ViewPanel::onMaxLayerChanged(const int value) {
  if (!spinMinLayer_)
    return;
  spinMinLayer_->setMaximum(value);
  refreshFullRange();
  emit signalLayerRangeChanged(spinMinLayer_->value(), value);
}

void ViewPanel::refreshFullRange() {
  fullRange_ = spinMinLayer_->value() <= 1 && spinMaxLayer_->value() >= spinMaxLayer_->maximum();
  requestedMinLayer_ = spinMinLayer_->value();
  requestedMaxLayer_ = spinMaxLayer_->value();
}

void ViewPanel::updateLayerRange(const int maxLayers) {
  if (!spinMinLayer_ || !spinMaxLayer_)
    return;

  // Block signals to prevent triggering while updating
  spinMinLayer_->blockSignals(true);
  spinMaxLayer_->blockSignals(true);

  // Store current values
  //int currentMin = spinMinLayer_->value();
  //int currentMax = spinMaxLayer_->value();

  // Update ranges
  spinMinLayer_->setMinimum(1);
  spinMinLayer_->setMaximum(maxLayers);
  spinMaxLayer_->setMinimum(1);
  spinMaxLayer_->setMaximum(maxLayers);

  // Reset to full range when view direction changes
  spinMinLayer_->setValue(1);
  spinMaxLayer_->setValue(maxLayers);

  // Unblock signals
  spinMinLayer_->blockSignals(false);
  spinMaxLayer_->blockSignals(false);
  fullRange_ = true;
  requestedMinLayer_ = 1;
  requestedMaxLayer_ = maxLayers;

  // Emit the change
  emit signalLayerRangeChanged(1, maxLayers);
}

void ViewPanel::keepLayerRange(const int maxLayers) {
  if (!spinMinLayer_ || !spinMaxLayer_)
    return;
  const auto range = GridLayers::rangeAfterEdit(requestedMinLayer_, requestedMaxLayer_, fullRange_, maxLayers);
  spinMinLayer_->blockSignals(true);
  spinMaxLayer_->blockSignals(true);
  spinMinLayer_->setMinimum(1);
  spinMinLayer_->setMaximum(range.max);
  spinMaxLayer_->setMinimum(range.min);
  spinMaxLayer_->setMaximum(maxLayers);
  spinMinLayer_->setValue(range.min);
  spinMaxLayer_->setValue(range.max);
  spinMinLayer_->blockSignals(false);
  spinMaxLayer_->blockSignals(false);
  emit signalLayerRangeChanged(range.min, range.max);
}

void ViewPanel::updateWellLegend(const int notAssigned, const int pumping, const int monitoring, const int both) const {
  static auto notAssignedFmt = QStringLiteral("Not Assigned: %1");
  static auto pumpingFmt = QStringLiteral("Pumping: %1");
  static auto monitoringFmt = QStringLiteral("Monitoring: %1");
  static auto bothFmt = QStringLiteral("Both: %1");

  if (lblNotAssignedWells_) {
    lblNotAssignedWells_->setText(notAssignedFmt.arg(notAssigned));
  }
  if (lblPumpingWells_) {
    lblPumpingWells_->setText(pumpingFmt.arg(pumping));
  }
  if (lblMonitoringWells_) {
    lblMonitoringWells_->setText(monitoringFmt.arg(monitoring));
  }
  if (lblBothWells_) {
    lblBothWells_->setText(bothFmt.arg(both));
  }
}

void ViewPanel::showCustomView() const {
  cmbViewDirection_->blockSignals(true);
  cmbViewDirection_->setCurrentIndex(cmbViewDirection_->findData(-1));
  cmbViewDirection_->blockSignals(false);
}

void ViewPanel::setViewDirection(const ViewDirection direction) const {
  // Find the index that matches this direction
  for (int i = 0; i < cmbViewDirection_->count(); ++i) {
    if (static_cast<ViewDirection>(cmbViewDirection_->itemData(i).toInt()) == direction) {
      cmbViewDirection_->blockSignals(true); // Prevent signal emission
      cmbViewDirection_->setCurrentIndex(i);
      cmbViewDirection_->blockSignals(false);
      break;
    }
  }
}

void ViewPanel::setLayerRange(int minLayer, int maxLayer) {
  if (!spinMinLayer_ || !spinMaxLayer_)
    return;

  // Block signals during update
  spinMinLayer_->blockSignals(true);
  spinMaxLayer_->blockSignals(true);

  // Both ends inside [1, layer count], the same rule the viewport applies. The layer count is the max
  // spin's upper bound; the min spin's own maximum follows the current max value, so it is not used.
  const auto range = GridLayers::clampRange(minLayer, maxLayer, spinMaxLayer_->maximum());
  minLayer = range.min;
  maxLayer = range.max;

  // Re-open the bounds the two boxes limit each other with, then set the values
  spinMinLayer_->setMaximum(maxLayer);
  spinMaxLayer_->setMinimum(minLayer);
  spinMinLayer_->setValue(minLayer);
  spinMaxLayer_->setValue(maxLayer);

  // Unblock signals
  spinMinLayer_->blockSignals(false);
  spinMaxLayer_->blockSignals(false);
  refreshFullRange();

  // Emit change signal
  emit signalLayerRangeChanged(minLayer, maxLayer);
}

bool ViewPanel::getShowCellBoundaries() const {
  return chkShowGridLines_ ? chkShowGridLines_->isChecked() : true;
}

void ViewPanel::setShowCellBoundaries(const bool show) const {
  if (chkShowGridLines_) {
    chkShowGridLines_->blockSignals(true);
    chkShowGridLines_->setChecked(show);
    chkShowGridLines_->blockSignals(false);
  }
}

void ViewPanel::showPickingMode(const SelectionMode mode, const SelectionMode target) {
  btnPickNode_->setChecked(target == SelectionMode::Node);
  btnPickCell_->setChecked(target == SelectionMode::Cell);
  btnPolygonSelect_->setChecked(mode == SelectionMode::Polygon);
  btnPolygonSelect_->setEnabled(mode != SelectionMode::None);
  btnPolygonSelect_->setToolTip(mode == SelectionMode::None ? tr("Pick Nodes or Cells first") : tr("Draw a polygon around the selection"));
  chkApplyAllLayers_->setEnabled(mode != SelectionMode::None);
}

void ViewPanel::setPickingMode(const SelectionMode mode) {
  switch (mode) {
    case SelectionMode::Node:
      emit signalEnableNodePicking();
      break;
    case SelectionMode::Cell:
      emit signalEnableCellPicking();
      break;
    case SelectionMode::Polygon:
      emit signalEnablePolygonSelection();
      break;
    case SelectionMode::None:
      emit signalDisablePickingMode();
      break;
  }
}

void ViewPanel::clearSelection() {
  emit signalClearSelection();
}
