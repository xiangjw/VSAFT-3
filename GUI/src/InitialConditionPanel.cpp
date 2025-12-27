#include "InitialConditionPanel.h"
#include "ProjectManager.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>

InitialConditionPanel::InitialConditionPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    loadInitialConditions();
}

void InitialConditionPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // ========== Uniform Initial Conditions ==========
    uniformGroup_ = new QGroupBox("Uniform Initial Conditions", this);
    auto* uniformLayout = new QFormLayout(uniformGroup_);
    
    spnUniformHead_ = new QDoubleSpinBox(this);
    spnUniformHead_->setRange(-1000.0, 10000.0);
    spnUniformHead_->setValue(100.0);
    spnUniformHead_->setDecimals(2);
    spnUniformHead_->setSuffix(" m");
    spnUniformHead_->setToolTip("Initial hydraulic head for all nodes");
    uniformLayout->addRow("Initial Head:", spnUniformHead_);
    
    spnUniformConcentration_ = new QDoubleSpinBox(this);
    spnUniformConcentration_->setRange(0.0, 100000.0);
    spnUniformConcentration_->setValue(0.0);
    spnUniformConcentration_->setDecimals(3);
    spnUniformConcentration_->setSuffix(" mg/L");
    spnUniformConcentration_->setToolTip("Initial solute concentration for all nodes");
    uniformLayout->addRow("Initial Concentration:", spnUniformConcentration_);
    
    btnApplyUniform_ = new QPushButton("Apply to All Nodes", this);
    btnApplyUniform_->setToolTip("Apply these initial conditions to all nodes");
    uniformLayout->addRow("", btnApplyUniform_);
    
    mainLayout->addWidget(uniformGroup_);

    // ========== Selection-Based Initial Conditions ==========
    selectionGroup_ = new QGroupBox("Apply to Selected Nodes", this);
    auto* selectionLayout = new QFormLayout(selectionGroup_);
    
    auto* selectionInfo = new QLabel("First select nodes, then set specific initial conditions:", this);
    selectionInfo->setWordWrap(true);
    selectionInfo->setStyleSheet("QLabel { font-size: 8pt; color: #666; }");
    selectionLayout->addRow(selectionInfo);
    
    spnSelectionHead_ = new QDoubleSpinBox(this);
    spnSelectionHead_->setRange(-1000.0, 10000.0);
    spnSelectionHead_->setValue(100.0);
    spnSelectionHead_->setDecimals(2);
    spnSelectionHead_->setSuffix(" m");
    spnSelectionHead_->setToolTip("Initial head for selected nodes");
    selectionLayout->addRow("Head:", spnSelectionHead_);
    
    spnSelectionConcentration_ = new QDoubleSpinBox(this);
    spnSelectionConcentration_->setRange(0.0, 100000.0);
    spnSelectionConcentration_->setValue(0.0);
    spnSelectionConcentration_->setDecimals(3);
    spnSelectionConcentration_->setSuffix(" mg/L");
    spnSelectionConcentration_->setToolTip("Initial concentration for selected nodes");
    selectionLayout->addRow("Concentration:", spnSelectionConcentration_);
    
    btnApplyToSelection_ = new QPushButton("Apply to Selected", this);
    btnApplyToSelection_->setToolTip("Apply to currently selected nodes");
    btnApplyToSelection_->setEnabled(false);  // Enable when nodes are selected
    selectionLayout->addRow("", btnApplyToSelection_);
    
    mainLayout->addWidget(selectionGroup_);

    // ========== Info ==========
    lblInfo_ = new QLabel(this);
    lblInfo_->setWordWrap(true);
    lblInfo_->setStyleSheet("QLabel { padding: 5px; background: #f0f0f0; }");
    mainLayout->addWidget(lblInfo_);

    mainLayout->addStretch();

    // Connect signals
    connect(btnApplyUniform_, &QPushButton::clicked, this, &InitialConditionPanel::onApplyUniform);
    connect(btnApplyToSelection_, &QPushButton::clicked, this, &InitialConditionPanel::onApplyToSelection);
}

void InitialConditionPanel::loadInitialConditions() {
    auto& icData = Module::ProjectManager::instance().initialConditionData();
    
    // FIXED: Use correct method names from InitialConditionData.h
    spnUniformHead_->setValue(icData.uniformHead());  // Changed from getUniformHead()
    spnUniformConcentration_->setValue(icData.uniformConcentration());  // Changed from getUniformConcentration()
    
    // Update info - use overrideCount() instead of getNodeWithICCount()
    size_t nodeCount = icData.overrideCount();  // Changed from getNodeWithICCount()
    if (nodeCount > 0) {
        lblInfo_->setText(QString("Info: %1 nodes have specific initial conditions").arg(nodeCount));
    } else {
        lblInfo_->setText("Info: All nodes use uniform initial conditions");
    }
}

void InitialConditionPanel::saveInitialConditions() {
    auto& icData = Module::ProjectManager::instance().initialConditionData();
    
    // FIXED: Cast to double (not float) to match the API
    icData.setUniformHead(spnUniformHead_->value());  // Already double
    icData.setUniformConcentration(spnUniformConcentration_->value());  // Already double
    
    emit signalInitialConditionsChanged();
}

void InitialConditionPanel::onApplyUniform() {
    saveInitialConditions();
    
    // FIXED: Use correct method name
    auto& icData = Module::ProjectManager::instance().initialConditionData();
    icData.clearAllOverrides();  // Changed from clearAllNodeICs()
    
    loadInitialConditions();  // Refresh display
    
    QMessageBox::information(this, "Initial Conditions Applied",
        QString("Uniform initial conditions applied:\n"
                "Head: %1 m\n"
                "Concentration: %2 mg/L")
        .arg(spnUniformHead_->value(), 0, 'f', 2)
        .arg(spnUniformConcentration_->value(), 0, 'f', 3));
}

void InitialConditionPanel::onApplyToSelection() {
    // TODO: Get selected nodes from VTKView
    // For now, show message
    QMessageBox::information(this, "Apply to Selection",
        "This feature will apply initial conditions to selected nodes.\n"
        "Node selection integration coming soon!");
}