#include "WellAssignDialog.h"
#include "ProjectManager.h"
#include "Stress.h"
#include "StressData.h"
#include "WellData.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QCheckBox>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QLineEdit>
#include <QFormLayout>

WellAssignDialog::WellAssignDialog(int stressId, QWidget* parent)
    : QDialog(parent), stressId_(stressId)
    , assignments_(std::make_unique<std::map<int, Model::WellStressAssignment>>()) {
    setWindowTitle("Edit Stress Scenario");
    resize(800, 600);  // Slightly taller for stress properties
    
    setupUI();
    loadStress();  // ADD THIS
    loadWells();
}

WellAssignDialog::~WellAssignDialog() = default;  // Destructor needed for unique_ptr with incomplete type

const std::map<int, Model::WellStressAssignment>& WellAssignDialog::getAssignments() const {
    return *assignments_;  // Dereference unique_ptr
}

QString WellAssignDialog::getStressName() const {
    return txtName_->text();
}

bool WellAssignDialog::getStressActive() const {
    return chkActive_->isChecked();
}

void WellAssignDialog::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    
    // ========== Stress Properties Section (TOP) ==========
    auto* stressGroup = new QGroupBox("Stress Properties", this);
    auto* stressLayout = new QFormLayout(stressGroup);
    
    txtName_ = new QLineEdit(this);
    stressLayout->addRow("Name:", txtName_);
    
    chkActive_ = new QCheckBox("Active", this);
    stressLayout->addRow("", chkActive_);
    
    mainLayout->addWidget(stressGroup);
    
    // ========== Well Configuration Section (BOTTOM) ==========
    auto* wellGroup = new QGroupBox("Well Assignments", this);
    auto* wellGroupLayout = new QVBoxLayout(wellGroup);
    
    auto* topLabel = new QLabel(
        "Configure which wells are active in this stress and their pumping/monitoring settings:",
        this);
    topLabel->setWordWrap(true);
    wellGroupLayout->addWidget(topLabel);
    
    // Horizontal layout: well list on left, config on right
    auto* hLayout = new QHBoxLayout();
    
    // Well list (left side) - MORE COMPACT
    tblWells_ = new QTableWidget(this);
    tblWells_->setColumnCount(2);
    tblWells_->setHorizontalHeaderLabels({"Well", "Status"});  // Shorter header
    tblWells_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblWells_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblWells_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblWells_->horizontalHeader()->setStretchLastSection(true);
    tblWells_->setColumnWidth(0, 60);      // Well name - narrower
    tblWells_->setMaximumWidth(180);       // Reduce from 250
    tblWells_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    hLayout->addWidget(tblWells_);
    
    // Configuration panel (right side)
    auto* configLayout = new QVBoxLayout();
    
    // Pumping group
    auto* pumpGroup = new QGroupBox("Pumping", this);
    auto* pumpLayout = new QVBoxLayout(pumpGroup);
    
    chkPumping_ = new QCheckBox("Enable Pumping", this);
    pumpLayout->addWidget(chkPumping_);
    
    auto* flowLayout = new QHBoxLayout();
    chkFlow_ = new QCheckBox("Flow", this);
    chkFlow_->setEnabled(false);
    btnFlow_ = new QPushButton("Edit Data...", this);
    btnFlow_->setEnabled(false);
    flowLayout->addWidget(chkFlow_);
    flowLayout->addWidget(btnFlow_);
    flowLayout->addStretch();
    pumpLayout->addLayout(flowLayout);
    
    auto* soluteLayout = new QHBoxLayout();
    chkSolute_ = new QCheckBox("Solute", this);
    chkSolute_->setEnabled(false);
    btnSolute_ = new QPushButton("Edit Data...", this);
    btnSolute_->setEnabled(false);
    soluteLayout->addWidget(chkSolute_);
    soluteLayout->addWidget(btnSolute_);
    soluteLayout->addStretch();
    pumpLayout->addLayout(soluteLayout);
    
    configLayout->addWidget(pumpGroup);
    
    // Monitoring group
    auto* monGroup = new QGroupBox("Monitoring/Observation", this);
    auto* monLayout = new QVBoxLayout(monGroup);
    
    chkMonitoring_ = new QCheckBox("Enable Monitoring", this);
    monLayout->addWidget(chkMonitoring_);
    
    auto* headLayout = new QHBoxLayout();
    chkHead_ = new QCheckBox("Head", this);
    chkHead_->setEnabled(false);
    btnHead_ = new QPushButton("Edit Data...", this);
    btnHead_->setEnabled(false);
    headLayout->addWidget(chkHead_);
    headLayout->addWidget(btnHead_);
    headLayout->addStretch();
    monLayout->addLayout(headLayout);
    
    auto* concLayout = new QHBoxLayout();
    chkConcentration_ = new QCheckBox("Concentration", this);
    chkConcentration_->setEnabled(false);
    btnConcentration_ = new QPushButton("Edit Data...", this);
    btnConcentration_->setEnabled(false);
    concLayout->addWidget(chkConcentration_);
    concLayout->addWidget(btnConcentration_);
    concLayout->addStretch();
    monLayout->addLayout(concLayout);
    
    auto* moistLayout = new QHBoxLayout();
    chkMoisture_ = new QCheckBox("Moisture", this);
    chkMoisture_->setEnabled(false);
    btnMoisture_ = new QPushButton("Edit Data...", this);
    btnMoisture_->setEnabled(false);
    moistLayout->addWidget(chkMoisture_);
    moistLayout->addWidget(btnMoisture_);
    moistLayout->addStretch();
    monLayout->addLayout(moistLayout);
    
    configLayout->addWidget(monGroup);
    configLayout->addStretch();
    
    hLayout->addLayout(configLayout);
    wellGroupLayout->addLayout(hLayout);
    
    mainLayout->addWidget(wellGroup);
    
    // Buttons
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttonBox);
    
    // Connect signals
    connect(tblWells_, &QTableWidget::itemSelectionChanged, this, &WellAssignDialog::onWellSelectionChanged);
    connect(chkPumping_, &QCheckBox::checkStateChanged, this, &WellAssignDialog::onPumpingToggled);
    connect(chkMonitoring_, &QCheckBox::checkStateChanged, this, &WellAssignDialog::onMonitoringToggled);
    connect(chkFlow_, &QCheckBox::checkStateChanged, this, &WellAssignDialog::onFlowToggled);
    connect(chkSolute_, &QCheckBox::checkStateChanged, this, &WellAssignDialog::onSoluteToggled);
    connect(chkHead_, &QCheckBox::checkStateChanged, this, &WellAssignDialog::onHeadToggled);
    connect(chkConcentration_, &QCheckBox::checkStateChanged, this, &WellAssignDialog::onConcentrationToggled);
    connect(chkMoisture_, &QCheckBox::checkStateChanged, this, &WellAssignDialog::onMoistureToggled);
    connect(btnFlow_, &QPushButton::clicked, this, &WellAssignDialog::onEditFlowData);
    connect(btnSolute_, &QPushButton::clicked, this, &WellAssignDialog::onEditSoluteData);
    connect(btnHead_, &QPushButton::clicked, this, &WellAssignDialog::onEditHeadData);
    connect(btnConcentration_, &QPushButton::clicked, this, &WellAssignDialog::onEditConcentrationData);
    connect(btnMoisture_, &QPushButton::clicked, this, &WellAssignDialog::onEditMoistureData);
}

