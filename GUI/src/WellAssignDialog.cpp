#include "WellAssignDialog.h"
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDoubleValidator>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include "ModelSettings.h"
#include "ProjectManager.h"
#include "Stress.h"
#include "WellStressAssignment.h"

WellAssignDialog::WellAssignDialog(int stressId, QWidget* parent)
    : QDialog(parent),
      stressId_(stressId),
      assignments_(std::make_unique<std::map<int, Model::WellStressAssignment>>()) {
  setWindowTitle("Edit Stress Period - Well Assignments");
  resize(800, 600);

  setupUI();
  loadStress();
  loadWells();
}

WellAssignDialog::~WellAssignDialog() = default;

const std::map<int, Model::WellStressAssignment>& WellAssignDialog::getAssignments() const {
  return *assignments_;
}

QString WellAssignDialog::getStressName() const {
  return txtName_->text();
}



void WellAssignDialog::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);

  // ========== Stress Properties ==========
  auto* stressGroup = new QGroupBox("Stress Period Properties", this);
  auto* stressLayout = new QFormLayout(stressGroup);

  txtName_ = new QLineEdit(this);
  stressLayout->addRow("Name:", txtName_);

  mainLayout->addWidget(stressGroup);

  // ========== Well Assignments ==========
  auto* wellGroup = new QGroupBox("Well Assignments", this);
  auto* wellGroupLayout = new QVBoxLayout(wellGroup);

  auto* infoLabel = new QLabel(
      "Select a well to configure its pumping/injection rates and monitoring data for this stress period:", this);
  infoLabel->setWordWrap(true);
  wellGroupLayout->addWidget(infoLabel);

  auto* hLayout = new QHBoxLayout();

  // Well list (left)
  tblWells_ = new QTableWidget(this);
  tblWells_->setColumnCount(2);
  tblWells_->setHorizontalHeaderLabels({"Well", "Status"});
  tblWells_->setSelectionBehavior(QAbstractItemView::SelectRows);
  tblWells_->setSelectionMode(QAbstractItemView::SingleSelection);
  tblWells_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  tblWells_->horizontalHeader()->setStretchLastSection(true);
  tblWells_->setColumnWidth(0, 80);
  tblWells_->setMaximumWidth(220);
  hLayout->addWidget(tblWells_);

  // Configuration panel (right)
  auto* configLayout = new QVBoxLayout();

  // Active checkbox
  chkActive_ = new QCheckBox("Active in this stress period", this);
  chkActive_->setEnabled(false);
  configLayout->addWidget(chkActive_);

  // Pumping/Injection group
  auto* pumpGroup = new QGroupBox("Pumping/Injection", this);
  auto* pumpLayout = new QVBoxLayout(pumpGroup);

  chkPumping_ = new QCheckBox("Enable Pumping/Injection", this);
  chkPumping_->setEnabled(false);
  pumpLayout->addWidget(chkPumping_);

  btnPumpingRates_ = new QPushButton("Edit Pumping Rates (Time Series)...", this);
  btnPumpingRates_->setEnabled(false);
  btnPumpingRates_->setToolTip("Edit time series of pumping rates (positive=extraction, negative=injection)");
  pumpLayout->addWidget(btnPumpingRates_);

  btnInjectionConc_ = new QPushButton("Edit Injection Concentration (Time Series)...", this);
  btnInjectionConc_->setEnabled(false);
  btnInjectionConc_->setToolTip("Edit concentration of injected fluid (only for transport simulations)");
  pumpLayout->addWidget(btnInjectionConc_);

  configLayout->addWidget(pumpGroup);

  // Monitoring group
  auto* monGroup = new QGroupBox("Monitoring/Observation", this);
  auto* monLayout = new QVBoxLayout(monGroup);

  chkMonitoring_ = new QCheckBox("Enable Monitoring", this);
  chkMonitoring_->setEnabled(false);
  monLayout->addWidget(chkMonitoring_);

  btnMeasuredHeads_ = new QPushButton("Edit Measured Heads (Time Series)...", this);
  btnMeasuredHeads_->setEnabled(false);
  btnMeasuredHeads_->setToolTip("Edit measured head data (for inverse problems)");
  monLayout->addWidget(btnMeasuredHeads_);

  btnMeasuredConc_ = new QPushButton("Edit Measured Concentration (Time Series)...", this);
  btnMeasuredConc_->setEnabled(false);
  btnMeasuredConc_->setToolTip("Edit measured concentration data (for inverse + transport)");
  monLayout->addWidget(btnMeasuredConc_);

  configLayout->addWidget(monGroup);
  configLayout->addStretch();

  hLayout->addLayout(configLayout);
  wellGroupLayout->addLayout(hLayout);
  mainLayout->addWidget(wellGroup);

  // Buttons
  auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  connect(buttonBox, &QDialogButtonBox::accepted, this, [this]() {
    saveCurrentWell();
    accept();
  });
  connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
  mainLayout->addWidget(buttonBox);

  // Connect signals
  connect(tblWells_, &QTableWidget::itemSelectionChanged, this, &WellAssignDialog::onWellSelectionChanged);
  connect(chkActive_, &QCheckBox::toggled, this, &WellAssignDialog::onActiveToggled);
  connect(chkPumping_, &QCheckBox::toggled, this, &WellAssignDialog::onPumpingToggled);
  connect(chkMonitoring_, &QCheckBox::toggled, this, &WellAssignDialog::onMonitoringToggled);
  connect(btnPumpingRates_, &QPushButton::clicked, this, &WellAssignDialog::onEditPumpingRates);
  connect(btnInjectionConc_, &QPushButton::clicked, this, &WellAssignDialog::onEditInjectionConcentration);
  connect(btnMeasuredHeads_, &QPushButton::clicked, this, &WellAssignDialog::onEditMeasuredHeads);
  connect(btnMeasuredConc_, &QPushButton::clicked, this, &WellAssignDialog::onEditMeasuredConcentration);
}

