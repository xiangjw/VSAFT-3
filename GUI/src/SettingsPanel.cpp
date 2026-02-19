#include "SettingsPanel.h"
#include "ProjectManager.h"
#include "ModelSettings.h"  
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QRadioButton>
#include <QFileDialog>
#include <QLabel>

SettingsPanel::SettingsPanel(QWidget* parent) : QWidget(parent) {
  setupUI();
  loadSettings();
}

void SettingsPanel::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);
  mainLayout->setSpacing(5);  // Reduced from 10
  mainLayout->setContentsMargins(5, 5, 5, 5);  // Reduced from 10

  // ========== Problem Definition ==========
  problemGroup_ = new QGroupBox("Problem Definition", this);
  auto* problemLayout = new QVBoxLayout(problemGroup_);
  problemLayout->setSpacing(3);

  // Title
  auto* titleLayout = new QHBoxLayout();
  titleLayout->addWidget(new QLabel("Title:", this));
  txtTitle_ = new QLineEdit(this);
  txtTitle_->setPlaceholderText("Project title");
  titleLayout->addWidget(txtTitle_);
  problemLayout->addLayout(titleLayout);

  // Simulation Type
  problemLayout->addWidget(new QLabel("Simulation Type:", this));
  cmbSimulationType_ = new QComboBox(this);
  cmbSimulationType_->addItem("Steady State Flow");
  cmbSimulationType_->addItem("Transient Flow");
  cmbSimulationType_->addItem("Steady State Flow & Transient Transport");
  cmbSimulationType_->addItem("Transient Flow & Transient Transport");
  cmbSimulationType_->setToolTip("Select simulation type");
  problemLayout->addWidget(cmbSimulationType_);

  // Model Type
  auto* modelTypeLayout = new QHBoxLayout();
  modelTypeLayout->addWidget(new QLabel("Model Type:", this));
  rbForward_ = new QRadioButton("Forward", this);
  rbInverse_ = new QRadioButton("Inverse", this);
  rbForward_->setChecked(true);
  modelTypeLayout->addWidget(rbForward_);
  modelTypeLayout->addStretch();
  modelTypeLayout->addWidget(rbInverse_);
  problemLayout->addLayout(modelTypeLayout);

  mainLayout->addWidget(problemGroup_);

  // ========== Simulation Control ==========
  controlGroup_ = new QGroupBox("Simulation Control", this);
  auto* controlLayout = new QFormLayout(controlGroup_);
  controlLayout->setSpacing(3);
  controlLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

  auto* iterationWidget = new QWidget(this);
  auto* iterationLayout = new QHBoxLayout(iterationWidget);
  iterationLayout->setContentsMargins(0, 0, 0, 0);
  rbPicard_ = new QRadioButton("Picard", this);
  rbNewtonRaphson_ = new QRadioButton("Newton-Raphson", this);
  rbPicard_->setChecked(true);
  iterationLayout->addWidget(rbPicard_);
  iterationLayout->addStretch();
  iterationLayout->addWidget(rbNewtonRaphson_);
  controlLayout->addRow("Iteration:", iterationWidget);  // Shortened label

  cmbStorageScheme_ = new QComboBox(this);
  cmbStorageScheme_->addItem("Consistent");
  cmbStorageScheme_->addItem("Lumped");
  cmbStorageScheme_->addItem("Diagonal Lumping");
  controlLayout->addRow("Storage:", cmbStorageScheme_);  // Shortened label

  auto* conductivityWidget = new QWidget(this);
  auto* conductivityLayout = new QHBoxLayout(conductivityWidget);
  conductivityLayout->setContentsMargins(0, 0, 0, 0);
  rbConstant_ = new QRadioButton("Constant", this);
  rbLinear_ = new QRadioButton("Linear", this);
  rbConstant_->setChecked(true);
  conductivityLayout->addWidget(rbConstant_);
  conductivityLayout->addStretch();
  conductivityLayout->addWidget(rbLinear_);
  controlLayout->addRow("Conductivity:", conductivityWidget);  // Shortened label

  spnMaxIterations_ = new QSpinBox(this);
  spnMaxIterations_->setRange(1, 99999);
  spnMaxIterations_->setValue(1000);
  spnMaxIterations_->setMaximumWidth(100);  // Constrain width
  spnMaxIterations_->setToolTip("Maximum number of iterations");
  controlLayout->addRow("Max Iter:", spnMaxIterations_);  // Shortened label

  spnHeadTolerance_ = new QDoubleSpinBox(this);
  spnHeadTolerance_->setRange(1e-10, 1.0);
  spnHeadTolerance_->setDecimals(10);
  spnHeadTolerance_->setValue(1e-6);
  spnHeadTolerance_->setSingleStep(0.00001);
  spnHeadTolerance_->setMaximumWidth(100);  // Constrain width
  spnHeadTolerance_->setToolTip("Convergence tolerance for head");
  controlLayout->addRow("Head Tol:", spnHeadTolerance_);  // Shortened label

  mainLayout->addWidget(controlGroup_);

  // ========== Head Type ==========
  headTypeGroup_ = new QGroupBox("Head Type", this);
  auto* headTypeLayout = new QHBoxLayout(headTypeGroup_);

  rbPressure_ = new QRadioButton("Pressure Head", this);
  rbTotal_ = new QRadioButton("Total Head", this);
  rbPressure_->setChecked(true);
  headTypeLayout->addWidget(rbPressure_);
  headTypeLayout->addStretch();
  headTypeLayout->addWidget(rbTotal_);

  mainLayout->addWidget(headTypeGroup_);

  // ========== Time Steps (for transient) ==========
  timeGroup_ = new QGroupBox("Time Steps", this);
  auto* timeLayout = new QFormLayout(timeGroup_);
  timeLayout->setSpacing(3);
  timeLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

  spnTimeInitial_ = new QDoubleSpinBox(this);
  spnTimeInitial_->setRange(1e-10, 99999.0);
  spnTimeInitial_->setValue(1.0);
  spnTimeInitial_->setDecimals(3);
  spnTimeInitial_->setMaximumWidth(100);  // Constrain width
  timeLayout->addRow("Initial Δt:", spnTimeInitial_);  // Shortened label

  spnTimeMaximum_ = new QDoubleSpinBox(this);
  spnTimeMaximum_->setRange(1e-10, 99999.0);
  spnTimeMaximum_->setValue(100.0);
  spnTimeMaximum_->setDecimals(3);
  spnTimeMaximum_->setMaximumWidth(100);  // Constrain width
  timeLayout->addRow("Max Δt:", spnTimeMaximum_);  // Shortened label

  spnTimeMultiplier_ = new QDoubleSpinBox(this);
  spnTimeMultiplier_->setRange(1.0, 10.0);
  spnTimeMultiplier_->setValue(1.2);
  spnTimeMultiplier_->setDecimals(2);
  spnTimeMultiplier_->setMaximumWidth(100);  // Constrain width
  timeLayout->addRow("Multiplier:", spnTimeMultiplier_);  // Shortened label

  spnTimeTotal_ = new QDoubleSpinBox(this);
  spnTimeTotal_->setRange(1e-10, 999999.0);
  spnTimeTotal_->setValue(1000.0);
  spnTimeTotal_->setDecimals(2);
  spnTimeTotal_->setMaximumWidth(100);  // Constrain width
  timeLayout->addRow("Total Time:", spnTimeTotal_);  // Shortened label

  spnTimeReduction_ = new QSpinBox(this);
  spnTimeReduction_->setRange(1, 100);
  spnTimeReduction_->setValue(5);
  spnTimeReduction_->setMaximumWidth(100);  // Constrain width
  timeLayout->addRow("Max Reduct:", spnTimeReduction_);  // Shortened label

  mainLayout->addWidget(timeGroup_);

  // ========== Solute Transport Properties ==========
  transportGroup_ = new QGroupBox("Solute Transport Properties", this);
  auto* transportLayout = new QVBoxLayout(transportGroup_);
  transportLayout->setSpacing(3);

  // Trace Pulse - left aligned
  chkTracePulse_ = new QCheckBox("Trace Pulse", this);
  transportLayout->addWidget(chkTracePulse_);

  // Add a form layout for the rest of the fields
  auto* transportFormLayout = new QFormLayout();
  transportFormLayout->setSpacing(3);
  transportFormLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

  spnPartitioning_ = new QDoubleSpinBox(this);
  spnPartitioning_->setRange(0.0, 100.0);
  spnPartitioning_->setValue(0.0);
  spnPartitioning_->setDecimals(5);
  spnPartitioning_->setMaximumWidth(100);  // Constrain width
  transportFormLayout->addRow("Partition:", spnPartitioning_);  // Shortened label

  spnForwardRate_ = new QDoubleSpinBox(this);
  spnForwardRate_->setRange(0.0, 1000.0);
  spnForwardRate_->setValue(0.0);
  spnForwardRate_->setDecimals(5);
  spnForwardRate_->setMaximumWidth(100);  // Constrain width
  transportFormLayout->addRow("Fwd Rate:", spnForwardRate_);  // Shortened label

  spnBackwardRate_ = new QDoubleSpinBox(this);
  spnBackwardRate_->setRange(0.0, 1000.0);
  spnBackwardRate_->setValue(0.0);
  spnBackwardRate_->setDecimals(5);
  spnBackwardRate_->setMaximumWidth(100);  // Constrain width
  transportFormLayout->addRow("Bwd Rate:", spnBackwardRate_);  // Shortened label

  spnEquilibrium_ = new QDoubleSpinBox(this);
  spnEquilibrium_->setRange(0.0, 1000.0);
  spnEquilibrium_->setValue(0.0);
  spnEquilibrium_->setDecimals(5);
  spnEquilibrium_->setMaximumWidth(100);  // Constrain width
  transportFormLayout->addRow("Equilib:", spnEquilibrium_);  // Shortened label

  spnDecay_ = new QDoubleSpinBox(this);
  spnDecay_->setRange(0.0, 1000.0);
  spnDecay_->setValue(0.0);
  spnDecay_->setDecimals(5);
  spnDecay_->setMaximumWidth(100);  // Constrain width
  transportFormLayout->addRow("Decay:", spnDecay_);

  transportLayout->addLayout(transportFormLayout);

  mainLayout->addWidget(transportGroup_);

  mainLayout->addStretch();

  // Connect signals - auto-save on value changes
  connect(cmbSimulationType_, QOverload<int>::of(&QComboBox::currentIndexChanged),
          this, &SettingsPanel::onSimulationTypeChanged);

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
}

