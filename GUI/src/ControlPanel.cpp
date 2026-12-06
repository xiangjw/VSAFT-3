#include "ControlPanel.h"
#include "EligibilityPrompt.h"
#include "ThemeLoader.h"
#include "WellPanel.h"
#include "StressPanel.h"
#include "ProjectManager.h"
#include "SimulationEligibility.h"
#include "SimulationRunner.h"
#include <QApplication>
#include <QCoreApplication>
#include <QSettings>
#include <QDir>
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
#include <QTextStream>

// In the order of TimeStepData::OutputMode
const QStringList ControlPanel::OutputOptions = {
    "Final Time Only",
    "Every Interval",
    "User Specified"
};

namespace {
const auto IntelMkl = QStringLiteral("Intel MKL");
const auto Legacy = QStringLiteral("Legacy");

QString solverPreference(const QString& saved) {
  if (saved == Legacy || saved == QStringLiteral("LINPACK DGEFS")
      || saved == QStringLiteral("Numerical Receipt dsvdcmp"))
    return Legacy;
  return IntelMkl;
}
}

ControlPanel::ControlPanel(QWidget* parent) : QWidget(parent) {
  setupUI();
  refreshInverseControl();
}

void ControlPanel::runSimulation() {
  // Dialogs keep the main window as parent, as before the move into this panel
  QWidget* top = window();
  if (!EligibilityPrompt::confirmRun(top, Module::assessSimulationInput(Module::ProjectManager::instance()))) {
    emit statusMessage("Simulation cancelled", 3000);
    return;
  }

  QString dir = QFileDialog::getExistingDirectory(
      top, "Select Simulation Directory",
      simulationDirectory_.isEmpty() ? QDir::currentPath() : simulationDirectory_,
      QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
  if (dir.isEmpty()) {
    emit statusMessage("Simulation cancelled", 2000);
    return;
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

  applySolverEnvironment();

  SimulationRunner runner(simulationDirectory_, top);
  connect(&runner, &SimulationRunner::simulationCompleted, this, [this](const bool success) {
    emit statusMessage(success ? "Simulation completed successfully!" : "Simulation failed or was aborted", 5000);
    emit simulationFinished(success);
  });
  runner.exec();
}

void ControlPanel::applySolverEnvironment() const {
  // The solver DLL reads this setting on each call.
  if (cmbSolver_->currentText() == IntelMkl)
    qputenv("SLE_SOLVER", "mkl");
  else
    qunsetenv("SLE_SOLVER");
}

void ControlPanel::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);
  mainLayout->setSpacing(Theme::sidebarSectionSpacing);
  mainLayout->setContentsMargins(0, 0, 0, 0);

  // ========== Wells Panel (always visible) ==========
  wellPanel_ = new WellPanel(this);
  mainLayout->addWidget(wellPanel_);

  // ========== Stresses Panel (always visible) ==========
  stressPanel_ = new StressPanel(this);
  mainLayout->addWidget(stressPanel_);

  connect(stressPanel_, &StressPanel::signalCurrentStressChanged,
          this, &ControlPanel::signalCurrentStressChanged);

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
  spnMaxIterations_->setRange(1, 10000);
  sleLayout->addRow(tr("Max Iter:"), spnMaxIterations_);
  connect(spnMaxIterations_, &QSpinBox::valueChanged, this, &ControlPanel::saveInverseControl);

  const auto addNumber = [&](const QString& label, double minimum, double maximum, int decimals) {
    auto* field = new QDoubleSpinBox(sleGroup_);
    field->setDecimals(decimals);
    field->setRange(minimum, maximum);
    sleLayout->addRow(label, field);
    connect(field, &QDoubleSpinBox::valueChanged, this, &ControlPanel::saveInverseControl);
    return field;
  };
  spnConductivityStabilizer_ = addNumber(tr("Cond. Stab:"), 0.01, 1000.0, 4);
  spnHeadStabilizer_ = addNumber(tr("Head Stab:"), 0.01, 1000.0, 4);
  spnDynamicStabilizer_ = addNumber(tr("Dyn. Stab:"), 0.01, 1000.0, 4);
  spnVarianceTolerance_ = addNumber(tr("Var. Tol:"), 1e-10, 1.0, 10);
  spnHeadTolerance_ = addNumber(tr("Head Tol:"), 1e-10, 1.0, 10);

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
  cmbSolver_->addItems({IntelMkl, Legacy});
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
  if (!project.setOutputControl(mode, spnTimeInterval_->value())) {
    auto probe = project.timeStepData();
    probe.setOutputMode(mode);
    probe.setOutputInterval(spnTimeInterval_->value());
    emit statusMessage(QString::fromStdString(probe.outputControlMessage()), 5000);
  }
  refreshOutputControl(); // shows what the project holds, including after a rejected interval
}

void ControlPanel::onAddOutputTime() {
  auto& project = Module::ProjectManager::instance();
  const auto& steps = project.timeStepData();
  bool ok;
  const double val = QInputDialog::getDouble(this, "New Time", "Enter Time:", steps.totalSimulationTime(),
                                             steps.initialTimeStep(), steps.totalSimulationTime(), 6, &ok);
  if (ok && !project.addOutputTime(val))
    emit statusMessage("Output times must be between the initial time step and the total simulation time", 5000);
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

  QTextStream in(&file);

  // Read the first line to get the number of items
  QString firstLine = in.readLine().trimmed();
  bool ok;
  int numItems = firstLine.toInt(&ok);
  if (!ok || numItems < 0) {
    QMessageBox::warning(this, "Error", "Invalid number of times.");
    return;
  }

  // Read every item first so a bad file leaves the project's list alone
  std::vector<double> values;
  for (int i = 0; i < numItems; ++i) {
    QString line = in.readLine().trimmed();
    if (line.isEmpty()) {
      QMessageBox::warning(this, "Error", QString("Missing data for item %1.").arg(i + 1));
      return;
    }

    double value = line.toDouble(&ok);
    if (!ok) {
      QMessageBox::warning(this, "Error", QString("Invalid float value for item %1.").arg(i + 1));
      return;
    }

    values.push_back(value);
  }

  file.close();
  auto& project = Module::ProjectManager::instance();
  const auto& steps = project.timeStepData();
  for (const double value : values) {
    if (value < steps.initialTimeStep() || value > steps.totalSimulationTime()) {
      QMessageBox::warning(this, "Error", QString("Output time %1 is outside [%2, %3].")
                                              .arg(value).arg(steps.initialTimeStep()).arg(steps.totalSimulationTime()));
      return;
    }
  }
  while (project.removeOutputTime(0)) {}
  for (const double value : values) project.addOutputTime(value);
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
  // Only a forward run writes time.dat, and only for transient flow or transport; an inverse run takes its times from the observations.
  outputGroup_->setVisible(!settings.isInverse() && (settings.isTransient() || settings.hasTransport()));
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
  project.updateModelSettings(settings);
}

void ControlPanel::refreshWells() const {
  if (wellPanel_) {
    wellPanel_->refreshTable();
  }
  if (stressPanel_) {
    stressPanel_->refreshTable(); // stress table and summary follow the same replaced project data
  }
}