void WellAssignDialog::loadStress() {
  auto& stressData = Module::ProjectManager::instance().stressData();
  auto* stress = stressData.getStress(stressId_);

  if (!stress) return;

  txtName_->setText(QString::fromStdString(stress->name));
  // ✅ REMOVED: Start/end time loading
  
  // Copy existing well assignments
  *assignments_ = stress->wellAssignments;
}

void WellAssignDialog::loadWells() {
  auto& wellData = Module::ProjectManager::instance().wellData();
  const auto& wells = wellData.getAllWells();

  for (const auto& well : wells) {
    int row = tblWells_->rowCount();
    tblWells_->insertRow(row);

    QString name = well.name().empty() ? QString("Well%1").arg(well.id()) : QString::fromStdString(well.name());
    tblWells_->setItem(row, 0, new QTableWidgetItem(name));

    // Status
    QString status = "Not Assigned";
    auto it = assignments_->find(well.id());
    if (it != assignments_->end()) {
      const auto& assign = it->second;
      if (!assign.isActive()) {
        status = "Inactive";
      } else {
        QStringList parts;
        if (assign.hasPumping())
          parts << "Pumping";
        if (assign.isMonitoring())
          parts << "Monitoring";
        status = parts.isEmpty() ? "Active" : parts.join(" + ");
      }
    }
    tblWells_->setItem(row, 1, new QTableWidgetItem(status));

    // Store well ID
    tblWells_->item(row, 0)->setData(Qt::UserRole, well.id());
  }
}

void WellAssignDialog::onWellSelectionChanged() {
  auto items = tblWells_->selectedItems();
  if (items.isEmpty()) {
    currentWellId_ = -1;
    chkActive_->setEnabled(false);
    chkPumping_->setEnabled(false);
    chkMonitoring_->setEnabled(false);
    return;
  }

  saveCurrentWell();

  int wellId = tblWells_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
  currentWellId_ = wellId;

  updateWellView(wellId);

  chkActive_->setEnabled(true);
}

void WellAssignDialog::updateWellView(int wellId) {
  auto& settings = Module::ProjectManager::instance().modelSettings();
  bool hasTransport = settings.hasTransport();
  bool isInverse = settings.isInverse();

  // Block signals
  chkActive_->blockSignals(true);
  chkPumping_->blockSignals(true);
  chkMonitoring_->blockSignals(true);

  auto it = assignments_->find(wellId);
  if (it != assignments_->end()) {
    const auto& assign = it->second;
    chkActive_->setChecked(assign.isActive());
    chkPumping_->setChecked(assign.hasPumping());
    chkMonitoring_->setChecked(assign.isMonitoring());
  } else {
    // Create new assignment (inactive by default)
    Model::WellStressAssignment assign;
    assign.setWellId(wellId);
    assign.setActive(false);
    (*assignments_)[wellId] = assign;

    chkActive_->setChecked(false);
    chkPumping_->setChecked(false);
    chkMonitoring_->setChecked(false);
  }

  // Unblock signals
  chkActive_->blockSignals(false);
  chkPumping_->blockSignals(false);
  chkMonitoring_->blockSignals(false);

  // Update UI state
  bool isActive = chkActive_->isChecked();
  chkPumping_->setEnabled(isActive);
  chkMonitoring_->setEnabled(isActive);

  btnPumpingRates_->setEnabled(isActive && chkPumping_->isChecked());
  btnInjectionConc_->setEnabled(isActive && chkPumping_->isChecked() && hasTransport);
  btnMeasuredHeads_->setEnabled(isActive && chkMonitoring_->isChecked() && isInverse);
  btnMeasuredConc_->setEnabled(isActive && chkMonitoring_->isChecked() && isInverse && hasTransport);

  // Show/hide transport-specific and inverse-specific buttons
  btnInjectionConc_->setVisible(hasTransport);
  btnMeasuredHeads_->setVisible(isInverse);
  btnMeasuredConc_->setVisible(isInverse && hasTransport);
}

