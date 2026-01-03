#include "ViewPanel.h"
#include "Types.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QSpinBox>

ViewPanel::ViewPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
}

void ViewPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    // ========== Camera Controls ==========
    cameraGroup_ = new QGroupBox("Camera", this);
    auto* cameraLayout = new QVBoxLayout(cameraGroup_);
    cameraLayout->setSpacing(5);
    
    // Camera controls row: combobox on left, reset button on right
    auto* cameraRowLayout = new QHBoxLayout();
    cameraRowLayout->setSpacing(5);
    
    // View direction combobox
    cmbViewDirection_ = new QComboBox(this);
    cmbViewDirection_->addItem("Top", static_cast<int>(ViewDirection::Top));
    cmbViewDirection_->addItem("Bottom", static_cast<int>(ViewDirection::Bottom));
    cmbViewDirection_->addItem("Front", static_cast<int>(ViewDirection::Front));
    cmbViewDirection_->addItem("Back", static_cast<int>(ViewDirection::Back));
    cmbViewDirection_->addItem("Left", static_cast<int>(ViewDirection::Left));
    cmbViewDirection_->addItem("Right", static_cast<int>(ViewDirection::Right));
    cmbViewDirection_->setCurrentIndex(0);  // Default to Top
    cmbViewDirection_->setToolTip("Select camera view direction");
    cameraRowLayout->addWidget(cmbViewDirection_, 1);  // Stretch factor 1
    
    // Reset Camera button with expand icon
    btnDefaultView_ = new QPushButton(QIcon(":/icons/expand.png"), "", this);
    btnDefaultView_->setToolTip("Reset camera to default view");
    btnDefaultView_->setIconSize(QSize(20, 20));
    
    // Calculate button width to match combobox item width
    QFontMetrics fm(cmbViewDirection_->font());
    int maxTextWidth = 0;
    for (int i = 0; i < cmbViewDirection_->count(); ++i) {
        int textWidth = fm.horizontalAdvance(cmbViewDirection_->itemText(i));
        maxTextWidth = qMax(maxTextWidth, textWidth);
    }
    int comboboxWidth = maxTextWidth + 50;
    btnDefaultView_->setFixedWidth(comboboxWidth);
    btnDefaultView_->setFixedHeight(cmbViewDirection_->sizeHint().height());
    
    cameraRowLayout->addWidget(btnDefaultView_);
    cameraLayout->addLayout(cameraRowLayout);
    
    // Layer visibility controls (Minimum and Maximum on one line)
    auto* layerRowLayout = new QHBoxLayout();
    layerRowLayout->setSpacing(5);
    
    lblMinLayer_ = new QLabel("Min:", this);
    spinMinLayer_ = new QSpinBox(this);
    spinMinLayer_->setMinimum(1);
    spinMinLayer_->setMaximum(1);
    spinMinLayer_->setValue(1);
    spinMinLayer_->setToolTip("First visible layer");
    
    lblMaxLayer_ = new QLabel("Max:", this);
    spinMaxLayer_ = new QSpinBox(this);
    spinMaxLayer_->setMinimum(1);
    spinMaxLayer_->setMaximum(1);
    spinMaxLayer_->setValue(1);
    spinMaxLayer_->setToolTip("Last visible layer");
    
    layerRowLayout->addWidget(lblMinLayer_);
    layerRowLayout->addWidget(spinMinLayer_, 1);
    layerRowLayout->addWidget(lblMaxLayer_);
    layerRowLayout->addWidget(spinMaxLayer_, 1);
    
    cameraLayout->addLayout(layerRowLayout);
    mainLayout->addWidget(cameraGroup_);
    
    connect(btnDefaultView_, &QPushButton::clicked, this, &ViewPanel::signalDefaultView);
    connect(cmbViewDirection_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ViewPanel::onViewDirectionChanged);
    connect(spinMinLayer_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &ViewPanel::onMinLayerChanged);
    connect(spinMaxLayer_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &ViewPanel::onMaxLayerChanged);

    // ========== Selection Controls ==========
    selectionGroup_ = new QGroupBox("Selection", this);
    auto* selectionLayout = new QVBoxLayout(selectionGroup_);
    selectionLayout->setSpacing(5);
    
    btnPickNode_ = new QPushButton("Node Picking", this);
    btnPickNode_->setToolTip("Click to select nodes");
    btnPickNode_->setCheckable(true);
    selectionLayout->addWidget(btnPickNode_);
    
    btnPickCell_ = new QPushButton("Cell Picking", this);
    btnPickCell_->setToolTip("Click to select cells");
    btnPickCell_->setCheckable(true);
    selectionLayout->addWidget(btnPickCell_);
    
    // NEW: Polygon selection
    btnPolygonSelect_ = new QPushButton("Polygon Selection", this);
    btnPolygonSelect_->setToolTip("Draw polygon to select multiple cells/nodes");
    btnPolygonSelect_->setCheckable(true);
    selectionLayout->addWidget(btnPolygonSelect_);
    
    btnClearSelection_ = new QPushButton("Clear Selection", this);
    btnClearSelection_->setToolTip("Clear all selected entities");
    selectionLayout->addWidget(btnClearSelection_);
    
    // NEW: Apply to all layers checkbox
    chkApplyAllLayers_ = new QCheckBox("Apply to All Layers", this);
    chkApplyAllLayers_->setToolTip("Apply material/BC assignment to all layers (Min-Max range)");
    chkApplyAllLayers_->setChecked(false);
    selectionLayout->addWidget(chkApplyAllLayers_);
    
    mainLayout->addWidget(selectionGroup_);
    
    connect(btnPickNode_, &QPushButton::clicked, this, &ViewPanel::onSelectionModeChanged);
    connect(btnPickCell_, &QPushButton::clicked, this, &ViewPanel::onSelectionModeChanged);
    connect(btnPolygonSelect_, &QPushButton::clicked, this, &ViewPanel::onSelectionModeChanged);
    connect(btnClearSelection_, &QPushButton::clicked, this, &ViewPanel::signalClearSelection);
    connect(chkApplyAllLayers_, &QCheckBox::toggled, this, &ViewPanel::signalApplyToAllLayersChanged);

    // ========== Display Options ==========
    displayGroup_ = new QGroupBox("Display", this);
    auto* displayLayout = new QVBoxLayout(displayGroup_);
    displayLayout->setSpacing(5);
    
    // Remove "Show Cell Boundaries" checkbox - keep only "Show Grid Lines"
    chkShowGridLines_ = new QCheckBox("Show Cell Boundaries", this);  // Renamed label
    chkShowGridLines_->setChecked(true);
    chkShowGridLines_->setToolTip("Toggle visibility of cell edges");
    displayLayout->addWidget(chkShowGridLines_);
    
    mainLayout->addWidget(displayGroup_);
    
    // Connect to VTKView via MainWindow
    connect(chkShowGridLines_, &QCheckBox::toggled, this, &ViewPanel::signalToggleCellBoundaries);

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
    
    mainLayout->addWidget(wellLegendGroup_);

    mainLayout->addStretch();
}

