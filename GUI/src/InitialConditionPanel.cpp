#include "InitialConditionPanel.h"
#include "ThemeLoader.h"
#include "InitialConditionTableDialog.h"
#include "ProjectManager.h"
#include "ProjectRefreshNotifier.h"
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>
#include <QRegularExpression>

InitialConditionPanel::InitialConditionPanel(QWidget* parent, ProjectRefreshNotifier* refreshNotifier) : QWidget(parent) {
  setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);

  setupUI();
  loadInitialConditions();
  if (refreshNotifier) {
    connect(refreshNotifier, &ProjectRefreshNotifier::ready, this, &InitialConditionPanel::refreshFromProject);
  }
  auto& data = Module::ProjectManager::instance().initialConditionData();
  connect(&data, &Model::InitialConditionData::initialConditionsChanged, this, [this, &data] {
    isLoading_ = true;
    spnConstantHead_->setValue(data.uniformHead());
    spnConstantConc_->setValue(data.uniformConcentration());
    isLoading_ = false;
  });
}

void InitialConditionPanel::refreshFromProject() {
  onGridChanged();
}

void InitialConditionPanel::setupUI() {
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(Theme::sidebarSectionSpacing);

  initialConditionGroup_ = new QGroupBox("Initial Conditions", this);
  auto* groupLayout = new QVBoxLayout(initialConditionGroup_);
  groupLayout->setSpacing(Theme::sidebarSectionSpacing);
  auto* gridLayout = new QGridLayout();
  groupLayout->addLayout(gridLayout);
  gridLayout->setHorizontalSpacing(Theme::sidebarFieldSpacing);
  gridLayout->setVerticalSpacing(Theme::sidebarRowSpacing);
  gridLayout->setColumnMinimumWidth(0, Theme::sidebarLabelWidth);
  gridLayout->setColumnStretch(1, 1);
  auto* lblHead = new QLabel(tr("Hydraulic head"), this);
  gridLayout->addWidget(lblHead, 0, 0);
  spnConstantHead_ = new QDoubleSpinBox(this);
  spnConstantHead_->setRange(-Model::InitialConditionData::kUniformLimit, Model::InitialConditionData::kUniformLimit);
  spnConstantHead_->setDecimals(2);
  spnConstantHead_->setValue(100.0);
  gridLayout->addWidget(spnConstantHead_, 0, 1);

  auto* lblFlux = new QLabel(tr("Water flux"), this);
  gridLayout->addWidget(lblFlux, 1, 0);
  spnUniformFlux_ = new QDoubleSpinBox(this);
  spnUniformFlux_->setRange(-1.0, 1.0);
  spnUniformFlux_->setDecimals(6);
  spnUniformFlux_->setValue(0.0);
  gridLayout->addWidget(spnUniformFlux_, 1, 1);

  auto* lblConc = new QLabel(tr("Concentration"), this);
  gridLayout->addWidget(lblConc, 2, 0);
  spnConstantConc_ = new QDoubleSpinBox(this);
  spnConstantConc_->setRange(0, Model::InitialConditionData::kUniformLimit);
  spnConstantConc_->setDecimals(2);
  spnConstantConc_->setValue(0.0);
  gridLayout->addWidget(spnConstantConc_, 2, 1);

  auto* lblSoluteFlux = new QLabel(tr("Solute flux"), this);
  gridLayout->addWidget(lblSoluteFlux, 3, 0);
  spnUniformSoluteFlux_ = new QDoubleSpinBox(this);
  spnUniformSoluteFlux_->setRange(-1000.0, 1000.0);
  spnUniformSoluteFlux_->setDecimals(6);
  spnUniformSoluteFlux_->setValue(0.0);
  gridLayout->addWidget(spnUniformSoluteFlux_, 3, 1);

  gridLayout->addWidget(new QLabel(tr("Grid"), this), 4, 0);
  lblNodeCount_ = new QLabel("No grid", this);
  Theme::setRole(lblNodeCount_, "hint");
  gridLayout->addWidget(lblNodeCount_, 4, 1);

  layout->addWidget(initialConditionGroup_);

  // Buttons - ALL IN ONE LINE (compact)
  auto* buttonLayout = new QHBoxLayout();
  buttonLayout->setSpacing(Theme::sidebarFieldSpacing);

  btnApplyUniform_ = new QPushButton("Apply", this);
  btnEditHead_ = new QPushButton("Edit", this);
  btnEditHead_->setEnabled(false);
  btnImport_ = new QPushButton("Import", this);
  btnExport_ = new QPushButton("Export", this);

  buttonLayout->addWidget(btnApplyUniform_, 1);
  buttonLayout->addWidget(btnEditHead_, 1);
  buttonLayout->addWidget(btnImport_, 1);
  buttonLayout->addWidget(btnExport_, 1);

  groupLayout->addLayout(buttonLayout);
  layout->addStretch();

  // Connect signals (same as before)
  // Each spin box writes only its own field: an untouched saved value (even one beyond the spin range) is never
  // clamped into the project. The flux inputs are pending values for Apply, stored nowhere until then.
  connect(spnConstantHead_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
          this, &InitialConditionPanel::onUniformHeadChanged);
  connect(spnConstantConc_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
          this, &InitialConditionPanel::onUniformConcentrationChanged);

  connect(btnApplyUniform_, &QPushButton::clicked, this, &InitialConditionPanel::onApplyUniform);
  connect(btnEditHead_, &QPushButton::clicked, this, &InitialConditionPanel::onEditTable);
  connect(btnImport_, &QPushButton::clicked, this, &InitialConditionPanel::onImport);
  connect(btnExport_, &QPushButton::clicked, this, &InitialConditionPanel::onExport);
}

