#include "ControlPanel.h"
#include "EligibilityPrompt.h"
#include "ProjectRefreshNotifier.h"
#include "ThemeLoader.h"
#include "WellPanel.h"
#include "StressPanel.h"
#include "ProjectManager.h"
#include "OutputTimesFile.h"
#include "SimulationEligibility.h"
#include "SimulationRunner.h"
#include <array>
#include <QApplication>
#include <QCoreApplication>
#include <QSettings>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QScopedValueRollback>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QListWidget>
#include <QInputDialog>
#include <QFileDialog>
#include <QMessageBox>

// In the order of TimeStepData::OutputMode
const QStringList ControlPanel::OutputOptions = {
    "Final Time Only",
    "Every Interval",
    "User Specified"
};

namespace {
const auto IntelMkl = QStringLiteral("Intel MKL");
const auto Legacy = QStringLiteral("Legacy");
// Combo item order; solverBackend() reads the backend by index, so every item has one.
const std::array<std::pair<QString, SolverBackend>, 2> SolverChoices{{
    {IntelMkl, SolverBackend::Mkl},
    {Legacy, SolverBackend::Legacy},
}};

QString solverPreference(const QString& saved) {
  if (saved == Legacy || saved == QStringLiteral("LINPACK DGEFS")
      || saved == QStringLiteral("Numerical Receipt dsvdcmp"))
    return Legacy;
  return IntelMkl;
}
}

ControlPanel::ControlPanel(QWidget* parent, ProjectRefreshNotifier* refreshNotifier)
    : QWidget(parent), refreshNotifier_(refreshNotifier) {
  setupUI();
  refreshInverseControl();
  connectProjectRefresh(refreshNotifier, this, &ControlPanel::refreshInverseControl);
}

