#include "SettingsPanel.h"
#include "ThemeLoader.h"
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
  mainLayout->setSpacing(Theme::sidebarSectionSpacing);
  mainLayout->setContentsMargins(0, 0, 0, 0);

  // ========== Problem Definition ==========
  problemGroup_ = new QGroupBox("Problem Definition", this);
  auto* problemLayout = new QFormLayout(problemGroup_);

  // Title
  txtTitle_ = new QLineEdit(this);
  txtTitle_->setPlaceholderText("Project title");
  problemLayout->addRow(tr("Title"), txtTitle_);

  // Simulation Type
  cmbSimulationType_ = new QComboBox(this);
  cmbSimulationType_->addItem("Steady State Flow");
  cmbSimulationType_->addItem("Transient Flow");
  cmbSimulationType_->addItem("Steady State Flow & Transient Transport");
  cmbSimulationType_->addItem("Transient Flow & Transient Transport");
  cmbSimulationType_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  cmbSimulationType_->setToolTip("Select simulation type");
  problemLayout->addRow(tr("Simulation type"), cmbSimulationType_);

  // Model Type
  auto* modelTypeLayout = new QHBoxLayout();
  modelTypeLayout->setSpacing(Theme::sidebarFieldSpacing);
  rbForward_ = new QRadioButton("Forward", this);
  rbInverse_ = new QRadioButton("Inverse", this);
  rbForward_->setChecked(true);
  modelTypeLayout->addWidget(rbForward_);
  modelTypeLayout->addStretch();
  modelTypeLayout->addWidget(rbInverse_);
  modelTypeLayout->setContentsMargins(0, 0, 8, 0);  // keep the last label off the panel edge
  problemLayout->addRow(tr("Model type"), modelTypeLayout);

  mainLayout->addWidget(problemGroup_);

  // ========== Simulation Control ==========
  controlGroup_ = new QGroupBox("Simulation Control", this);
  auto* controlLayout = new QFormLayout(controlGroup_);

  auto* iterationWidget = new QWidget(this);
  auto* iterationLayout = new QHBoxLayout(iterationWidget);
  iterationLayout->setSpacing(Theme::sidebarFieldSpacing);
  iterationLayout->setContentsMargins(0, 0, 0, 0);
  rbPicard_ = new QRadioButton("Picard", this);
  rbNewtonRaphson_ = new QRadioButton("Newton-Raphson", this);
  rbPicard_->setChecked(true);
  iterationLayout->addWidget(rbPicard_);
  iterationLayout->addStretch();
  iterationLayout->addWidget(rbNewtonRaphson_);
  controlLayout->addRow(tr("Iteration method"), iterationWidget);

  cmbStorageScheme_ = new QComboBox(this);
  cmbStorageScheme_->addItem("Consistent");
  cmbStorageScheme_->addItem("Lumped");
  cmbStorageScheme_->addItem("Diagonal Lumping");
  controlLayout->addRow(tr("Storage scheme"), cmbStorageScheme_);

  auto* conductivityWidget = new QWidget(this);
  auto* conductivityLayout = new QHBoxLayout(conductivityWidget);
  conductivityLayout->setSpacing(Theme::sidebarFieldSpacing);
  conductivityLayout->setContentsMargins(0, 0, 0, 0);
  rbConstant_ = new QRadioButton("Constant", this);
  rbLinear_ = new QRadioButton("Linear", this);
  rbConstant_->setChecked(true);
  conductivityLayout->addWidget(rbConstant_);
  conductivityLayout->addStretch();
  conductivityLayout->addWidget(rbLinear_);
  controlLayout->addRow(tr("Conductivity"), conductivityWidget);

  spnMaxIterations_ = new QSpinBox(this);
  spnMaxIterations_->setRange(1, 99999);
  spnMaxIterations_->setValue(1000);
  spnMaxIterations_->setToolTip("Maximum number of iterations");
  controlLayout->addRow(tr("Max. iterations"), spnMaxIterations_);

  spnHeadTolerance_ = new QDoubleSpinBox(this);
  spnHeadTolerance_->setRange(1e-10, 1.0);
  spnHeadTolerance_->setDecimals(10);
  spnHeadTolerance_->setValue(1e-6);
  spnHeadTolerance_->setSingleStep(0.00001);
  spnHeadTolerance_->setToolTip("Convergence tolerance for head");
  controlLayout->addRow(tr("Head tolerance"), spnHeadTolerance_);

  mainLayout->addWidget(controlGroup_);
  Theme::makeCollapsible(controlGroup_, false);

  // ========== Head Type ==========
  headTypeGroup_ = new QGroupBox("Head Type", this);
  auto* headForm = new QFormLayout(headTypeGroup_);
  auto* headTypeLayout = new QHBoxLayout();
  headTypeLayout->setSpacing(Theme::sidebarFieldSpacing);

  rbPressure_ = new QRadioButton("Pressure Head", this);
  rbTotal_ = new QRadioButton("Total Head", this);
  rbPressure_->setChecked(true);
  headTypeLayout->addWidget(rbPressure_);
  headTypeLayout->addStretch();
  headTypeLayout->addWidget(rbTotal_);
  headForm->addRow("Type:", headTypeLayout);

  mainLayout->addWidget(headTypeGroup_);
  Theme::makeCollapsible(headTypeGroup_, false);

  // ========== Time Steps (for transient) ==========
  timeGroup_ = new QGroupBox("Time Steps", this);
  auto* timeLayout = new QFormLayout(timeGroup_);

  spnTimeInitial_ = new QDoubleSpinBox(this);
  spnTimeInitial_->setRange(1e-10, 99999.0);
  spnTimeInitial_->setValue(1.0);
  spnTimeInitial_->setDecimals(6); // small first steps are normal in transient runs
  timeLayout->addRow(tr("Initial time step"), spnTimeInitial_);

  spnTimeMaximum_ = new QDoubleSpinBox(this);
  spnTimeMaximum_->setRange(1e-10, 99999.0);
  spnTimeMaximum_->setValue(100.0);
  spnTimeMaximum_->setDecimals(3);
  timeLayout->addRow(tr("Max. time step"), spnTimeMaximum_);

  spnTimeMultiplier_ = new QDoubleSpinBox(this);
  spnTimeMultiplier_->setRange(1.0, 10.0);
  spnTimeMultiplier_->setValue(1.2);
  spnTimeMultiplier_->setDecimals(2);
  timeLayout->addRow("Multiplier:", spnTimeMultiplier_); // Shortened label

  spnTimeTotal_ = new QDoubleSpinBox(this);
  spnTimeTotal_->setRange(1e-10, 999999.0);
  spnTimeTotal_->setValue(1000.0);
  spnTimeTotal_->setDecimals(2);
  timeLayout->addRow("Total Time:", spnTimeTotal_); // Shortened label

  spnTimeReduction_ = new QSpinBox(this);
  spnTimeReduction_->setRange(2, 100); // the rule needs a factor above 1
  spnTimeReduction_->setValue(5);
  timeLayout->addRow(tr("Max. reductions"), spnTimeReduction_);

  lblTimeStepMessage_ = new QLabel(this);
  lblTimeStepMessage_->setObjectName("timeStepMessage");
  lblTimeStepMessage_->setWordWrap(true);
  Theme::setRole(lblTimeStepMessage_, "error");
  timeLayout->addRow(lblTimeStepMessage_);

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

  spnPartitioning_ = new QDoubleSpinBox(this);
  spnPartitioning_->setRange(0.0, 100.0);
  spnPartitioning_->setValue(0.0);
  spnPartitioning_->setDecimals(5);
  transportFormLayout->addRow(tr("Partitioning"), spnPartitioning_);

  spnForwardRate_ = new QDoubleSpinBox(this);
  spnForwardRate_->setRange(0.0, 1000.0);
  spnForwardRate_->setValue(0.0);
  spnForwardRate_->setDecimals(5);
  transportFormLayout->addRow(tr("Forward rate"), spnForwardRate_);

  spnBackwardRate_ = new QDoubleSpinBox(this);
  spnBackwardRate_->setRange(0.0, 1000.0);
  spnBackwardRate_->setValue(0.0);
  spnBackwardRate_->setDecimals(5);
  transportFormLayout->addRow(tr("Backward rate"), spnBackwardRate_);

  spnEquilibrium_ = new QDoubleSpinBox(this);
  spnEquilibrium_->setRange(0.0, 1000.0);
  spnEquilibrium_->setValue(0.0);
  spnEquilibrium_->setDecimals(5);
  transportFormLayout->addRow(tr("Equilibrium"), spnEquilibrium_);

  spnDecay_ = new QDoubleSpinBox(this);
  spnDecay_->setRange(0.0, 1000.0);
  spnDecay_->setValue(0.0);
  spnDecay_->setDecimals(5);
  transportFormLayout->addRow("Decay:", spnDecay_);

  transportLayout->addLayout(transportFormLayout);

  mainLayout->addWidget(transportGroup_);

  mainLayout->addStretch();

  for (auto* form : {problemLayout, controlLayout, headForm, timeLayout, transportFormLayout})
    Theme::alignSidebarForm(form, 110);
  transportFormLayout->setContentsMargins(0, 0, 0, 0);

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
  for (auto* spin : {spnTimeInitial_, spnTimeMaximum_, spnTimeMultiplier_, spnTimeTotal_})
    connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SettingsPanel::saveTimeSteps);
  connect(spnTimeReduction_, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingsPanel::saveTimeSteps);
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
  editedTimeSteps_.clear();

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

  // Time Steps: TimeStepData is the single owner, and it is what the solver export reads
  const auto& steps = Module::ProjectManager::instance().timeStepData();
  spnTimeInitial_->setValue(steps.initialTimeStep());
  spnTimeMaximum_->setValue(steps.maximumTimeStep());
  spnTimeMultiplier_->setValue(steps.timeStepMultiplier());
  spnTimeTotal_->setValue(steps.totalSimulationTime());
  spnTimeReduction_->setValue(steps.reductionFactor());
  // A loaded Project can hold values the edit path would refuse; say so now, as Run will
  lblTimeStepMessage_->setText(QString::fromStdString(steps.baseTimeSteppingMessage()));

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

  // Head Type
  settings.setIsPressureHead(rbPressure_->isChecked());

  // Solute Transport Properties
  settings.setTracePulse(chkTracePulse_->isChecked());
  settings.setPartitioning(spnPartitioning_->value());
  settings.setForwardRate(spnForwardRate_->value());
  settings.setBackwardRate(spnBackwardRate_->value());
  settings.setEquilibrium(spnEquilibrium_->value());
  settings.setDecay(spnDecay_->value());

  // Commit through PM — this marks the project dirty on every call, changed or not
  pm.updateModelSettings(settings);

  emit signalSettingsChanged();
}