void ViewPanel::onSelectionModeChanged() {
    QPushButton* sender = qobject_cast<QPushButton*>(QObject::sender());
    if (!sender) return;
    
    // Uncheck all other selection modes
    if (sender == btnPickNode_) {
        btnPickCell_->setChecked(false);
        btnPolygonSelect_->setChecked(false);
        if (btnPickNode_->isChecked()) {
            currentPickingMode_ = SelectionMode::Node;  // ← Use SelectionMode
            emit signalEnableNodePicking();
        } else {
            currentPickingMode_ = SelectionMode::None;  // ← Use SelectionMode
        }
    } else if (sender == btnPickCell_) {
        btnPickNode_->setChecked(false);
        btnPolygonSelect_->setChecked(false);
        if (btnPickCell_->isChecked()) {
            currentPickingMode_ = SelectionMode::Cell;  // ← Use SelectionMode
            emit signalEnableCellPicking();
        } else {
            currentPickingMode_ = SelectionMode::None;  // ← Use SelectionMode
        }
    } else if (sender == btnPolygonSelect_) {
        btnPickNode_->setChecked(false);
        btnPickCell_->setChecked(false);
        if (btnPolygonSelect_->isChecked()) {
            currentPickingMode_ = SelectionMode::Polygon;  // ← Use SelectionMode
            emit signalEnablePolygonSelection();
        } else {
            currentPickingMode_ = SelectionMode::None;  // ← Use SelectionMode
        }
    }
    
    emit signalPickingModeChanged(currentPickingMode_);
}

void ViewPanel::onViewDirectionChanged(int index) {
    auto direction = static_cast<ViewDirection>(index);
    emit signalSetView(direction);
    
    // Update max layer range based on view direction
    // This would require knowing the grid dimensions
    // For now, just emit the signal
}