void InitialConditionPanel::loadInitialConditions() {
  auto& icData = Module::ProjectManager::instance().initialConditionData();

  isLoading_ = true;

  // Load uniform values
  spnConstantHead_->setValue(icData.uniformHead());
  spnConstantConc_->setValue(icData.uniformConcentration());
  spnUniformFlux_->setValue(0.0);
  spnUniformSoluteFlux_->setValue(0.0);

  isLoading_ = false;
  refreshNodeCount();
}

void InitialConditionPanel::refreshNodeCount() {
  auto& gridData = Module::ProjectManager::instance().gridData();
  if (gridData.grid() && gridData.isValid()) {
    int totalNodes = gridData.totalRefinedNodes();
    lblNodeCount_->setText(QString("%1 nodes").arg(totalNodes));
    Theme::setRole(lblNodeCount_, "accent");
    btnEditHead_->setEnabled(true);
  } else {
    lblNodeCount_->setText("No grid");
    Theme::setRole(lblNodeCount_, "hint");
    btnEditHead_->setEnabled(false);
  }
}


void InitialConditionPanel::onUniformHeadChanged(const double head) const {
  if (!isLoading_)
    Module::ProjectManager::instance().setUniformInitialHead(head);
}

void InitialConditionPanel::onUniformConcentrationChanged(const double conc) const {
  if (!isLoading_)
    Module::ProjectManager::instance().setUniformInitialConcentration(conc);
}

void InitialConditionPanel::onApplyUniform() {
  auto& gridData = Module::ProjectManager::instance().gridData();

  if (!gridData.grid()) {
    QMessageBox::warning(this, "No Grid",
                         "Please create a grid first.");
    return;
  }

  // Head and concentration come from the model, not the spin boxes (which round a saved value to their decimals).
  // Deliberate edits of those boxes are already stored by their own handlers.
  auto& pm = Module::ProjectManager::instance();
  const auto& icData = pm.initialConditionData();
  auto reply = QMessageBox::question(
      this,
      "Apply Uniform Values",
      QString("Apply uniform values to all %1 nodes?\n\n"
          "Head: %2 m\n"
          "Flux: %3 m/s\n"
          "Concentration: %4 mg/L\n"
          "Solute Flux: %5 mg/L/s\n\n"
          "This will overwrite all node-specific values.")
      .arg(gridData.totalRefinedNodes())
      .arg(icData.uniformHead(), 0, 'f', 2)
      .arg(spnUniformFlux_->value(), 0, 'e', 6)
      .arg(icData.uniformConcentration(), 0, 'f', 2)
      .arg(spnUniformSoluteFlux_->value(), 0, 'e', 6),
      QMessageBox::Yes | QMessageBox::No,
      QMessageBox::No
      );

  if (reply != QMessageBox::Yes)
    return;

  const int totalNodes = gridData.totalRefinedNodes();
  if (!pm.applyUniformToAllNodes(spnUniformFlux_->value(), spnUniformSoluteFlux_->value())) {
    QMessageBox::warning(this, "Apply Failed", "The uniform values could not be applied.");
    return;
  }

  QMessageBox::information(this, "Applied",
                           QString("Uniform initial conditions applied to all %1 nodes.")
                           .arg(totalNodes));
}

void InitialConditionPanel::onEditTable() {
  auto& gridData = Module::ProjectManager::instance().gridData();

  if (!gridData.grid()) {
    QMessageBox::warning(this, "No Grid",
                         "Please create a grid first.");
    return;
  }

  // Create and show dialog
  InitialConditionTableDialog dialog(this);

  if (dialog.exec() == QDialog::Accepted && !dialog.saveTable()) {
    QMessageBox::warning(this, "Edit Failed", "The edited values could not be stored.");
  }
}

