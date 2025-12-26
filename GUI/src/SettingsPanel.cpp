#include "SettingsPanel.h"
#include "ProjectManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QCheckBox>
#include <QFileDialog>
#include <QMessageBox>

SettingsPanel::SettingsPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    loadSettings();
}

void SettingsPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // ========== Simulation Type ==========
    simulationGroup_ = new QGroupBox("Simulation Type", this);
    auto* simLayout = new QVBoxLayout(simulationGroup_);
    
    cmbSimulationType_ = new QComboBox(this);
    cmbSimulationType_->addItem("Steady State");
    cmbSimulationType_->addItem("Transient");
    cmbSimulationType_->setToolTip("Select simulation type");
    simLayout->addWidget(cmbSimulationType_);
    
    mainLayout->addWidget(simulationGroup_);

    // ========== Solver Settings ==========
    solverGroup_ = new QGroupBox("Solver Settings", this);
    auto* solverLayout = new QFormLayout(solverGroup_);
    
    spnConvergence_ = new QDoubleSpinBox(this);
    spnConvergence_->setDecimals(10);
    spnConvergence_->setRange(1e-12, 1e-2);
    spnConvergence_->setValue(1e-6);
    spnConvergence_->setToolTip("Convergence criteria for iterative solver");
    solverLayout->addRow("Convergence Criteria:", spnConvergence_);
    
    spnMaxIterations_ = new QSpinBox(this);
    spnMaxIterations_->setRange(10, 100000);
    spnMaxIterations_->setValue(1000);
    spnMaxIterations_->setToolTip("Maximum number of iterations");
    solverLayout->addRow("Max Iterations:", spnMaxIterations_);
    
    spnRelaxation_ = new QDoubleSpinBox(this);
    spnRelaxation_->setRange(0.1, 2.0);
    spnRelaxation_->setValue(1.0);
    spnRelaxation_->setSingleStep(0.1);
    spnRelaxation_->setDecimals(2);
    spnRelaxation_->setToolTip("Relaxation factor (1.0 = no relaxation, <1.0 = under-relaxation)");
    solverLayout->addRow("Relaxation Factor:", spnRelaxation_);
    
    mainLayout->addWidget(solverGroup_);

    // ========== Time Stepping (for transient) ==========
    timeGroup_ = new QGroupBox("Time Stepping", this);
    auto* timeLayout = new QFormLayout(timeGroup_);
    
    spnTimeStep_ = new QDoubleSpinBox(this);
    spnTimeStep_->setRange(0.001, 1000.0);
    spnTimeStep_->setValue(1.0);
    spnTimeStep_->setDecimals(3);
    spnTimeStep_->setSuffix(" days");
    spnTimeStep_->setToolTip("Time step size");
    timeLayout->addRow("Time Step:", spnTimeStep_);
    
    spnTotalTime_ = new QDoubleSpinBox(this);
    spnTotalTime_->setRange(0.001, 100000.0);
    spnTotalTime_->setValue(100.0);
    spnTotalTime_->setDecimals(2);
    spnTotalTime_->setSuffix(" days");
    spnTotalTime_->setToolTip("Total simulation time");
    timeLayout->addRow("Total Time:", spnTotalTime_);
    
    spnOutputInterval_ = new QSpinBox(this);
    spnOutputInterval_->setRange(1, 10000);
    spnOutputInterval_->setValue(10);
    spnOutputInterval_->setSuffix(" steps");
    spnOutputInterval_->setToolTip("Output results every N time steps");
    timeLayout->addRow("Output Interval:", spnOutputInterval_);
    
    mainLayout->addWidget(timeGroup_);

    // ========== Output Settings ==========
    outputGroup_ = new QGroupBox("Output Settings", this);
    auto* outputLayout = new QVBoxLayout(outputGroup_);
    
    auto* dirLayout = new QHBoxLayout();
    txtOutputDir_ = new QLineEdit(this);
    txtOutputDir_->setToolTip("Output directory for simulation results");
    btnBrowse_ = new QPushButton("Browse...", this);
    dirLayout->addWidget(txtOutputDir_);
    dirLayout->addWidget(btnBrowse_);
    outputLayout->addLayout(dirLayout);
    
    chkSaveVTK_ = new QCheckBox("Save VTK format", this);
    chkSaveVTK_->setChecked(true);
    chkSaveVTK_->setToolTip("Save results in VTK format for visualization");
    outputLayout->addWidget(chkSaveVTK_);
    
    chkSaveTecplot_ = new QCheckBox("Save Tecplot format", this);
    chkSaveTecplot_->setToolTip("Save results in Tecplot format");
    outputLayout->addWidget(chkSaveTecplot_);
    
    mainLayout->addWidget(outputGroup_);

    // ========== Apply Button ==========
    btnApply_ = new QPushButton("Apply Settings", this);
    btnApply_->setToolTip("Apply and save settings");
    mainLayout->addWidget(btnApply_);

    mainLayout->addStretch();

    // Connect signals
    connect(cmbSimulationType_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SettingsPanel::onSimulationTypeChanged);
    connect(btnBrowse_, &QPushButton::clicked, this, &SettingsPanel::onBrowseOutputDirectory);
    connect(btnApply_, &QPushButton::clicked, this, &SettingsPanel::onApplySettings);

    // Initial state
    updateTransientControls();
}

