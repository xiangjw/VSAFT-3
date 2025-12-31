#include "ControlPanel.h"
#include "WellPanel.h"      // ADD THIS
#include "StressPanel.h"    // ADD THIS
#include "ProjectManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>

ControlPanel::ControlPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    loadSettings();
}

void ControlPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    // ========== ADD: Well Panel ==========
    wellPanel_ = new WellPanel(this);
    mainLayout->addWidget(wellPanel_);

    // ========== ADD: Stress Panel ==========
    stressPanel_ = new StressPanel(this);
    mainLayout->addWidget(stressPanel_);

    // ========== Output Control ==========
    outputGroup_ = new QGroupBox("Output Control", this);
    auto* outputLayout = new QFormLayout(outputGroup_);
    
    chkOutput_ = new QCheckBox("Enable Output", this);
    chkOutput_->setChecked(true);
    outputLayout->addRow(chkOutput_);
    
    cmbOutputType_ = new QComboBox(this);
    cmbOutputType_->addItem("Head");
    cmbOutputType_->addItem("Velocity");
    cmbOutputType_->addItem("Both");
    outputLayout->addRow("Output Type:", cmbOutputType_);
    
    spnOutputSteps_ = new QSpinBox(this);
    spnOutputSteps_->setRange(1, 10000);
    spnOutputSteps_->setValue(10);
    spnOutputSteps_->setSuffix(" steps");
    outputLayout->addRow("Output Every:", spnOutputSteps_);
    
    mainLayout->addWidget(outputGroup_);

    // ========== SLE Control ==========
    sleGroup_ = new QGroupBox("Linear Equation Solver (SLE) Control", this);
    auto* sleLayout = new QFormLayout(sleGroup_);
    
    cmbSolver_ = new QComboBox(this);
    cmbSolver_->addItem("Direct Solver");
    cmbSolver_->addItem("Iterative Solver (PCG)");
    cmbSolver_->addItem("Iterative Solver (GMRES)");
    sleLayout->addRow("Solver:", cmbSolver_);
    
    chkSLEMethod_ = new QCheckBox("Use Alternative SLE Method", this);
    sleLayout->addRow(chkSLEMethod_);
    
    mainLayout->addWidget(sleGroup_);

    // ========== Inverse Control (shown only for inverse problems) ==========
    inverseGroup_ = new QGroupBox("Inverse Problem Control", this);
    auto* inverseLayout = new QFormLayout(inverseGroup_);
    
    spnConductivityStabilizer_ = new QSpinBox(this);
    spnConductivityStabilizer_->setRange(0, 100);
    spnConductivityStabilizer_->setValue(0);
    inverseLayout->addRow("Conductivity Stabilizer:", spnConductivityStabilizer_);
    
    spnHeadStabilizer_ = new QSpinBox(this);
    spnHeadStabilizer_->setRange(0, 100);
    spnHeadStabilizer_->setValue(0);
    inverseLayout->addRow("Head Stabilizer:", spnHeadStabilizer_);
    
    spnDynamicStabilizer_ = new QSpinBox(this);
    spnDynamicStabilizer_->setRange(0, 100);
    spnDynamicStabilizer_->setValue(0);
    inverseLayout->addRow("Dynamic Stabilizer:", spnDynamicStabilizer_);
    
    spnVarianceTolerance_ = new QSpinBox(this);
    spnVarianceTolerance_->setRange(0, 100);
    spnVarianceTolerance_->setValue(0);
    inverseLayout->addRow("Variance Tolerance:", spnVarianceTolerance_);
    
    spnHeadToleranceInverse_ = new QSpinBox(this);
    spnHeadToleranceInverse_->setRange(0, 100);
    spnHeadToleranceInverse_->setValue(0);
    inverseLayout->addRow("Head Tolerance:", spnHeadToleranceInverse_);
    
    inverseGroup_->setVisible(false);  // Hidden by default
    mainLayout->addWidget(inverseGroup_);

    // ========== Advanced Options ==========
    btnAdvanced_ = new QPushButton("Advanced Options", this);
    btnAdvanced_->setCheckable(true);
    btnAdvanced_->setChecked(false);
    QIcon icon;
    icon.addPixmap(QPixmap(":/icons/down.png"), QIcon::Normal, QIcon::Off);
    icon.addPixmap(QPixmap(":/icons/up.png"), QIcon::Normal, QIcon::On);
    btnAdvanced_->setIcon(icon);
    mainLayout->addWidget(btnAdvanced_);
    
    advancedGroup_ = new QGroupBox("Advanced Options", this);
    auto* advancedLayout = new QVBoxLayout(advancedGroup_);
    
    chkPerturbations_ = new QCheckBox("Calculate Linearized Perturbations", this);
    advancedLayout->addWidget(chkPerturbations_);
    
    chkSensitivity_ = new QCheckBox("Stop After Sensitivity Calculation", this);
    advancedLayout->addWidget(chkSensitivity_);
    
    chkCovariance_ = new QCheckBox("Stop After Covariance Calculation", this);
    advancedLayout->addWidget(chkCovariance_);
    
    chkCokriging_ = new QCheckBox("Stop After Cokriging Calculation", this);
    advancedLayout->addWidget(chkCokriging_);
    
    chkPrintout_ = new QCheckBox("Printout mat.out, rdata_f.out, rdata_a.out", this);
    advancedLayout->addWidget(chkPrintout_);
    
    // Advanced Output Data
    advancedOutputGroup_ = new QGroupBox("Output Data", this);
    auto* advOutLayout = new QVBoxLayout(advancedOutputGroup_);
    
    chkHeadCovariance_ = new QCheckBox("Head Covariance", this);
    advOutLayout->addWidget(chkHeadCovariance_);
    
    chkWaterContentCovariance_ = new QCheckBox("Water Content Covariance", this);
    advOutLayout->addWidget(chkWaterContentCovariance_);
    
    chkUnsaturatedCovariance_ = new QCheckBox("Unsaturated Covariance", this);
    advOutLayout->addWidget(chkUnsaturatedCovariance_);
    
    advancedLayout->addWidget(advancedOutputGroup_);
    advancedGroup_->setVisible(false);
    mainLayout->addWidget(advancedGroup_);

    mainLayout->addStretch();

    // Connect signals
    connect(btnAdvanced_, &QPushButton::toggled, this, &ControlPanel::onAdvancedToggled);
    connect(chkOutput_, &QCheckBox::checkStateChanged, this, &ControlPanel::onOutputCheckChanged);
    
    connectAutoSave();
}

void ControlPanel::connectAutoSave() {
    // Auto-save when values change
    connect(chkOutput_, &QCheckBox::toggled, this, &ControlPanel::saveSettings);
    connect(cmbOutputType_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ControlPanel::saveSettings);
    connect(spnOutputSteps_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &ControlPanel::saveSettings);
    connect(cmbSolver_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ControlPanel::saveSettings);
    connect(chkSLEMethod_, &QCheckBox::toggled, this, &ControlPanel::saveSettings);
}

void ControlPanel::loadSettings() {
    // TODO: Load from ProjectManager
    // For now, use defaults
}

void ControlPanel::saveSettings() {
    // TODO: Save to ProjectManager
}

void ControlPanel::onAdvancedToggled(bool checked) {
    advancedGroup_->setVisible(checked);
}

void ControlPanel::onOutputCheckChanged(int state) {
    bool enabled = (state == Qt::Checked);
    cmbOutputType_->setEnabled(enabled);
    spnOutputSteps_->setEnabled(enabled);
}