void InitialConditionPanel::onImport() {
  QString filename = QFileDialog::getOpenFileName(
      this,
      "Import Initial Conditions",
      QString(),
      "Data Files (*.dat *.txt *.csv);;All Files (*.*)");

  if (filename.isEmpty())
    return;

  QFile file(filename);
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    QMessageBox::critical(this, "Error",
                          "Failed to open file:\n" + filename);
    return;
  }

  QTextStream in(&file);
  auto& pm = Module::ProjectManager::instance();

  int importedCount = 0;
  int lineNum = 0;
  int skippedCount = 0;
  int firstSkippedLine = 0;
  std::vector<std::pair<long, Model::State>> importedStates;
  const auto skipRow = [&] {
    if (skippedCount++ == 0) firstSkippedLine = lineNum;
  };

  // Expected format: NodeID Head Flux Concentration SoluteFlux
  while (!in.atEnd()) {
    QString line = in.readLine().trimmed();
    lineNum++;

    if (line.isEmpty() || line.startsWith("#"))
      continue;

    QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);

    if (parts.size() < 5) {
      skipRow();
      continue;
    }

    bool okId, okHead, okFlux, okConc, okSFlux;
    long nodeId = parts[0].toLong(&okId);
    double head = parts[1].toDouble(&okHead);
    double flux = parts[2].toDouble(&okFlux);
    double conc = parts[3].toDouble(&okConc);
    double sFlux = parts[4].toDouble(&okSFlux);

    if (!okId || !okHead || !okFlux || !okConc || !okSFlux) {
      skipRow();
      continue;
    }

    Model::State state;
    state.setHead(head);
    state.setFlux(flux);
    state.setConcentration(conc);
    state.setSoluteFlux(sFlux);

    // The Module applies the rule the project file enforces: a row it refuses (negative concentration,
    // non-finite value, node not in the grid) is skipped and reported, never stored.
    const long nodeCount = pm.gridData().isInitialized() ? pm.gridData().totalRefinedNodes() : 0;
    if (!Model::InitialConditionData::isValidEntry(nodeId, state, nodeCount)) {
      skipRow();
      continue;
    }
    importedStates.emplace_back(nodeId, state);
    importedCount++;
  }

  file.close();
  if (!pm.replaceNodeInitialStates(importedStates)) {
    QMessageBox::warning(this, tr("Import Failed"), tr("The initial conditions could not be stored."));
    return;
  }

  const QString summary = tr("Imported initial conditions for %1 nodes from:\n%2").arg(importedCount).arg(filename);
  if (skippedCount > 0) {
    QMessageBox::warning(this, tr("Import Complete"),
                         summary + tr("\n\nSkipped %1 invalid rows (first at line %2). Expected per row: node id, "
                                      "head, flux, concentration (not negative), solute flux; the node must exist "
                                      "in the grid.").arg(skippedCount).arg(firstSkippedLine));
  } else {
    QMessageBox::information(this, tr("Import Complete"), summary);
  }
}

void InitialConditionPanel::onExport() {
  auto& gridData = Module::ProjectManager::instance().gridData();
  auto& icData = Module::ProjectManager::instance().initialConditionData();

  if (!gridData.grid()) {
    QMessageBox::warning(this, "No Grid",
                         "Please create a grid first.");
    return;
  }

  QString filename = QFileDialog::getSaveFileName(
      this,
      "Export Initial Conditions",
      "initial_conditions.dat",
      "Data Files (*.dat *.txt);;All Files (*.*)");

  if (filename.isEmpty())
    return;

  QFile file(filename);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    QMessageBox::critical(this, "Error",
                          "Failed to create file:\n" + filename);
    return;
  }

  QTextStream out(&file);

  // Write header
  out << "# Initial Conditions Export\n";
  out << "# Format: NodeID Head(m) Flux(m/s) Concentration(mg/L) SoluteFlux(mg/L/s)\n";
  out << "#\n";

  // Write all nodes
  int totalNodes = gridData.totalRefinedNodes();
  for (int nodeId = 0; nodeId < totalNodes; ++nodeId) {
    Model::State state = icData.getNodeState(nodeId);

    double head = state.head().value_or(icData.uniformHead());
    double flux = state.flux().value_or(0.0);
    double conc = state.concentration().value_or(icData.uniformConcentration());
    double sFlux = state.soluteFlux().value_or(0.0);

    out << nodeId << " "
        << QString::number(head, 'f', 6) << " "
        << QString::number(flux, 'e', 6) << " "
        << QString::number(conc, 'f', 6) << " "
        << QString::number(sFlux, 'e', 6) << "\n";
  }

  file.close();

  QMessageBox::information(this, "Export Complete",
                           QString("Exported initial conditions for %1 nodes to:\n%2")
                           .arg(totalNodes)
                           .arg(filename));
}

// Add this new method to refresh the node count when grid changes
void InitialConditionPanel::onGridChanged() {
  loadInitialConditions(); // Reload to update node count
}