void SettingsPanel::loadSettings() {
  auto& settings = Module::ProjectManager::instance().modelSettings();

  isLoading_ = true;

  // Problem Definition
  txtTitle_->setText(settings.title());
  cmbSimulationType_->setCurrentIndex(static_cast<int>(settings.simulationType()));

  rbForward_->setChecked(settings.modelType() == Model::ModelSettings::ModelType::Forward);
  rbInverse_->setChecked(settings.modelType() == Model::ModelSettings::ModelType::Inverse);

  // Simulation Control
  rbPicard_->setChecked(settings.isPicard());
  rbNewtonRaphson_->setChecked(!settings.isPicard());
  cmbStorageScheme_->setCurrentIndex(settings.storageScheme());
  rbConstant_->setChecked(settings.isConstantConductivity());
  rbLinear_->setChecked(!settings.isConstantConductivity());
  spnMaxIterations_->setValue(settings.maxIterations());
  spnHeadTolerance_->setValue(settings.headTolerance());

  // Time Steps
  spnTimeInitial_->setValue(settings.timeStepInitial());
  spnTimeMaximum_->setValue(settings.timeStepMaximum());
  spnTimeMultiplier_->setValue(settings.timeStepMultiplier());
  spnTimeTotal_->setValue(settings.totalTime());
  spnTimeReduction_->setValue(settings.maxTimeStepReductions());

  // Head Type
  rbPressure_->setChecked(settings.isPressureHead());
  rbTotal_->setChecked(!settings.isPressureHead());

  // Solute Transport Properties
  chkTracePulse_->setChecked(settings.tracePulse());
  spnPartitioning_->setValue(settings.partitioning());
  spnForwardRate_->setValue(settings.forwardRate());
  spnBackwardRate_->setValue(settings.backwardRate());
  spnEquilibrium_->setValue(settings.equilibrium());
  spnDecay_->setValue(settings.decay());

  isLoading_ = false;
}