void SettingsPanel::loadSettings() {
    auto& settings = Module::ProjectManager::instance().modelSettings();
    
    cmbSimulationType_->setCurrentIndex(static_cast<int>(settings.simulationType()));
    spnConvergence_->setValue(settings.convergenceCriteria());
    spnMaxIterations_->setValue(settings.maxIterations());
    spnRelaxation_->setValue(settings.relaxationFactor());
    spnTimeStep_->setValue(settings.timeStep());
    spnTotalTime_->setValue(settings.totalTime());
    spnOutputInterval_->setValue(settings.outputInterval());
    txtOutputDir_->setText(settings.outputDirectory());
    chkSaveVTK_->setChecked(settings.saveVTK());
    chkSaveTecplot_->setChecked(settings.saveTecplot());
}

void SettingsPanel::saveSettings() {
    auto& settings = Module::ProjectManager::instance().modelSettings();
    
    settings.setSimulationType(static_cast<Model::ModelSettings::SimulationType>(
        cmbSimulationType_->currentIndex()));
    settings.setConvergenceCriteria(spnConvergence_->value());
    settings.setMaxIterations(spnMaxIterations_->value());
    settings.setRelaxationFactor(spnRelaxation_->value());
    settings.setTimeStep(spnTimeStep_->value());
    settings.setTotalTime(spnTotalTime_->value());
    settings.setOutputInterval(spnOutputInterval_->value());
    settings.setOutputDirectory(txtOutputDir_->text());
    settings.setSaveVTK(chkSaveVTK_->isChecked());
    settings.setSaveTecplot(chkSaveTecplot_->isChecked());
}

void SettingsPanel::onSimulationTypeChanged([[maybe_unused]] int index) {
    updateTransientControls();
}

void SettingsPanel::updateTransientControls() {
    bool isTransient = (cmbSimulationType_->currentIndex() == 1);
    timeGroup_->setEnabled(isTransient);
}

void SettingsPanel::onBrowseOutputDirectory() {
    QString dir = QFileDialog::getExistingDirectory(
        this,
        "Select Output Directory",
        txtOutputDir_->text(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    
    if (!dir.isEmpty()) {
        txtOutputDir_->setText(dir);
    }
}

void SettingsPanel::onApplySettings() {
    saveSettings();
    
    // Validate
    auto& settings = Module::ProjectManager::instance().modelSettings();
    if (!settings.isValid()) {
        QMessageBox::warning(this, "Invalid Settings", settings.validationError());
        return;
    }
    
    emit signalSettingsChanged();
    QMessageBox::information(this, "Settings Applied", "Simulation settings have been saved.");
}