void WellAssignDialog::loadStress() {
    auto& stressData = Module::ProjectManager::instance().stressData();
    auto* stress = stressData.getStress(stressId_);
    
    if (!stress) return;
    
    txtName_->setText(QString::fromStdString(stress->name));
    chkActive_->setChecked(stress->active);
}

void WellAssignDialog::loadWells() {
    auto& wellData = Module::ProjectManager::instance().wellData();
    auto& stressData = Module::ProjectManager::instance().stressData();
    auto* stress = stressData.getStress(stressId_);
    
    if (!stress) return;
    
    // Copy existing assignments - use * to dereference unique_ptr
    *assignments_ = stress->wellAssignments;
    
    const auto& wells = wellData.getAllWells();
    
    for (const auto& well : wells) {
        int row = tblWells_->rowCount();
        tblWells_->insertRow(row);
        
        tblWells_->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(well.name)));
        
        QString status = "Not Assigned";
        if (assignments_->find(well.id) != assignments_->end()) {  // Use -> instead of .
            const auto& assign = (*assignments_)[well.id];
            QStringList parts;
            if (assign.isPumping) parts << "Pumping";
            if (assign.isMonitoring) parts << "Monitoring";
            status = parts.isEmpty() ? "Assigned" : parts.join(", ");
        }
        tblWells_->setItem(row, 1, new QTableWidgetItem(status));
        
        // Store well ID
        tblWells_->item(row, 0)->setData(Qt::UserRole, well.id);
    }
}

void WellAssignDialog::onWellSelectionChanged() {
    auto items = tblWells_->selectedItems();
    if (items.isEmpty()) {
        currentWellId_ = -1;
        chkPumping_->setEnabled(false);
        chkMonitoring_->setEnabled(false);
        return;
    }
    
    saveCurrentWell();
    
    int wellId = tblWells_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    currentWellId_ = wellId;
    
    updateWellView(wellId);
    
    chkPumping_->setEnabled(true);
    chkMonitoring_->setEnabled(true);
}