void ControlPanel::runSimulation() {
  // Dialogs keep the main window as parent, as before the move into this panel
  QWidget* top = window();
  if (!EligibilityPrompt::confirmRun(top, Module::assessSimulationInput(Module::ProjectManager::instance()))) {
    emit statusMessage("Simulation cancelled", 3000);
    return;
  }

  QString dir = QFileDialog::getExistingDirectory(
      top, tr("Choose a Run Folder (input files and results are saved here)"),
      suggestedRunFolder(simulationDirectory_, projectFile_),
      QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
  if (dir.isEmpty()) {
    emit statusMessage("Simulation cancelled", 2000);
    return;
  }
  if (const auto existing = filesARunReplaces(dir); !existing.isEmpty()) {
    QMessageBox box(QMessageBox::Warning, tr("Replace Previous Run?"),
                    tr("This folder already holds a run (%1). Running replaces its input files and results.")
                        .arg(existing.join(", ")),
                    QMessageBox::NoButton, top);
    box.addButton(tr("Replace and Run"), QMessageBox::AcceptRole);
    auto* cancel = box.addButton(QMessageBox::Cancel);
    box.setDefaultButton(cancel);
    box.exec();
    if (box.clickedButton() == cancel) {
      emit statusMessage("Simulation cancelled", 2000);
      return;
    }
  }
  simulationDirectory_ = dir;

  QApplication::setOverrideCursor(Qt::WaitCursor);
  emit statusMessage("Generating simulation files...", 0);

  try {
    std::string errorMsg;
    if (!Module::ProjectManager::instance().exportSimulationFiles(simulationDirectory_.toStdString(), errorMsg)) {
      throw std::runtime_error(errorMsg);
    }
  } catch (const std::exception& e) {
    QApplication::restoreOverrideCursor();
    QMessageBox::critical(top, "Error Generating Files",
                          QString("Failed to create simulation input files:\n%1").arg(e.what()));
    emit statusMessage("Simulation cancelled", 3000);
    return;
  }

  QApplication::restoreOverrideCursor();
  emit statusMessage("Simulation files generated", 2000);

  SimulationRunner runner(simulationDirectory_, solverBackend(), top);
  connect(&runner, &SimulationRunner::simulationCompleted, this, [this](const bool success) {
    emit statusMessage(success ? "Simulation completed successfully!" : "Simulation failed or was aborted", 5000);
  });
  runner.exec();
}

void ControlPanel::setProjectFile(const QString& projectFile) {
  if (projectFile != projectFile_)
    simulationDirectory_.clear();
  projectFile_ = projectFile;
}

QString ControlPanel::suggestedRunFolder(const QString& lastUsed, const QString& projectFile) {
  if (!lastUsed.isEmpty())
    return lastUsed;
  if (!projectFile.isEmpty())
    return QFileInfo(projectFile).absolutePath();
  return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

QStringList ControlPanel::filesARunReplaces(const QString& folder) {
  QStringList found;
  for (const auto* name : {"output.dat", "vsaft3.con"}) {
    if (QFileInfo::exists(QDir(folder).filePath(QLatin1String(name))))
      found << QLatin1String(name);
  }
  return found;
}

SolverBackend ControlPanel::solverBackend() const {
  return SolverChoices.at(cmbSolver_->currentIndex()).second;
}

void ControlPanel::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);
  mainLayout->setSpacing(Theme::sidebarSectionSpacing);
  mainLayout->setContentsMargins(0, 0, 0, 0);

  // ========== Wells Panel (always visible) ==========
  wellPanel_ = new WellPanel(this, refreshNotifier_);
  mainLayout->addWidget(wellPanel_);

  // ========== Stresses Panel (always visible) ==========
  stressPanel_ = new StressPanel(this, refreshNotifier_);
  mainLayout->addWidget(stressPanel_);


  // ========== Output Control ==========
  outputGroup_ = new QGroupBox("Output Control", this);
  auto* outputLayout = new QFormLayout(outputGroup_);

  lblOutputOption_ = new QLabel("Result Output:", this); // Shortened label

  cmbOutputOption_ = new QComboBox(this);
  cmbOutputOption_->addItems(OutputOptions);
  outputLayout->addRow(lblOutputOption_, cmbOutputOption_);

  lblTimeInterval_ = new QLabel("Time Interval:", this);

  spnTimeInterval_ = new QDoubleSpinBox(this);
  spnTimeInterval_->setRange(1e-10, 2147483647.0);
  spnTimeInterval_->setDecimals(6);
  spnTimeInterval_->setValue(Model::TimeStepData::DefaultOutputInterval);
  spnTimeInterval_->setEnabled(false);
  outputLayout->addRow(lblTimeInterval_, spnTimeInterval_);

  lblOutputTimes_ = new QLabel("Output Time:", this);

  lstOutputTimes_ = new QListWidget(this); // lists the project's output times in order
  lstOutputTimes_->setMaximumHeight(100);
  lstOutputTimes_->setEnabled(false);
  outputLayout->addRow(lblOutputTimes_, lstOutputTimes_);

  // Compact button layout
  auto* timeButtonLayout = new QHBoxLayout();
  btnAddTime_ = new QPushButton("Add", this);
  btnRemoveTime_ = new QPushButton("Delete", this);
  btnImportTimes_ = new QPushButton("Import", this);

  timeButtonLayout->addWidget(btnImportTimes_, 1);
  timeButtonLayout->addWidget(btnAddTime_, 1);
  timeButtonLayout->addWidget(btnRemoveTime_, 1);
  timeButtonLayout->setSpacing(Theme::sidebarRowSpacing);

  outputLayout->addRow(timeButtonLayout);
  Theme::alignSidebarForm(outputLayout);

  mainLayout->addWidget(outputGroup_);
  Theme::makeCollapsible(outputGroup_, false);

  connect(cmbOutputOption_, QOverload<int>::of(&QComboBox::currentIndexChanged),
          this, &ControlPanel::onOutputOptionChanged);
  connect(spnTimeInterval_, &QDoubleSpinBox::valueChanged, this, &ControlPanel::onOutputOptionChanged);
  connect(btnAddTime_, &QPushButton::clicked, this, &ControlPanel::onAddOutputTime);
  connect(btnRemoveTime_, &QPushButton::clicked, this, &ControlPanel::onRemoveOutputTime);
  connect(btnImportTimes_, &QPushButton::clicked, this, &ControlPanel::onImportOutputTimes);

  sleGroup_ = new QGroupBox(tr("Inverse Control (SLE)"), this);
  auto* sleLayout = new QFormLayout(sleGroup_);
  spnMaxIterations_ = new QSpinBox(sleGroup_);
  using Limits = Model::ModelSettings::InverseControl;
  spnMaxIterations_->setRange(Limits::kMaxIterations.min, Limits::kMaxIterations.max);
  sleLayout->addRow(tr("Max Iter:"), spnMaxIterations_);
  connect(spnMaxIterations_, &QSpinBox::valueChanged, this, &ControlPanel::saveInverseControl);

  const auto addNumber = [&](const QString& label, const Limits::Range<double>& range, int decimals) {
    auto* field = new QDoubleSpinBox(sleGroup_);
    field->setDecimals(decimals);
    field->setRange(range.min, range.max);
    sleLayout->addRow(label, field);
    connect(field, &QDoubleSpinBox::valueChanged, this, &ControlPanel::saveInverseControl);
    return field;
  };
  spnConductivityStabilizer_ = addNumber(tr("Cond. Stab:"), Limits::kStabilizer, 4);
  spnHeadStabilizer_ = addNumber(tr("Head Stab:"), Limits::kStabilizer, 4);
  spnDynamicStabilizer_ = addNumber(tr("Dyn. Stab:"), Limits::kStabilizer, 4);
  spnVarianceTolerance_ = addNumber(tr("Var. Tol:"), Limits::kTolerance, 10);
  spnHeadTolerance_ = addNumber(tr("Head Tol:"), Limits::kTolerance, 10);

  chkInvertConductivity_ = new QCheckBox(tr("Invert hydraulic conductivity (K)"), sleGroup_);
  chkInvertStorage_ = new QCheckBox(tr("Invert specific storage (Ss)"), sleGroup_);
  chkInvertStorage_->setToolTip(tr("Specific storage can be estimated with transient flow."));
  sleLayout->addRow(chkInvertConductivity_);
  sleLayout->addRow(chkInvertStorage_);
  connect(chkInvertConductivity_, &QCheckBox::toggled, this, &ControlPanel::saveInverseControl);
  connect(chkInvertStorage_, &QCheckBox::toggled, this, &ControlPanel::saveInverseControl);
  Theme::alignSidebarForm(sleLayout);
  mainLayout->addWidget(sleGroup_);
  Theme::makeCollapsible(sleGroup_);

  auto* solverGroup = new QGroupBox(tr("Linear Solver"), this);
  auto* solverLayout = new QFormLayout(solverGroup);
  cmbSolver_ = new QComboBox(solverGroup);
  for (const auto& choice : SolverChoices) cmbSolver_->addItem(choice.first);
  const QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
  cmbSolver_->setCurrentText(solverPreference(settings.value("Solver").toString()));
  connect(cmbSolver_, &QComboBox::currentTextChanged, this, [](const QString& text) {
    QSettings(QCoreApplication::organizationName(), QCoreApplication::applicationName()).setValue("Solver", text);
  });
  solverLayout->addRow(cmbSolver_);
  mainLayout->addWidget(solverGroup);
  Theme::makeCollapsible(solverGroup, false);

  mainLayout->addStretch();

}

