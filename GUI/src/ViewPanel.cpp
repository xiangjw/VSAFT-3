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
    mainLayout->setSpacing(5);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    // ========== Camera Controls ==========
    cameraGroup_ = new QGroupBox("Camera", this);
    auto* cameraLayout = new QVBoxLayout(cameraGroup_);
    
    // REMOVED: Reset Camera button
    // REMOVED: Default View button (moved to Display Options)
    
    auto* viewButtonsLayout = new QHBoxLayout();
    btnViewTop_ = new QPushButton("Top", this);
    btnViewFront_ = new QPushButton("Front", this);
    btnViewRight_ = new QPushButton("Right", this);
    
    btnViewTop_->setToolTip("View from top");
    btnViewFront_->setToolTip("View from front");
    btnViewRight_->setToolTip("View from right");
    
    viewButtonsLayout->addWidget(btnViewTop_);
    viewButtonsLayout->addWidget(btnViewFront_);
    viewButtonsLayout->addWidget(btnViewRight_);
    cameraLayout->addLayout(viewButtonsLayout);
    
    mainLayout->addWidget(cameraGroup_);

    // ========== Selection Controls ==========
    selectionGroup_ = new QGroupBox("Selection Mode", this);
    auto* selectionLayout = new QVBoxLayout(selectionGroup_);
    
    auto* pickLayout = new QHBoxLayout();
    btnPickFace_ = new QPushButton("Face", this);
    btnPickNode_ = new QPushButton("Node", this);
    btnPickCell_ = new QPushButton("Cell", this);
    
    btnPickFace_->setCheckable(true);
    btnPickNode_->setCheckable(true);
    btnPickCell_->setCheckable(true);
    btnPickCell_->setChecked(true);
    
    btnPickFace_->setToolTip("Pick individual faces");
    btnPickNode_->setToolTip("Pick individual nodes");
    btnPickCell_->setToolTip("Pick cells (Shift=add, Ctrl=remove)");
    
    pickLayout->addWidget(btnPickFace_);
    pickLayout->addWidget(btnPickNode_);
    pickLayout->addWidget(btnPickCell_);
    selectionLayout->addLayout(pickLayout);
    
    auto* faceGroupLayout = new QHBoxLayout();
    faceGroupLayout->addWidget(new QLabel("Face Group:", this));
    cmbFaceGroups_ = new QComboBox(this);
    cmbFaceGroups_->addItem("Top");
    cmbFaceGroups_->addItem("Bottom");
    cmbFaceGroups_->addItem("X Min");
    cmbFaceGroups_->addItem("X Max");
    cmbFaceGroups_->addItem("Y Min");
    cmbFaceGroups_->addItem("Y Max");
    cmbFaceGroups_->setToolTip("Select all faces in a group");
    faceGroupLayout->addWidget(cmbFaceGroups_);
    selectionLayout->addLayout(faceGroupLayout);
    
    btnClearSelection_ = new QPushButton("Clear Selection", this);
    btnClearSelection_->setToolTip("Clear all selected cells/faces/nodes");
    selectionLayout->addWidget(btnClearSelection_);
    
    mainLayout->addWidget(selectionGroup_);

    // ========== Display Options ==========
    displayGroup_ = new QGroupBox("Display Options", this);
    auto* displayLayout = new QVBoxLayout(displayGroup_);
    
    // Default View button - MOVED HERE, icon only
    btnDefaultView_ = new QPushButton(this);
    btnDefaultView_->setIcon(QIcon(":/icons/expand.png"));
    btnDefaultView_->setToolTip("Reset to default view: zoom extent, show all cells, view from top");
    btnDefaultView_->setIconSize(QSize(24, 24));
    btnDefaultView_->setFixedSize(32, 32);
    btnDefaultView_->setFlat(false);
    displayLayout->addWidget(btnDefaultView_);
    
    chkShowBoundaries_ = new QCheckBox("Show Cell Boundaries", this);
    chkShowBoundaries_->setChecked(true);
    chkShowBoundaries_->setToolTip("Show/hide cell edges");
    displayLayout->addWidget(chkShowBoundaries_);
    
    mainLayout->addWidget(displayGroup_);

    // ========== Clipping Planes ==========
    clippingGroup_ = new QGroupBox("Section Planes", this);
    auto* clippingLayout = new QVBoxLayout(clippingGroup_);
    
    chkClipX_ = new QCheckBox("Clip X", this);
    chkClipY_ = new QCheckBox("Clip Y", this);
    chkClipZ_ = new QCheckBox("Clip Z", this);
    
    chkClipX_->setToolTip("Enable/disable X-axis clipping");
    chkClipY_->setToolTip("Enable/disable Y-axis clipping");
    chkClipZ_->setToolTip("Enable/disable Z-axis clipping");
    
    clippingLayout->addWidget(chkClipX_);
    clippingLayout->addWidget(chkClipY_);
    clippingLayout->addWidget(chkClipZ_);
    
    mainLayout->addWidget(clippingGroup_);

    mainLayout->addStretch();

    // Connect signals
    connect(btnDefaultView_, &QPushButton::clicked, this, &ViewPanel::signalDefaultView);
    // REMOVED: btnResetCamera_ connection
    connect(btnViewTop_, &QPushButton::clicked, this, [this]() { emit signalSetView(ViewDirection::Top); });
    connect(btnViewFront_, &QPushButton::clicked, this, [this]() { emit signalSetView(ViewDirection::Front); });
    connect(btnViewRight_, &QPushButton::clicked, this, [this]() { emit signalSetView(ViewDirection::Right); });
    
    connect(btnPickFace_, &QPushButton::clicked, this, &ViewPanel::onSelectionModeChanged);
    connect(btnPickNode_, &QPushButton::clicked, this, &ViewPanel::onSelectionModeChanged);
    connect(btnPickCell_, &QPushButton::clicked, this, &ViewPanel::onSelectionModeChanged);
    connect(btnClearSelection_, &QPushButton::clicked, this, &ViewPanel::signalClearSelection);
    
    connect(cmbFaceGroups_, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &ViewPanel::onFaceGroupSelected);
    
    connect(chkShowBoundaries_, &QCheckBox::toggled, this, &ViewPanel::signalToggleCellBoundaries);
    
    connect(chkClipX_, &QCheckBox::toggled, this, [this](bool checked) {
        emit signalClipEnabled(Axis::X, checked);
    });
    connect(chkClipY_, &QCheckBox::toggled, this, [this](bool checked) {
        emit signalClipEnabled(Axis::Y, checked);
    });
    connect(chkClipZ_, &QCheckBox::toggled, this, [this](bool checked) {
        emit signalClipEnabled(Axis::Z, checked);
    });
}

void ViewPanel::onSelectionModeChanged() {
    // Make selection buttons mutually exclusive
    if (sender() == btnPickFace_) {
        btnPickNode_->setChecked(false);
        btnPickCell_->setChecked(false);
        emit signalEnableFacePicking();
    } else if (sender() == btnPickNode_) {
        btnPickFace_->setChecked(false);
        btnPickCell_->setChecked(false);
        emit signalEnableNodePicking();
    } else if (sender() == btnPickCell_) {
        btnPickFace_->setChecked(false);
        btnPickNode_->setChecked(false);
        emit signalEnableCellPicking();
    }
}

void ViewPanel::onFaceGroupSelected() {
    int index = cmbFaceGroups_->currentIndex();
    FaceGroup group = static_cast<FaceGroup>(index);
    emit signalSelectFaceGroup(group);
}
