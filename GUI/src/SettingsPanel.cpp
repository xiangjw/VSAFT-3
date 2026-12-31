#include "SettingsPanel.h"
#include "ThemeLoader.h"
#include "ProjectManager.h"
#include "ProjectRefreshNotifier.h"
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
#include <QSpinBox>
#include <functional>
#include <QScopedValueRollback>

namespace {
// Shows 0.000001 rather than 0.0000010000: the 10 decimals stay available for typing, the padding zeros are dropped.
class TrimmedDoubleSpinBox : public QDoubleSpinBox {
 public:
  using QDoubleSpinBox::QDoubleSpinBox;
  QString textFromValue(double value) const override {
    QString text = QDoubleSpinBox::textFromValue(value);
    const QString point = locale().decimalPoint();
    if (text.contains(point)) {
      while (text.endsWith(QLatin1Char('0'))) text.chop(1);
      if (text.endsWith(point)) text.chop(1);
    }
    return text;
  }
};
} // namespace

SettingsPanel::SettingsPanel(QWidget* parent, ProjectRefreshNotifier* refreshNotifier) : QWidget(parent) {
  setupUI();
  loadSettings();
  connectProjectRefresh(refreshNotifier, this, &SettingsPanel::loadSettings);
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

  // Head type sits with the other problem choices; it has no section of its own
  auto* headTypeLayout = new QHBoxLayout();
  headTypeLayout->setSpacing(Theme::sidebarFieldSpacing);
  rbPressure_ = new QRadioButton("Pressure Head", this);
  rbTotal_ = new QRadioButton("Total Head", this);
  rbPressure_->setChecked(true);
  headTypeLayout->addWidget(rbPressure_);
  headTypeLayout->addStretch();
  headTypeLayout->addWidget(rbTotal_);
  headTypeLayout->setContentsMargins(0, 0, 8, 0);  // keep the last label off the panel edge
  problemLayout->addRow(tr("Head type"), headTypeLayout);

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
  spnMaxIterations_->setRange(Model::ModelSettings::kSolverIterations.min, Model::ModelSettings::kSolverIterations.max);
  spnMaxIterations_->setValue(1000);
  spnMaxIterations_->setToolTip("Maximum number of iterations");
  controlLayout->addRow(tr("Max. iterations"), spnMaxIterations_);

  spnHeadTolerance_ = new TrimmedDoubleSpinBox(this);
  spnHeadTolerance_->setRange(Model::ModelSettings::kHeadTolerance.min, Model::ModelSettings::kHeadTolerance.max);
  spnHeadTolerance_->setDecimals(10);
  spnHeadTolerance_->setValue(1e-6);
  spnHeadTolerance_->setSingleStep(0.00001);
  spnHeadTolerance_->setToolTip("Convergence tolerance for head");
  controlLayout->addRow(tr("Head tolerance"), spnHeadTolerance_);

  lblSettingsMessage_ = new QLabel(this);
  lblSettingsMessage_->setObjectName("settingsMessage");
  lblSettingsMessage_->setWordWrap(true);
  Theme::setRole(lblSettingsMessage_, "error");
  controlLayout->addRow(lblSettingsMessage_);
  mainLayout->addWidget(controlGroup_);
  Theme::makeCollapsible(controlGroup_, true); // the run controls are the main action; keep them open

  // ========== Time Steps (for transient) ==========
  timeGroup_ = new QGroupBox("Time Steps", this);
  auto* timeLayout = new QFormLayout(timeGroup_);

  spnTimeInitial_ = new QDoubleSpinBox(this);
  spnTimeInitial_->setRange(1e-10, Model::TimeStepData::kMaxTimeStep);
  spnTimeInitial_->setValue(1.0);
  spnTimeInitial_->setDecimals(6); // small first steps are normal in transient runs
  timeLayout->addRow(tr("Initial time step"), spnTimeInitial_);

  spnTimeMaximum_ = new QDoubleSpinBox(this);
  spnTimeMaximum_->setRange(1e-10, Model::TimeStepData::kMaxTimeStep);
  spnTimeMaximum_->setValue(100.0);
  spnTimeMaximum_->setDecimals(3);
  timeLayout->addRow(tr("Max. time step"), spnTimeMaximum_);

  spnTimeMultiplier_ = new QDoubleSpinBox(this);
  spnTimeMultiplier_->setRange(1.0, Model::TimeStepData::kMaxMultiplier);
  spnTimeMultiplier_->setValue(1.2);
  spnTimeMultiplier_->setDecimals(2);
  timeLayout->addRow("Multiplier:", spnTimeMultiplier_); // Shortened label

  spnTimeTotal_ = new QDoubleSpinBox(this);
  spnTimeTotal_->setRange(1e-10, Model::TimeStepData::kMaxTotalTime);
  spnTimeTotal_->setValue(1000.0);
  spnTimeTotal_->setDecimals(2);
  timeLayout->addRow("Total Time:", spnTimeTotal_); // Shortened label

  spnTimeReduction_ = new QSpinBox(this);
  spnTimeReduction_->setRange(2, Model::TimeStepData::kMaxReductionFactor); // the rule needs a factor above 1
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
  spnPartitioning_->setRange(Model::ModelSettings::kPartitioning.min, Model::ModelSettings::kPartitioning.max);
  spnPartitioning_->setValue(0.0);
  spnPartitioning_->setDecimals(5);
  transportFormLayout->addRow(tr("Partitioning"), spnPartitioning_);

  spnForwardRate_ = new QDoubleSpinBox(this);
  spnForwardRate_->setRange(Model::ModelSettings::kRate.min, Model::ModelSettings::kRate.max);
  spnForwardRate_->setValue(0.0);
  spnForwardRate_->setDecimals(5);
  transportFormLayout->addRow(tr("Forward rate"), spnForwardRate_);

  spnBackwardRate_ = new QDoubleSpinBox(this);
  spnBackwardRate_->setRange(Model::ModelSettings::kRate.min, Model::ModelSettings::kRate.max);
  spnBackwardRate_->setValue(0.0);
  spnBackwardRate_->setDecimals(5);
  transportFormLayout->addRow(tr("Backward rate"), spnBackwardRate_);

  spnEquilibrium_ = new QDoubleSpinBox(this);
  spnEquilibrium_->setRange(Model::ModelSettings::kRate.min, Model::ModelSettings::kRate.max);
  spnEquilibrium_->setValue(0.0);
  spnEquilibrium_->setDecimals(5);
  transportFormLayout->addRow(tr("Equilibrium"), spnEquilibrium_);

  spnDecay_ = new QDoubleSpinBox(this);
  spnDecay_->setRange(Model::ModelSettings::kRate.min, Model::ModelSettings::kRate.max);
  spnDecay_->setValue(0.0);
  spnDecay_->setDecimals(5);
  transportFormLayout->addRow("Decay:", spnDecay_);

  transportLayout->addLayout(transportFormLayout);

  mainLayout->addWidget(transportGroup_);

  mainLayout->addStretch();

  for (auto* form : {problemLayout, controlLayout, timeLayout, transportFormLayout})
    Theme::alignSidebarForm(form, 110);
  transportFormLayout->setContentsMargins(0, 0, 0, 0);

  // Connect signals - auto-save on value changes
  connect(cmbSimulationType_, QOverload<int>::of(&QComboBox::currentIndexChanged),
          this, &SettingsPanel::onSimulationTypeChanged);

  // Auto-save settings when values change
  buildFields();

  // Initial state
  updateTransientControls();
  updateTransportControls();
}