void SettingsPanel::saveSettings() {
  if (isLoading_)
    return;

  auto& pm = Module::ProjectManager::instance();

  // Work on a copy so PM can compare and only mark dirty on a real change
  Model::ModelSettings settings = pm.modelSettings();

  // Problem Definition
  settings.setTitle(txtTitle_->text());
  settings.setSimulationType(static_cast<Model::ModelSettings::SimulationType>(
    cmbSimulationType_->currentIndex()));
  settings.setModelType(rbForward_->isChecked()
                          ? Model::ModelSettings::ModelType::Forward
                          : Model::ModelSettings::ModelType::Inverse);

  // Simulation Control
  settings.setIsPicard(rbPicard_->isChecked());
  settings.setStorageScheme(cmbStorageScheme_->currentIndex());
  settings.setIsConstantConductivity(rbConstant_->isChecked());
  settings.setMaxIterations(spnMaxIterations_->value());
  settings.setHeadTolerance(spnHeadTolerance_->value());

  // Time Steps
  settings.setTimeStepInitial(spnTimeInitial_->value());
  settings.setTimeStepMaximum(spnTimeMaximum_->value());
  settings.setTimeStepMultiplier(spnTimeMultiplier_->value());
  settings.setTotalTime(spnTimeTotal_->value());
  settings.setMaxTimeStepReductions(spnTimeReduction_->value());

  // Head Type
  settings.setIsPressureHead(rbPressure_->isChecked());

  // Solute Transport Properties
  settings.setTracePulse(chkTracePulse_->isChecked());
  settings.setPartitioning(spnPartitioning_->value());
  settings.setForwardRate(spnForwardRate_->value());
  settings.setBackwardRate(spnBackwardRate_->value());
  settings.setEquilibrium(spnEquilibrium_->value());
  settings.setDecay(spnDecay_->value());

  // Commit through PM — this marks the project dirty
  pm.updateModelSettings(settings);

  emit signalSettingsChanged();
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
  const auto& settings = Module::ProjectManager::instance().modelSettings();
  bool hasTransport = settings.hasTransport();
  transportGroup_->setEnabled(hasTransport);
}

bool SettingsPanel::validateSettings(QString& errorMessage) {
  const auto& settings = Module::ProjectManager::instance().modelSettings();

  if (!settings.isValid()) {
    errorMessage = settings.validationError();
    return false;
  }

  return true;
}