void WellAssignDialog::updateWellView(int wellId) {
    // Block signals during update
    chkPumping_->blockSignals(true);
    chkMonitoring_->blockSignals(true);
    chkFlow_->blockSignals(true);
    chkSolute_->blockSignals(true);
    chkHead_->blockSignals(true);
    chkConcentration_->blockSignals(true);
    chkMoisture_->blockSignals(true);
    
    auto it = assignments_->find(wellId);  // Use ->
    if (it != assignments_->end()) {
        const auto& assign = it->second;
        chkPumping_->setChecked(assign.isPumping);
        chkMonitoring_->setChecked(assign.isMonitoring);
        chkFlow_->setChecked(assign.hasFlow);
        chkSolute_->setChecked(assign.hasSolute);
        chkHead_->setChecked(assign.hasHead);
        chkConcentration_->setChecked(assign.hasConcentration);
        chkMoisture_->setChecked(assign.hasMoisture);
    } else {
        // Create default assignment
        Model::WellStressAssignment assign;
        assign.wellId = wellId;
        (*assignments_)[wellId] = assign;  // Use (*assignments_)
        
        chkPumping_->setChecked(false);
        chkMonitoring_->setChecked(false);
        chkFlow_->setChecked(false);
        chkSolute_->setChecked(false);
        chkHead_->setChecked(false);
        chkConcentration_->setChecked(false);
        chkMoisture_->setChecked(false);
    }
    
    // Unblock signals
    chkPumping_->blockSignals(false);
    chkMonitoring_->blockSignals(false);
    chkFlow_->blockSignals(false);
    chkSolute_->blockSignals(false);
    chkHead_->blockSignals(false);
    chkConcentration_->blockSignals(false);
    chkMoisture_->blockSignals(false);
    
    // Update enabled states
    onPumpingToggled(chkPumping_->isChecked() ? Qt::Checked : Qt::Unchecked);
    onMonitoringToggled(chkMonitoring_->isChecked() ? Qt::Checked : Qt::Unchecked);
}

void WellAssignDialog::saveCurrentWell() {
    if (currentWellId_ < 0) return;
    
    auto& assign = (*assignments_)[currentWellId_];  // Use (*assignments_)
    assign.wellId = currentWellId_;
    assign.isPumping = chkPumping_->isChecked();
    assign.isMonitoring = chkMonitoring_->isChecked();
    assign.hasFlow = chkFlow_->isChecked();
    assign.hasSolute = chkSolute_->isChecked();
    assign.hasHead = chkHead_->isChecked();
    assign.hasConcentration = chkConcentration_->isChecked();
    assign.hasMoisture = chkMoisture_->isChecked();
    
    // Update status in table
    for (int row = 0; row < tblWells_->rowCount(); ++row) {
        int wellId = tblWells_->item(row, 0)->data(Qt::UserRole).toInt();
        if (wellId == currentWellId_) {
            QStringList parts;
            if (assign.isPumping) parts << "Pumping";
            if (assign.isMonitoring) parts << "Monitoring";
            QString status = parts.isEmpty() ? "Assigned" : parts.join(", ");
            tblWells_->item(row, 1)->setText(status);
            break;
        }
    }
}

void WellAssignDialog::onPumpingToggled(int state) {
    bool enabled = (state == Qt::Checked);
    chkFlow_->setEnabled(enabled);
    chkSolute_->setEnabled(enabled);
    btnFlow_->setEnabled(enabled && chkFlow_->isChecked());
    btnSolute_->setEnabled(enabled && chkSolute_->isChecked());
}

void WellAssignDialog::onMonitoringToggled(int state) {
    bool enabled = (state == Qt::Checked);
    chkHead_->setEnabled(enabled);
    chkConcentration_->setEnabled(enabled);
    chkMoisture_->setEnabled(enabled);
    btnHead_->setEnabled(enabled && chkHead_->isChecked());
    btnConcentration_->setEnabled(enabled && chkConcentration_->isChecked());
    btnMoisture_->setEnabled(enabled && chkMoisture_->isChecked());
}

void WellAssignDialog::onFlowToggled(int state) {
    btnFlow_->setEnabled(state == Qt::Checked);
}

void WellAssignDialog::onSoluteToggled(int state) {
    btnSolute_->setEnabled(state == Qt::Checked);
}

void WellAssignDialog::onHeadToggled(int state) {
    btnHead_->setEnabled(state == Qt::Checked);
}

void WellAssignDialog::onConcentrationToggled(int state) {
    btnConcentration_->setEnabled(state == Qt::Checked);
}

void WellAssignDialog::onMoistureToggled(int state) {
    btnMoisture_->setEnabled(state == Qt::Checked);
}

void WellAssignDialog::onEditFlowData() {
    if (currentWellId_ < 0) return;
    QMessageBox::information(this, "Edit Flow Data",
        "Time series editor will be implemented.\n"
        "This will allow editing flow rate over time.");
}

void WellAssignDialog::onEditSoluteData() {
    if (currentWellId_ < 0) return;
    QMessageBox::information(this, "Edit Solute Data",
        "Time series editor will be implemented.\n"
        "This will allow editing solute mass rate over time.");
}

void WellAssignDialog::onEditHeadData() {
    if (currentWellId_ < 0) return;
    QMessageBox::information(this, "Edit Head Data",
        "Time series editor will be implemented.\n"
        "This will allow editing observed head over time.");
}

void WellAssignDialog::onEditConcentrationData() {
    if (currentWellId_ < 0) return;
    QMessageBox::information(this, "Edit Concentration Data",
        "Time series editor will be implemented.\n"
        "This will allow editing observed concentration over time.");
}

void WellAssignDialog::onEditMoistureData() {
    if (currentWellId_ < 0) return;
    QMessageBox::information(this, "Edit Moisture Data",
        "Time series editor will be implemented.\n"
        "This will allow editing observed moisture over time.");
}