namespace {
using Model::ModelSettings;
using Changed = std::function<void()>;

// One row = one widget wired to one ModelSettings value: it loads, saves and (if `changed` is set) autosaves.
template <class Get, class Set>
SettingsField spin(QDoubleSpinBox* w, Get get, Set set, const Changed& changed) {
  if (changed) QObject::connect(w, QOverload<double>::of(&QDoubleSpinBox::valueChanged), w, [changed] { changed(); });
  return {[=](const ModelSettings& s) { w->setValue(std::invoke(get, s)); },
          [=](ModelSettings& s) { std::invoke(set, s, w->value()); }};
}

template <class Get, class Set>
SettingsField spin(QSpinBox* w, Get get, Set set, const Changed& changed) {
  if (changed) QObject::connect(w, QOverload<int>::of(&QSpinBox::valueChanged), w, [changed] { changed(); });
  return {[=](const ModelSettings& s) { w->setValue(std::invoke(get, s)); },
          [=](ModelSettings& s) { std::invoke(set, s, w->value()); }};
}

template <class Get, class Set>
SettingsField combo(QComboBox* w, Get get, Set set, const Changed& changed) {
  if (changed) QObject::connect(w, QOverload<int>::of(&QComboBox::currentIndexChanged), w, [changed] { changed(); });
  return {[=](const ModelSettings& s) { w->setCurrentIndex(std::invoke(get, s)); },
          [=](ModelSettings& s) { std::invoke(set, s, w->currentIndex()); }};
}

template <class Get, class Set>
SettingsField text(QLineEdit* w, Get get, Set set, const Changed& changed) {
  if (changed) QObject::connect(w, &QLineEdit::textChanged, w, [changed] { changed(); });
  return {[=](const ModelSettings& s) { w->setText(std::invoke(get, s)); },
          [=](ModelSettings& s) { std::invoke(set, s, w->text()); }};
}

// A bool shown as a radio pair (`on` true, `off` its opposite) or a lone check box (`off` null).
template <class Get, class Set>
SettingsField flag(QAbstractButton* on, QAbstractButton* off, Get get, Set set, const Changed& changed) {
  if (changed) QObject::connect(on, &QAbstractButton::toggled, on, [changed] { changed(); });
  return {[=](const ModelSettings& s) {
            const bool value = std::invoke(get, s);
            on->setChecked(value);
            if (off) off->setChecked(!value);
          },
          [=](ModelSettings& s) { std::invoke(set, s, on->isChecked()); }};
}
} // namespace