void ControlPanel::onOutputOptionChanged() {
  if (refreshingOutputControl_) return;
  auto& project = Module::ProjectManager::instance();
  const auto mode = static_cast<Model::TimeStepData::OutputMode>(cmbOutputOption_->currentIndex());
  std::string message;
  if (!project.setOutputControl(mode, spnTimeInterval_->value(), &message))
    emit statusMessage(QString::fromStdString(message), 5000);
  refreshOutputControl(); // shows what the project holds, including after a rejected interval
}

void ControlPanel::onAddOutputTime() {
  auto& project = Module::ProjectManager::instance();
  const auto& steps = project.timeStepData();
  bool ok;
  const double val = QInputDialog::getDouble(this, "New Time", "Enter Time:", steps.totalSimulationTime(),
                                             steps.initialTimeStep(), steps.totalSimulationTime(), 6, &ok);
  std::string message;
  if (ok && !project.addOutputTime(val, &message))
    emit statusMessage(QString::fromStdString(message), 5000);
  refreshOutputControl();
}

void ControlPanel::onRemoveOutputTime() {
  if (Module::ProjectManager::instance().removeOutputTime(static_cast<size_t>(lstOutputTimes_->currentRow())))
    refreshOutputControl();
}

void ControlPanel::onImportOutputTimes() {
  QString fileName = QFileDialog::getOpenFileName(
      this, "Import Time Items", QString(),
      "Dat Files (*.dat);;Text Files (*.txt);;All files (*.*)");

  if (fileName.isEmpty())
    return;

  QFile file(fileName);
  if (!file.open(QFile::ReadOnly | QFile::Text)) {
    QMessageBox::warning(this, "Error", "Failed to open the file.");
    return;
  }

  const auto parsed = Module::parseOutputTimes(QString::fromUtf8(file.readAll()));
  file.close();
  if (!parsed.error.isEmpty()) {
    QMessageBox::warning(this, "Error", parsed.error);
    return;
  }
  auto& project = Module::ProjectManager::instance();
  std::string message;
  if (!project.replaceOutputTimes(parsed.times, &message)) {
    QMessageBox::warning(this, "Error", QString::fromStdString(message));
    return;
  }
  refreshOutputControl();
  QMessageBox::information(this, "Import Successful", "Time items imported successfully.");
}