void SettingsPanel::saveTimeSteps() {
  if (isLoading_)
    return;

  // TimeStepData is the single owner. Spinboxes show rounded values, so only the ones the user edited are read;
  // the others keep their stored values. An edit the rule refuses stays in the spinbox and in editedTimeSteps_,
  // so a later edit of another field commits the whole typed set once it is valid.
  auto* edited = qobject_cast<QWidget*>(sender());
  if (edited) editedTimeSteps_.insert(edited);

  auto& pm = Module::ProjectManager::instance();
  const auto& steps = pm.timeStepData();
  const auto pick = [this](const QDoubleSpinBox* spin, const double stored) {
    return editedTimeSteps_.contains(spin) ? spin->value() : stored;
  };
  const double initial = pick(spnTimeInitial_, steps.initialTimeStep());
  const double maximum = pick(spnTimeMaximum_, steps.maximumTimeStep());
  const double multiplier = pick(spnTimeMultiplier_, steps.timeStepMultiplier());
  const double total = pick(spnTimeTotal_, steps.totalSimulationTime());
  const int reduction = editedTimeSteps_.contains(spnTimeReduction_) ? spnTimeReduction_->value()
                                                                     : steps.reductionFactor();

  std::string message;
  if (pm.updateTimeStepSettings(initial, maximum, multiplier, total, reduction, &message)) {
    lblTimeStepMessage_->clear();
    emit signalSettingsChanged();
  } else {
    lblTimeStepMessage_->setText(QString::fromStdString(message));
  }
}

void SettingsPanel::blockAllSignals(const bool block) const {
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

void SettingsPanel::onSimulationTypeChanged([[maybe_unused]] int index) const {
  updateTransientControls();
  updateTransportControls();
}

void SettingsPanel::updateTransientControls() const {
  // time.dat is written for every type but steady flow alone (transient flow or any transport)
  timeGroup_->setVisible(cmbSimulationType_->currentIndex() != 0); // hidden when irrelevant, not just greyed
}

void SettingsPanel::updateTransportControls() const {
  const auto& settings = Module::ProjectManager::instance().modelSettings();
  bool hasTransport = settings.hasTransport();
  transportGroup_->setVisible(hasTransport);
}