void SettingsPanel::buildFields() {
  using M = ModelSettings;
  const Changed save = [this] { saveSettings(); };
  const auto forward = [](const M& s) { return s.modelType() == M::ModelType::Forward; };
  fields_ = {
      text(txtTitle_, &M::title, &M::setTitle, save),
      // The simulation type autosaves through onSimulationTypeChanged, which also refreshes the groups.
      combo(cmbSimulationType_, [](const M& s) { return static_cast<int>(s.simulationType()); },
            [](M& s, int i) { s.setSimulationType(static_cast<M::SimulationType>(i)); }, {}),
      flag(rbForward_, rbInverse_, forward,
           [](M& s, bool f) { s.setModelType(f ? M::ModelType::Forward : M::ModelType::Inverse); }, save),
      flag(rbPicard_, rbNewtonRaphson_, &M::isPicard, &M::setIsPicard, save),
      combo(cmbStorageScheme_, &M::storageScheme, &M::setStorageScheme, save),
      flag(rbConstant_, rbLinear_, &M::isConstantConductivity, &M::setIsConstantConductivity, save),
      spin(spnMaxIterations_, &M::maxIterations, &M::setMaxIterations, save),
      spin(spnHeadTolerance_, &M::headTolerance, &M::setHeadTolerance, save),
      flag(rbPressure_, rbTotal_, &M::isPressureHead, &M::setIsPressureHead, save),
      flag(chkTracePulse_, nullptr, &M::tracePulse, &M::setTracePulse, save),
      spin(spnPartitioning_, &M::partitioning, &M::setPartitioning, save),
      spin(spnForwardRate_, &M::forwardRate, &M::setForwardRate, save),
      spin(spnBackwardRate_, &M::backwardRate, &M::setBackwardRate, save),
      spin(spnEquilibrium_, &M::equilibrium, &M::setEquilibrium, save),
      spin(spnDecay_, &M::decay, &M::setDecay, save),
  };
  // Time steps are not rows: TimeStepData refuses edits, so they commit through saveTimeSteps.
  for (auto* spin : {spnTimeInitial_, spnTimeMaximum_, spnTimeMultiplier_, spnTimeTotal_})
    connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SettingsPanel::saveTimeSteps);
  connect(spnTimeReduction_, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingsPanel::saveTimeSteps);
}

void SettingsPanel::loadSettings() {
  const auto& settings = Module::ProjectManager::instance().modelSettings();

  isLoading_ = true;
  editedTimeSteps_.clear();

  for (const auto& field : fields_) field.load(settings);

  // Time Steps: TimeStepData is the single owner, and it is what the solver export reads
  const auto& steps = Module::ProjectManager::instance().timeStepData();
  spnTimeInitial_->setValue(steps.initialTimeStep());
  spnTimeMaximum_->setValue(steps.maximumTimeStep());
  spnTimeMultiplier_->setValue(steps.timeStepMultiplier());
  spnTimeTotal_->setValue(steps.totalSimulationTime());
  spnTimeReduction_->setValue(steps.reductionFactor());
  // A loaded Project can hold values the edit path would refuse; say so now, as Run will
  lblTimeStepMessage_->setText(QString::fromStdString(steps.baseTimeSteppingMessage()));
  lblSettingsMessage_->clear(); // a refusal from the previous Project does not apply to this one

  isLoading_ = false;
}

void SettingsPanel::saveSettings() {
  if (isLoading_)
    return;

  auto& pm = Module::ProjectManager::instance();
  Model::ModelSettings settings = pm.modelSettings();
  for (const auto& field : fields_) field.save(settings);

  // Commit through PM; a write that changes nothing leaves the project clean
  if (!pm.updateModelSettings(settings)) {
    // Show what the model kept, in the model fields only: refused time-step entries stay for the user to correct.
    lblSettingsMessage_->setText(tr("A setting is outside its limits and was not saved."));
    const QScopedValueRollback loading(isLoading_, true);
    for (const auto& field : fields_) field.load(pm.modelSettings());
    return;
  }
  lblSettingsMessage_->clear();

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
    lblSettingsMessage_->clear(); // a successful write from this panel replaces an earlier model-settings refusal
    emit signalSettingsChanged();
  } else {
    lblTimeStepMessage_->setText(QString::fromStdString(message));
  }
}

void SettingsPanel::onSimulationTypeChanged([[maybe_unused]] int index) {
  saveSettings(); // store first: both groups read the model's predicates
  updateTransientControls();
  updateTransportControls();
}

void SettingsPanel::updateTransientControls() const {
  const auto& settings = Module::ProjectManager::instance().modelSettings();
  timeGroup_->setVisible(settings.usesTimeFile()); // hidden when irrelevant, not just greyed
}

void SettingsPanel::updateTransportControls() const {
  const auto& settings = Module::ProjectManager::instance().modelSettings();
  bool hasTransport = settings.hasTransport();
  transportGroup_->setVisible(hasTransport);
}

