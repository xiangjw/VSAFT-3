#include "ViewPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>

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
    
    // Reset Camera button with expand icon - width matches combobox dropdown width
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
    // Add padding for combobox arrow and margins (approximately 40-50 pixels)
    int comboboxWidth = maxTextWidth + 50;
    btnDefaultView_->setFixedWidth(comboboxWidth);
    btnDefaultView_->setFixedHeight(cmbViewDirection_->sizeHint().height());
    
    cameraRowLayout->addWidget(btnDefaultView_);
    
    cameraLayout->addLayout(cameraRowLayout);
    mainLayout->addWidget(cameraGroup_);
    
    connect(btnDefaultView_, &QPushButton::clicked, this, &ViewPanel::signalDefaultView);
    connect(cmbViewDirection_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ViewPanel::onViewDirectionChanged);

    // ========== Selection Controls ==========
    selectionGroup_ = new QGroupBox("Selection", this);
    auto* selectionLayout = new QVBoxLayout(selectionGroup_);
    selectionLayout->setSpacing(5);
    
    btnPickNode_ = new QPushButton("Node Picking", this);
    btnPickNode_->setToolTip("Click to select nodes (Shift=add, Ctrl=remove)");
    btnPickNode_->setCheckable(true);
    selectionLayout->addWidget(btnPickNode_);
    
    btnPickCell_ = new QPushButton("Cell Picking", this);
    btnPickCell_->setToolTip("Click to select cells (Shift=add, Ctrl=remove)");
    btnPickCell_->setCheckable(true);
    selectionLayout->addWidget(btnPickCell_);
    
    btnClearSelection_ = new QPushButton("Clear Selection", this);
    btnClearSelection_->setToolTip("Clear all selected entities");
    selectionLayout->addWidget(btnClearSelection_);
    
    mainLayout->addWidget(selectionGroup_);
    
    connect(btnPickNode_, &QPushButton::clicked, this, &ViewPanel::onSelectionModeChanged);
    connect(btnPickCell_, &QPushButton::clicked, this, &ViewPanel::onSelectionModeChanged);
    connect(btnClearSelection_, &QPushButton::clicked, this, &ViewPanel::signalClearSelection);

    // ========== Display Options ==========
    displayGroup_ = new QGroupBox("Display", this);
    auto* displayLayout = new QVBoxLayout(displayGroup_);
    displayLayout->setSpacing(5);
    
    chkShowBoundaries_ = new QCheckBox("Show Cell Boundaries", this);
    chkShowBoundaries_->setChecked(true);
    chkShowBoundaries_->setToolTip("Toggle visibility of cell edges");
    displayLayout->addWidget(chkShowBoundaries_);
    
    mainLayout->addWidget(displayGroup_);
    
    connect(chkShowBoundaries_, &QCheckBox::toggled, this, &ViewPanel::signalToggleCellBoundaries);

    // ========== Clipping Controls ==========
    clippingGroup_ = new QGroupBox("Clipping Planes", this);
    auto* clippingLayout = new QVBoxLayout(clippingGroup_);
    clippingLayout->setSpacing(5);
    
    chkClipX_ = new QCheckBox("Clip X", this);
    chkClipY_ = new QCheckBox("Clip Y", this);
    chkClipZ_ = new QCheckBox("Clip Z", this);
    
    clippingLayout->addWidget(chkClipX_);
    clippingLayout->addWidget(chkClipY_);
    clippingLayout->addWidget(chkClipZ_);
    
    mainLayout->addWidget(clippingGroup_);
    
    connect(chkClipX_, &QCheckBox::toggled, this, [this](bool enabled) {
        emit signalClipEnabled(Axis::X, enabled);
    });
    connect(chkClipY_, &QCheckBox::toggled, this, [this](bool enabled) {
        emit signalClipEnabled(Axis::Y, enabled);
    });
    connect(chkClipZ_, &QCheckBox::toggled, this, [this](bool enabled) {
        emit signalClipEnabled(Axis::Z, enabled);
    });

    // ========== Well Legend ==========
    wellLegendGroup_ = new QGroupBox("Well Legend", this);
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
    // Ensure only one selection mode is active at a time
    QPushButton* sender = qobject_cast<QPushButton*>(QObject::sender());
    if (!sender) return;
    
    if (sender == btnPickNode_) {
        btnPickCell_->setChecked(false);
        if (btnPickNode_->isChecked()) {
            emit signalEnableNodePicking();
        }
    } else if (sender == btnPickCell_) {
        btnPickNode_->setChecked(false);
        if (btnPickCell_->isChecked()) {
            emit signalEnableCellPicking();
        }
    }
}

void ViewPanel::onViewDirectionChanged(int index) {
    if (index >= 0) {
        ViewDirection direction = static_cast<ViewDirection>(cmbViewDirection_->itemData(index).toInt());
        emit signalSetView(direction);
    }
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
