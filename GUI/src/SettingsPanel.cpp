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
#include <QRadioButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QLabel>

SettingsPanel::SettingsPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    loadSettings();
}

void SettingsPanel::setupUI() { 
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // ========== Problem Definition ==========
    problemGroup_ = new QGroupBox("Problem Definition", this);
    auto* problemLayout = new QFormLayout(problemGroup_);
    
    txtTitle_ = new QLineEdit(this);
    txtTitle_->setPlaceholderText("Project title");
    problemLayout->addRow("Title:", txtTitle_);
    
    cmbSimulationType_ = new QComboBox(this);
    cmbSimulationType_->addItem("Steady State Flow");
    cmbSimulationType_->addItem("Transient Flow");
    cmbSimulationType_->addItem("Steady State Flow & Transient Transport");
    cmbSimulationType_->addItem("Transient Flow & Transient Transport");
    cmbSimulationType_->setToolTip("Select simulation type");
    problemLayout->addRow("Simulation Type:", cmbSimulationType_);
    
    auto* modelTypeWidget = new QWidget(this);
    auto* modelTypeLayout = new QHBoxLayout(modelTypeWidget);
    modelTypeLayout->setContentsMargins(0, 0, 0, 0);
    rbForward_ = new QRadioButton("Forward", this);
    rbInverse_ = new QRadioButton("Inverse", this);
    rbForward_->setChecked(true);
    modelTypeLayout->addWidget(rbForward_);
    modelTypeLayout->addStretch();
    modelTypeLayout->addWidget(rbInverse_);
    problemLayout->addRow("Model Type:", modelTypeWidget);
    
    mainLayout->addWidget(problemGroup_);

    // ========== Simulation Control ==========
    controlGroup_ = new QGroupBox("Simulation Control", this);
    auto* controlLayout = new QFormLayout(controlGroup_);
    
    auto* iterationWidget = new QWidget(this);
    auto* iterationLayout = new QHBoxLayout(iterationWidget);
    iterationLayout->setContentsMargins(0, 0, 0, 0);
    rbPicard_ = new QRadioButton("Picard", this);
    rbNewtonRaphson_ = new QRadioButton("Newton-Raphson", this);
    rbPicard_->setChecked(true);
    iterationLayout->addWidget(rbPicard_);
    iterationLayout->addStretch();
    iterationLayout->addWidget(rbNewtonRaphson_);
    controlLayout->addRow("Iteration Scheme:", iterationWidget);
    
    cmbStorageScheme_ = new QComboBox(this);
    cmbStorageScheme_->addItem("Consistent");
    cmbStorageScheme_->addItem("Lumped");
    cmbStorageScheme_->addItem("Diagonal Lumping");
    controlLayout->addRow("Storage Scheme:", cmbStorageScheme_);
    
    auto* conductivityWidget = new QWidget(this);
    auto* conductivityLayout = new QHBoxLayout(conductivityWidget);
    conductivityLayout->setContentsMargins(0, 0, 0, 0);
    rbConstant_ = new QRadioButton("Constant", this);
    rbLinear_ = new QRadioButton("Linear", this);
    rbConstant_->setChecked(true);
    conductivityLayout->addWidget(rbConstant_);
    conductivityLayout->addStretch();
    conductivityLayout->addWidget(rbLinear_);
    controlLayout->addRow("Conductivity Variation:", conductivityWidget);
    
    spnMaxIterations_ = new QSpinBox(this);
    spnMaxIterations_->setRange(1, 99999);
    spnMaxIterations_->setValue(1000);
    spnMaxIterations_->setToolTip("Maximum number of iterations");
    controlLayout->addRow("Max Iterations:", spnMaxIterations_);
    
    spnHeadTolerance_ = new QDoubleSpinBox(this);
    spnHeadTolerance_->setRange(1e-10, 1.0);
    spnHeadTolerance_->setDecimals(10);
    spnHeadTolerance_->setValue(1e-6);
    spnHeadTolerance_->setSingleStep(0.00001);
    spnHeadTolerance_->setToolTip("Convergence tolerance for head");
    controlLayout->addRow("Head Tolerance:", spnHeadTolerance_);
    
    mainLayout->addWidget(controlGroup_);

    // ========== Time Steps (for transient) ==========
    timeGroup_ = new QGroupBox("Time Steps", this);
    auto* timeLayout = new QFormLayout(timeGroup_);
    
    spnTimeInitial_ = new QDoubleSpinBox(this);
    spnTimeInitial_->setRange(1e-10, 99999.0);
    spnTimeInitial_->setValue(1.0);
    spnTimeInitial_->setDecimals(3);
    timeLayout->addRow("Initial Time Step:", spnTimeInitial_);
    
    spnTimeMaximum_ = new QDoubleSpinBox(this);
    spnTimeMaximum_->setRange(1e-10, 99999.0);
    spnTimeMaximum_->setValue(100.0);
    spnTimeMaximum_->setDecimals(3);
    timeLayout->addRow("Max Time Step:", spnTimeMaximum_);
    
    spnTimeMultiplier_ = new QDoubleSpinBox(this);
    spnTimeMultiplier_->setRange(1.0, 10.0);
    spnTimeMultiplier_->setValue(1.2);
    spnTimeMultiplier_->setDecimals(2);
    timeLayout->addRow("Time Step Multiplier:", spnTimeMultiplier_);
    
    spnTimeTotal_ = new QDoubleSpinBox(this);
    spnTimeTotal_->setRange(1e-10, 999999.0);
    spnTimeTotal_->setValue(1000.0);
    spnTimeTotal_->setDecimals(2);
    timeLayout->addRow("Total Simulation Time:", spnTimeTotal_);
    
    spnTimeReduction_ = new QSpinBox(this);
    spnTimeReduction_->setRange(1, 100);
    spnTimeReduction_->setValue(5);
    timeLayout->addRow("Max Time Step Reductions:", spnTimeReduction_);
    
    mainLayout->addWidget(timeGroup_);

    // ========== Transport Properties ==========
    transportGroup_ = new QGroupBox("Transport Properties", this);
    auto* transportLayout = new QFormLayout(transportGroup_);
    
    auto* headTypeWidget = new QWidget(this);
    auto* headTypeLayout = new QHBoxLayout(headTypeWidget);
    headTypeLayout->setContentsMargins(0, 0, 0, 0);
    rbPressure_ = new QRadioButton("Pressure Head", this);
    rbTotal_ = new QRadioButton("Total Head", this);
    rbPressure_->setChecked(true);
    headTypeLayout->addWidget(rbPressure_);
    headTypeLayout->addStretch();
    headTypeLayout->addWidget(rbTotal_);
    transportLayout->addRow("Head Type:", headTypeWidget);
    
    chkTracePulse_ = new QCheckBox("Trace Pulse", this);
    transportLayout->addRow("", chkTracePulse_);
    
    spnPartitioning_ = new QDoubleSpinBox(this);
    spnPartitioning_->setRange(0.0, 100.0);
    spnPartitioning_->setValue(0.0);
    spnPartitioning_->setDecimals(5);
    transportLayout->addRow("Partitioning:", spnPartitioning_);
    
    spnForwardRate_ = new QDoubleSpinBox(this);
    spnForwardRate_->setRange(0.0, 1000.0);
    spnForwardRate_->setValue(0.0);
    spnForwardRate_->setDecimals(5);
    transportLayout->addRow("Forward Rate:", spnForwardRate_);
    
    spnBackwardRate_ = new QDoubleSpinBox(this);
    spnBackwardRate_->setRange(0.0, 1000.0);
    spnBackwardRate_->setValue(0.0);
    spnBackwardRate_->setDecimals(5);
    transportLayout->addRow("Backward Rate:", spnBackwardRate_);
    
    spnEquilibrium_ = new QDoubleSpinBox(this);
    spnEquilibrium_->setRange(0.0, 1000.0);
    spnEquilibrium_->setValue(0.0);
    spnEquilibrium_->setDecimals(5);
    transportLayout->addRow("Equilibrium:", spnEquilibrium_);
    
    spnDecay_ = new QDoubleSpinBox(this);
    spnDecay_->setRange(0.0, 1000.0);
    spnDecay_->setValue(0.0);
    spnDecay_->setDecimals(5);
    transportLayout->addRow("Decay:", spnDecay_);
    
    mainLayout->addWidget(transportGroup_);

    // ========== Output Control ==========
    outputGroup_ = new QGroupBox("Output Control", this);
    auto* outputLayout = new QFormLayout(outputGroup_);
    
    auto* dirLayout = new QHBoxLayout();
    txtOutputDir_ = new QLineEdit(this);
    txtOutputDir_->setToolTip("Output directory for simulation results");
    btnBrowse_ = new QPushButton("Browse...", this);
    dirLayout->addWidget(txtOutputDir_);
    dirLayout->addWidget(btnBrowse_);
    outputLayout->addRow("Output Directory:", dirLayout);
    
    chkSaveVTK_ = new QCheckBox("VTK format", this);
    chkSaveVTK_->setChecked(true);
    outputLayout->addRow("Save Formats:", chkSaveVTK_);
    
    chkSaveTecplot_ = new QCheckBox("Tecplot format", this);
    outputLayout->addRow("", chkSaveTecplot_);
    
    spnOutputInterval_ = new QSpinBox(this);
    spnOutputInterval_->setRange(1, 10000);
    spnOutputInterval_->setValue(10);
    spnOutputInterval_->setSuffix(" steps");
    outputLayout->addRow("Output Interval:", spnOutputInterval_);
    
    mainLayout->addWidget(outputGroup_);

    mainLayout->addStretch();

    // Connect signals - auto-save on value changes
    connect(cmbSimulationType_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SettingsPanel::onSimulationTypeChanged);
    connect(btnBrowse_, &QPushButton::clicked, this, &SettingsPanel::onBrowseOutputDirectory);
    
    // Auto-save settings when values change
    connectAutoSave();

    // Initial state
    updateTransientControls();
    updateTransportControls();
}