void ViewPanel::onMinLayerChanged(int value) {
    if (!spinMaxLayer_) return;
    
    spinMaxLayer_->setMinimum(value);
    emit signalLayerRangeChanged(value, spinMaxLayer_->value());
}

void ViewPanel::onMaxLayerChanged(int value) {
    if (!spinMinLayer_) return;
    spinMinLayer_->setMaximum(value);
    emit signalLayerRangeChanged(spinMinLayer_->value(), value);
}

void ViewPanel::updateLayerRange(int maxLayers) {
    if (!spinMinLayer_ || !spinMaxLayer_) return;
    
    // Block signals to prevent triggering while updating
    spinMinLayer_->blockSignals(true);
    spinMaxLayer_->blockSignals(true);
    
    // Store current values
    int currentMin = spinMinLayer_->value();
    int currentMax = spinMaxLayer_->value();
    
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
    
    // Emit the change
    emit signalLayerRangeChanged(1, maxLayers);
}

void ViewPanel::updateWellLegend(int notAssigned, int pumping, int monitoring, int both) {
    if (lblNotAssignedWells_) {
        lblNotAssignedWells_->setText(QString("Not Assigned: %1").arg(notAssigned));
    }
    if (lblPumpingWells_) {
        lblPumpingWells_->setText(QString("Pumping: %1").arg(pumping));
    }
    if (lblMonitoringWells_) {
        lblMonitoringWells_->setText(QString("Monitoring: %1").arg(monitoring));
    }
    if (lblBothWells_) {
        lblBothWells_->setText(QString("Both: %1").arg(both));
    }
}

void ViewPanel::setViewDirection(ViewDirection direction) {
    // Find the index that matches this direction
    for (int i = 0; i < cmbViewDirection_->count(); ++i) {
        if (static_cast<ViewDirection>(cmbViewDirection_->itemData(i).toInt()) == direction) {
            cmbViewDirection_->blockSignals(true);  // Prevent signal emission
            cmbViewDirection_->setCurrentIndex(i);
            cmbViewDirection_->blockSignals(false);
            break;
        }
    }
}

void ViewPanel::setLayerRange(int minLayer, int maxLayer) {
    if (!spinMinLayer_ || !spinMaxLayer_) return;
    
    // Block signals during update
    spinMinLayer_->blockSignals(true);
    spinMaxLayer_->blockSignals(true);
    
    // Validate range
    if (minLayer < spinMinLayer_->minimum()) minLayer = spinMinLayer_->minimum();
    if (maxLayer > spinMaxLayer_->maximum()) maxLayer = spinMaxLayer_->maximum();
    if (minLayer > maxLayer) minLayer = maxLayer;
    
    // Update values
    spinMinLayer_->setValue(minLayer);
    spinMaxLayer_->setValue(maxLayer);
    
    // Unblock signals
    spinMinLayer_->blockSignals(false);
    spinMaxLayer_->blockSignals(false);
    
    // Emit change signal
    emit signalLayerRangeChanged(minLayer, maxLayer);
}

bool ViewPanel::getShowCellBoundaries() const {
    return chkShowGridLines_ ? chkShowGridLines_->isChecked() : true;
}

void ViewPanel::setShowCellBoundaries(bool show) {
    if (chkShowGridLines_) {
        chkShowGridLines_->blockSignals(true);
        chkShowGridLines_->setChecked(show);
        chkShowGridLines_->blockSignals(false);
    }
}

void ViewPanel::setPickingMode(SelectionMode mode) {
    // Update current mode
    currentPickingMode_ = mode;
    
    // Update button states
    if (btnPickNode_) btnPickNode_->setChecked(mode == SelectionMode::Node);
    if (btnPickCell_) btnPickCell_->setChecked(mode == SelectionMode::Cell);
    if (btnPolygonSelect_) btnPolygonSelect_->setChecked(mode == SelectionMode::Polygon);
    
    // Emit appropriate signal based on mode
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
            // No picking mode active
            break;
    }
    
    emit signalPickingModeChanged(mode);
}

void ViewPanel::clearSelection() {
    // Uncheck all picking mode buttons
    if (btnPickNode_) btnPickNode_->setChecked(false);
    if (btnPickCell_) btnPickCell_->setChecked(false);
    if (btnPolygonSelect_) btnPolygonSelect_->setChecked(false);
    
    currentPickingMode_ = SelectionMode::None;
    
    // Emit clear selection signal
    emit signalClearSelection();
}
