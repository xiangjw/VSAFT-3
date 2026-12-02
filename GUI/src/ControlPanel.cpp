#include "ControlPanel.h"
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
#include <QRadioButton>
#include <QPushButton>
#include <QLabel>
#include <QListWidget>
#include <QInputDialog>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>

const QStringList ControlPanel::OutputOptions = {
    "Every Time Step",
    "At 1t, 2t, 3t...",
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
  loadSettings();
}

void ControlPanel::runSimulation() {
  // Dialogs keep the main window as parent, as before the move into this panel
  QWidget* top = window();
  const auto eligibility = Module::assessSimulationInput(Module::ProjectManager::instance());
  if (!eligibility.canRun()) {
    QMessageBox::critical(top, tr("Cannot Run Simulation"), eligibility.blocking.join("\n\n"));
    emit statusMessage("Simulation cancelled", 3000);
    return;
  }
  const auto warnings = eligibility.advisory;
  if (!warnings.isEmpty() &&
      QMessageBox::warning(top, tr("Simulation Input Warning"),
                           warnings.join("\n\n") + tr("\n\nContinue to Run anyway?"),
                           QMessageBox::Ignore | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Ignore) {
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

  chkCreateLog_ = new QCheckBox("Create LOG File", this);
  chkCreateLog_->setChecked(true);
  outputLayout->addRow(chkCreateLog_);

  lblOutputOption_ = new QLabel("Result Output:", this); // Shortened label

  cmbOutputOption_ = new QComboBox(this);
  cmbOutputOption_->addItems(OutputOptions);
  outputLayout->addRow(lblOutputOption_, cmbOutputOption_);

  lblTimeInterval_ = new QLabel("Time Interval:", this);

  spnTimeInterval_ = new QDoubleSpinBox(this);
  spnTimeInterval_->setRange(1e-10, 2147483647.0);
  spnTimeInterval_->setDecimals(6);
  spnTimeInterval_->setValue(0.004);
  spnTimeInterval_->setEnabled(false);
  outputLayout->addRow(lblTimeInterval_, spnTimeInterval_);

  lblOutputTimes_ = new QLabel("Output Time:", this);

  lstOutputTimes_ = new QListWidget(this);
  lstOutputTimes_->setSortingEnabled(true);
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
  connect(btnAddTime_, &QPushButton::clicked, this, &ControlPanel::onAddOutputTime);
  connect(btnRemoveTime_, &QPushButton::clicked, this, &ControlPanel::onRemoveOutputTime);
  connect(btnImportTimes_, &QPushButton::clicked, this, &ControlPanel::onImportOutputTimes);

  // ========== SLE Control ==========
  sleGroup_ = new QGroupBox("SLE Control", this); // Shortened title
  auto* sleLayout = new QFormLayout(sleGroup_);

  // SLE Method
  auto* sleMethodLayout = new QHBoxLayout();
  rdoSimultaneous_ = new QRadioButton("Simult.", this); // Shortened
  rdoSequential_ = new QRadioButton("Seq.", this); // Shortened
  rdoSimultaneous_->setChecked(true);
  sleMethodLayout->addWidget(rdoSimultaneous_);
  sleMethodLayout->addStretch();
  sleMethodLayout->addWidget(rdoSequential_);
  sleLayout->addRow("Method:", sleMethodLayout); // Shortened label

  spnMaxIterations_ = new QSpinBox(this);
  spnMaxIterations_->setMinimum(1);
  spnMaxIterations_->setMaximum(10000);
  spnMaxIterations_->setValue(50);
  sleLayout->addRow("Max Iter:", spnMaxIterations_); // Shortened label

  spnMaxLoops_ = new QSpinBox(this);
  spnMaxLoops_->setMinimum(1);
  spnMaxLoops_->setMaximum(10000);
  spnMaxLoops_->setValue(10);
  sleLayout->addRow("Max Loops:", spnMaxLoops_); // Shortened label

  spnConductivityStabilizer_ = new QDoubleSpinBox(this);
  spnConductivityStabilizer_->setRange(0.01, 1000.0);
  spnConductivityStabilizer_->setDecimals(4);
  spnConductivityStabilizer_->setValue(1.0);
  sleLayout->addRow("Cond. Stab:", spnConductivityStabilizer_); // Shortened label

  spnHeadStabilizer_ = new QDoubleSpinBox(this);
  spnHeadStabilizer_->setRange(0.01, 1000.0);
  spnHeadStabilizer_->setDecimals(4);
  spnHeadStabilizer_->setValue(1.0);
  sleLayout->addRow("Head Stab:", spnHeadStabilizer_); // Shortened label

  spnDynamicStabilizer_ = new QDoubleSpinBox(this);
  spnDynamicStabilizer_->setRange(0.01, 1000.0);
  spnDynamicStabilizer_->setDecimals(4);
  spnDynamicStabilizer_->setValue(1.0);
  sleLayout->addRow("Dyn. Stab:", spnDynamicStabilizer_); // Shortened label

  spnVarianceTolerance_ = new QDoubleSpinBox(this);
  spnVarianceTolerance_->setRange(1e-10, 1.0);
  spnVarianceTolerance_->setDecimals(10);
  spnVarianceTolerance_->setValue(1e-6);
  sleLayout->addRow("Var. Tol:", spnVarianceTolerance_); // Shortened label

  spnHeadTolerance_ = new QDoubleSpinBox(this);
  spnHeadTolerance_->setRange(1e-10, 1.0);
  spnHeadTolerance_->setDecimals(10);
  spnHeadTolerance_->setValue(0.0001);
  sleLayout->addRow("Head Tol:", spnHeadTolerance_); // Shortened label

  cmbSolver_ = new QComboBox(this);
  cmbSolver_->addItems({IntelMkl, Legacy});
  const QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
  cmbSolver_->setCurrentText(solverPreference(settings.value("Solver").toString()));
  connect(cmbSolver_, &QComboBox::currentTextChanged, this, [](const QString& text) {
    QSettings(QCoreApplication::organizationName(), QCoreApplication::applicationName()).setValue("Solver", text);
  });
  sleLayout->addRow("Solver:", cmbSolver_);
  Theme::alignSidebarForm(sleLayout);

  mainLayout->addWidget(sleGroup_);
  Theme::makeCollapsible(sleGroup_, false);

  // ========== Advanced Options ==========
  btnAdvanced_ = new QPushButton("Advanced", this);
  Theme::setRole(btnAdvanced_, "sidebarAction");
  btnAdvanced_->setCheckable(true);
  btnAdvanced_->setChecked(false);
  QIcon advIcon;
  advIcon.addPixmap(QPixmap(":/icons/down.png"), QIcon::Normal, QIcon::Off);
  advIcon.addPixmap(QPixmap(":/icons/up.png"), QIcon::Normal, QIcon::On);
  btnAdvanced_->setIcon(advIcon);
  mainLayout->addWidget(btnAdvanced_);

  advancedGroup_ = new QGroupBox("Advanced Options", this);
  auto* advancedLayout = new QVBoxLayout(advancedGroup_);
  advancedLayout->setSpacing(3); // Reduced from 5

  chkPerturbations_ = new QCheckBox("Calc Linearized Perturbations", this); // Shortened
  advancedLayout->addWidget(chkPerturbations_);

  chkSensitivity_ = new QCheckBox("Stop After Sensitivity", this); // Shortened
  advancedLayout->addWidget(chkSensitivity_);

  chkCovariance_ = new QCheckBox("Stop After Covariance", this); // Shortened
  advancedLayout->addWidget(chkCovariance_);

  chkCokriging_ = new QCheckBox("Stop After Cokriging", this); // Shortened
  advancedLayout->addWidget(chkCokriging_);

  chkPrintout_ = new QCheckBox("Printout Debug Files", this); // Shortened
  advancedLayout->addWidget(chkPrintout_);

  // Advanced Output Data
  advancedOutputGroup_ = new QGroupBox("Output Data", this);
  auto* advOutLayout = new QVBoxLayout(advancedOutputGroup_);
  advOutLayout->setSpacing(3);

  chkHeadCovariance_ = new QCheckBox("Head Covariance", this);
  advOutLayout->addWidget(chkHeadCovariance_);

  chkWaterContentCovariance_ = new QCheckBox("Water Content Cov.", this); // Shortened
  advOutLayout->addWidget(chkWaterContentCovariance_);

  chkUnsaturatedCovariance_ = new QCheckBox("Unsaturated Cov.", this); // Shortened
  advOutLayout->addWidget(chkUnsaturatedCovariance_);

  advancedLayout->addWidget(advancedOutputGroup_);
  advancedGroup_->setVisible(false);
  mainLayout->addWidget(advancedGroup_);

  mainLayout->addStretch();

  // Connect signals
  connect(btnAdvanced_, &QPushButton::toggled, this, &ControlPanel::onAdvancedToggled);
}

void ControlPanel::onOutputOptionChanged() const {

  switch (int index = cmbOutputOption_->currentIndex()) {
    case 0: // Every Time Step
      spnTimeInterval_->setEnabled(false);
      lstOutputTimes_->setEnabled(false);
      btnAddTime_->setEnabled(false);
      btnRemoveTime_->setEnabled(false);
      btnImportTimes_->setEnabled(false);
      break;
    case 1: // At intervals
      spnTimeInterval_->setEnabled(true);
      lstOutputTimes_->setEnabled(false);
      btnAddTime_->setEnabled(false);
      btnRemoveTime_->setEnabled(false);
      btnImportTimes_->setEnabled(false);
      break;
    case 2: // User Specified
      spnTimeInterval_->setEnabled(true);
      lstOutputTimes_->setEnabled(true);
      btnAddTime_->setEnabled(true);
      btnRemoveTime_->setEnabled(true);
      btnImportTimes_->setEnabled(true);
      break;
  }

  saveSettings();
}

void ControlPanel::onAddOutputTime() {
  bool ok;
  double val = QInputDialog::getDouble(this, "New Time", "Enter Time:",
                                       0.004, 1e-10, 2147483647.0, 6, &ok);

  if (ok) {
    lstOutputTimes_->addItem(QString::number(val));
    saveSettings();
  }
}

void ControlPanel::onRemoveOutputTime() const {
  int row = lstOutputTimes_->currentRow();
  if (row != -1) {
    delete lstOutputTimes_->takeItem(row);
    saveSettings();
  }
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

  // Clear the current list
  lstOutputTimes_->clear();

  // Read each item and add it to the list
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

    lstOutputTimes_->addItem(QString::number(value));
  }

  file.close();
  QMessageBox::information(this, "Import Successful", "Time items imported successfully.");
  saveSettings();
}

void ControlPanel::onAdvancedToggled(const bool checked) const {
  advancedGroup_->setVisible(checked);
}

void ControlPanel::loadSettings() {
  // TODO: Load from ProjectManager
}

void ControlPanel::saveSettings() {
  // TODO: Save to ProjectManager
}

void ControlPanel::refreshWells() const {
  if (wellPanel_) {
    wellPanel_->refreshTable();
  }
  if (stressPanel_) {
    stressPanel_->refreshTable(); // stress table and summary follow the same replaced project data
  }
}