void ControlPanel::refreshOutputControl() {
  const auto& project = Module::ProjectManager::instance();
  const auto& settings = project.modelSettings();
  const auto& steps = project.timeStepData();
  const QScopedValueRollback loading(refreshingOutputControl_, true);
  const auto mode = steps.outputMode();
  cmbOutputOption_->setCurrentIndex(static_cast<int>(mode));
  spnTimeInterval_->setValue(steps.outputInterval());
  lstOutputTimes_->clear();
  for (const double time : steps.outputTimes()) lstOutputTimes_->addItem(QString::number(time));
  const bool user = mode == Model::TimeStepData::OutputMode::UserSpecified;
  spnTimeInterval_->setEnabled(mode == Model::TimeStepData::OutputMode::Interval);
  lstOutputTimes_->setEnabled(user);
  btnAddTime_->setEnabled(user);
  btnRemoveTime_->setEnabled(user);
  btnImportTimes_->setEnabled(user);
  outputGroup_->setVisible(settings.usesOutputControl());
}

void ControlPanel::refreshInverseControl() {
  refreshOutputControl();
  const auto& settings = Module::ProjectManager::instance().modelSettings();
  const auto& control = settings.inverseControl();
  const QScopedValueRollback loading(refreshingInverseControl_, true);
  spnMaxIterations_->setValue(control.maxIterations);
  spnVarianceTolerance_->setValue(control.varianceTolerance);
  spnHeadTolerance_->setValue(control.headTolerance);
  spnConductivityStabilizer_->setValue(control.conductivityStabilizer);
  spnHeadStabilizer_->setValue(control.headStabilizer);
  spnDynamicStabilizer_->setValue(control.dynamicStabilizer);
  chkInvertConductivity_->setChecked(control.invertConductivity);
  chkInvertStorage_->setChecked(control.invertStorage);
  chkInvertStorage_->setEnabled(settings.isTransient());
  sleGroup_->setVisible(settings.isInverse());
}

void ControlPanel::saveInverseControl() {
  if (refreshingInverseControl_) return;
  auto& project = Module::ProjectManager::instance();
  auto settings = project.modelSettings();
  settings.setInverseControl({spnMaxIterations_->value(), spnVarianceTolerance_->value(),
                              spnHeadTolerance_->value(), spnConductivityStabilizer_->value(),
                              spnHeadStabilizer_->value(), spnDynamicStabilizer_->value(),
                              chkInvertConductivity_->isChecked(), chkInvertStorage_->isChecked()});
  // Show what the model kept. Not reachable today, so no message: the spin-box ranges match the model
  // limits, and load refuses a project whose stored settings are out of range (decodeSettings).
  if (!project.updateModelSettings(settings)) refreshInverseControl();
}

void ControlPanel::refreshWells() const {
  if (wellPanel_) {
    wellPanel_->refreshTable();
  }
  if (stressPanel_) {
    stressPanel_->refreshTable();
  }
}