void SettingsPanel::connectAutoSave() {
    connect(txtTitle_, &QLineEdit::textChanged, this, &SettingsPanel::saveSettings);
    connect(cmbSimulationType_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SettingsPanel::saveSettings);
    connect(rbForward_, &QRadioButton::toggled, this, &SettingsPanel::saveSettings);
    connect(rbPicard_, &QRadioButton::toggled, this, &SettingsPanel::saveSettings);
    connect(cmbStorageScheme_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SettingsPanel::saveSettings);
    connect(rbConstant_, &QRadioButton::toggled, this, &SettingsPanel::saveSettings);
    connect(spnMaxIterations_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(spnHeadTolerance_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(spnTimeInitial_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(spnTimeMaximum_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(spnTimeMultiplier_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(spnTimeTotal_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(spnTimeReduction_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(rbPressure_, &QRadioButton::toggled, this, &SettingsPanel::saveSettings);
    connect(chkTracePulse_, &QCheckBox::toggled, this, &SettingsPanel::saveSettings);
    connect(spnPartitioning_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(spnForwardRate_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(spnBackwardRate_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(spnEquilibrium_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(spnDecay_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
    connect(txtOutputDir_, &QLineEdit::textChanged, this, &SettingsPanel::saveSettings);
    connect(chkSaveVTK_, &QCheckBox::toggled, this, &SettingsPanel::saveSettings);
    connect(chkSaveTecplot_, &QCheckBox::toggled, this, &SettingsPanel::saveSettings);
    connect(spnOutputInterval_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &SettingsPanel::saveSettings);
}

void SettingsPanel::loadSettings() {
    auto& settings = Module::ProjectManager::instance().modelSettings();
    
    // Block all signals
    blockAllSignals(true);
    
    txtTitle_->setText(settings.title());
    cmbSimulationType_->setCurrentIndex(static_cast<int>(settings.simulationType()));
    rbForward_->setChecked(settings.isForward());
    rbInverse_->setChecked(!settings.isForward());
    rbPicard_->setChecked(settings.isPicard());
    rbNewtonRaphson_->setChecked(!settings.isPicard());
    cmbStorageScheme_->setCurrentIndex(settings.storageScheme());
    rbConstant_->setChecked(settings.isConstantConductivity());
    rbLinear_->setChecked(!settings.isConstantConductivity());
    spnMaxIterations_->setValue(settings.maxIterations());
    spnHeadTolerance_->setValue(settings.headTolerance());
    
    spnTimeInitial_->setValue(settings.timeStepInitial());
    spnTimeMaximum_->setValue(settings.timeStepMaximum());
    spnTimeMultiplier_->setValue(settings.timeStepMultiplier());
    spnTimeTotal_->setValue(settings.totalTime());
    spnTimeReduction_->setValue(settings.maxTimeStepReductions());
    
    rbPressure_->setChecked(settings.isPressureHead());
    rbTotal_->setChecked(!settings.isPressureHead());
    chkTracePulse_->setChecked(settings.tracePulse());
    spnPartitioning_->setValue(settings.partitioning());
    spnForwardRate_->setValue(settings.forwardRate());
    spnBackwardRate_->setValue(settings.backwardRate());
    spnEquilibrium_->setValue(settings.equilibrium());
    spnDecay_->setValue(settings.decay());
    
    txtOutputDir_->setText(settings.outputDirectory());
    chkSaveVTK_->setChecked(settings.saveVTK());
    chkSaveTecplot_->setChecked(settings.saveTecplot());
    spnOutputInterval_->setValue(settings.outputInterval());
    
    // Unblock all signals
    blockAllSignals(false);
}

void SettingsPanel::saveSettings() {
    auto& settings = Module::ProjectManager::instance().modelSettings();
    
    settings.setTitle(txtTitle_->text());
    settings.setSimulationType(static_cast<Model::ModelSettings::SimulationType>(
        cmbSimulationType_->currentIndex()));
    settings.setIsForward(rbForward_->isChecked());
    settings.setIsPicard(rbPicard_->isChecked());
    settings.setStorageScheme(cmbStorageScheme_->currentIndex());
    settings.setIsConstantConductivity(rbConstant_->isChecked());
    settings.setMaxIterations(spnMaxIterations_->value());
    settings.setHeadTolerance(spnHeadTolerance_->value());
    
    settings.setTimeStepInitial(spnTimeInitial_->value());
    settings.setTimeStepMaximum(spnTimeMaximum_->value());
    settings.setTimeStepMultiplier(spnTimeMultiplier_->value());
    settings.setTotalTime(spnTimeTotal_->value());
    settings.setMaxTimeStepReductions(spnTimeReduction_->value());
    
    settings.setIsPressureHead(rbPressure_->isChecked());
    settings.setTracePulse(chkTracePulse_->isChecked());
    settings.setPartitioning(spnPartitioning_->value());
    settings.setForwardRate(spnForwardRate_->value());
    settings.setBackwardRate(spnBackwardRate_->value());
    settings.setEquilibrium(spnEquilibrium_->value());
    settings.setDecay(spnDecay_->value());
    
    settings.setOutputDirectory(txtOutputDir_->text());
    settings.setSaveVTK(chkSaveVTK_->isChecked());
    settings.setSaveTecplot(chkSaveTecplot_->isChecked());
    settings.setOutputInterval(spnOutputInterval_->value());
}

void SettingsPanel::blockAllSignals(bool block) {
    txtTitle_->blockSignals(block);
    cmbSimulationType_->blockSignals(block);
    rbForward_->blockSignals(block);
    rbPicard_->blockSignals(block);
    cmbStorageScheme_->blockSignals(block);
    rbConstant_->blockSignals(block);
    spnMaxIterations_->blockSignals(block);
    spnHeadTolerance_->blockSignals(block);
    spnTimeInitial_->blockSignals(block);
    spnTimeMaximum_->blockSignals(block);
    spnTimeMultiplier_->blockSignals(block);
    spnTimeTotal_->blockSignals(block);
    spnTimeReduction_->blockSignals(block);
    rbPressure_->blockSignals(block);
    chkTracePulse_->blockSignals(block);
    spnPartitioning_->blockSignals(block);
    spnForwardRate_->blockSignals(block);
    spnBackwardRate_->blockSignals(block);
    spnEquilibrium_->blockSignals(block);
    spnDecay_->blockSignals(block);
    txtOutputDir_->blockSignals(block);
    chkSaveVTK_->blockSignals(block);
    chkSaveTecplot_->blockSignals(block);
    spnOutputInterval_->blockSignals(block);
}

void SettingsPanel::onSimulationTypeChanged([[maybe_unused]] int index) {
    updateTransientControls();
    updateTransportControls();
}

void SettingsPanel::updateTransientControls() {
    bool isTransient = (cmbSimulationType_->currentIndex() == 1 || cmbSimulationType_->currentIndex() == 3);
    timeGroup_->setEnabled(isTransient);
}

void SettingsPanel::updateTransportControls() {
    bool hasTransport = (cmbSimulationType_->currentIndex() >= 2);
    transportGroup_->setEnabled(hasTransport);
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

bool SettingsPanel::validateSettings(QString& errorMessage) {
    auto& settings = Module::ProjectManager::instance().modelSettings();
    
    if (!settings.isValid()) {
        errorMessage = settings.validationError();
        return false;
    }
    
    return true;
}