void WellAssignDialog::saveCurrentWell() {
  if (currentWellId_ < 0)
    return;

  auto& assign = (*assignments_)[currentWellId_];
  assign.setWellId(currentWellId_);
  assign.setActive(chkActive_->isChecked());
  assign.setMonitoring(chkMonitoring_->isChecked());

  // Note: Pumping rates are set via the time series editor
  // We just track whether pumping is enabled

  updateWellStatus(currentWellId_);
}

void WellAssignDialog::updateWellStatus(int wellId) {
  for (int row = 0; row < tblWells_->rowCount(); ++row) {
    int rowWellId = tblWells_->item(row, 0)->data(Qt::UserRole).toInt();
    if (rowWellId == wellId) {
      auto it = assignments_->find(wellId);
      QString status = "Not Assigned";

      if (it != assignments_->end()) {
        const auto& assign = it->second;
        if (!assign.isActive()) {
          status = "Inactive";
        } else {
          QStringList parts;
          if (assign.hasPumping())
            parts << "Pumping";
          if (assign.isMonitoring())
            parts << "Monitoring";
          status = parts.isEmpty() ? "Active" : parts.join(" + ");
        }
      }

      tblWells_->item(row, 1)->setText(status);
      break;
    }
  }
}

void WellAssignDialog::onActiveToggled(bool checked) {
  chkPumping_->setEnabled(checked);
  chkMonitoring_->setEnabled(checked);

  if (!checked) {
    chkPumping_->setChecked(false);
    chkMonitoring_->setChecked(false);
  }

  onPumpingToggled(chkPumping_->isChecked());
  onMonitoringToggled(chkMonitoring_->isChecked());
}

void WellAssignDialog::onPumpingToggled(bool checked) {
  auto& settings = Module::ProjectManager::instance().modelSettings();
  bool hasTransport = settings.hasTransport();
  bool isActive = chkActive_->isChecked();

  btnPumpingRates_->setEnabled(isActive && checked);
  btnInjectionConc_->setEnabled(isActive && checked && hasTransport);
}

void WellAssignDialog::onMonitoringToggled(bool checked) {
  auto& settings = Module::ProjectManager::instance().modelSettings();
  bool hasTransport = settings.hasTransport();
  bool isInverse = settings.isInverse();
  bool isActive = chkActive_->isChecked();

  btnMeasuredHeads_->setEnabled(isActive && checked && isInverse);
  btnMeasuredConc_->setEnabled(isActive && checked && isInverse && hasTransport);
}

void WellAssignDialog::onEditPumpingRates() {
  if (currentWellId_ < 0)
    return;

  // TODO: Open time series editor for pumping rates
  QMessageBox::information(this, "Edit Pumping Rates",
                           "Time series editor for pumping rates will be implemented.\n\n"
                           "Positive values = Extraction (pumping out)\n"
                           "Negative values = Injection (pumping in)");
}

void WellAssignDialog::onEditInjectionConcentration() {
  if (currentWellId_ < 0)
    return;

  // TODO: Open time series editor for injection concentration
  QMessageBox::information(this, "Edit Injection Concentration",
                           "Time series editor for injection concentration will be implemented.\n\n"
                           "This defines the concentration of solute in the injected fluid.");
}

void WellAssignDialog::onEditMeasuredHeads() {
  if (currentWellId_ < 0)
    return;

  // TODO: Open time series editor for measured heads
  QMessageBox::information(this, "Edit Measured Heads",
                           "Time series editor for measured head data will be implemented.\n\n"
                           "This data is used for inverse problem calibration.");
}

void WellAssignDialog::onEditMeasuredConcentration() {
  if (currentWellId_ < 0)
    return;

  // TODO: Open time series editor for measured concentration
  QMessageBox::information(this, "Edit Measured Concentration",
                           "Time series editor for measured concentration data will be implemented.\n\n"
                           "This data is used for inverse problem calibration with transport.");
}