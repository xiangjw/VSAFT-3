#include "BoundaryConditionDialog.h"
#include "BoundaryConditionData.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QCheckBox>
#include <QRadioButton>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QMessageBox>

BoundaryConditionDialog::BoundaryConditionDialog(Model::BoundaryConditionDefinition* bc, QWidget* parent)
    : QDialog(parent), bc_(bc), backup_(*bc) {
    
    setWindowTitle(QString("Boundary Condition - %1").arg(QString::fromStdString(bc->name)));
    setMinimumWidth(600);
    setMinimumHeight(500);
    setModal(true);
    
    setupUI();
    loadValues();
}

void BoundaryConditionDialog::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    
    // Name
    auto* nameLayout = new QHBoxLayout();
    nameLayout->addWidget(new QLabel("Name:", this));
    txtName_ = new QLineEdit(this);
    nameLayout->addWidget(txtName_);
    mainLayout->addLayout(nameLayout);
    
    // ========== Flow BC Group ==========
    flowGroup_ = new QGroupBox("Flow Boundary Condition", this);
    auto* flowLayout = new QVBoxLayout(flowGroup_);
    
    // Active checkbox and type selection
    auto* flowHeaderLayout = new QHBoxLayout();
    chkFlowActive_ = new QCheckBox("Active", this);
    rbHead_ = new QRadioButton("Head", this);
    rbFlux_ = new QRadioButton("Flux", this);
    rbHead_->setChecked(true);
    
    flowHeaderLayout->addWidget(chkFlowActive_);
    flowHeaderLayout->addStretch();
    flowHeaderLayout->addWidget(rbHead_);
    flowHeaderLayout->addWidget(rbFlux_);
    flowLayout->addLayout(flowHeaderLayout);
    
    // Time series table
    flowTimeTable_ = new QTableWidget(0, 2, this);
    flowTimeTable_->setHorizontalHeaderLabels({"Time", "Value"});
    flowTimeTable_->horizontalHeader()->setStretchLastSection(true);
    flowTimeTable_->setMaximumHeight(150);
    flowLayout->addWidget(flowTimeTable_);
    
    // Add/Remove buttons
    auto* flowButtonLayout = new QHBoxLayout();
    btnAddFlowTime_ = new QPushButton("Add", this);
    btnAddFlowTime_->setMinimumWidth(60);
    btnRemoveFlowTime_ = new QPushButton("Remove", this);
    btnRemoveFlowTime_->setMinimumWidth(60);
    flowButtonLayout->addWidget(btnAddFlowTime_);
    flowButtonLayout->addWidget(btnRemoveFlowTime_);
    flowButtonLayout->addStretch();
    flowLayout->addLayout(flowButtonLayout);
    
    mainLayout->addWidget(flowGroup_);
    
    // ========== Solute BC Group ==========
    soluteGroup_ = new QGroupBox("Solute Boundary Condition", this);
    auto* soluteLayout = new QVBoxLayout(soluteGroup_);
    
    // Active checkbox and type selection
    auto* soluteHeaderLayout = new QHBoxLayout();
    chkSoluteActive_ = new QCheckBox("Active", this);
    rbConcentration_ = new QRadioButton("Concentration", this);
    rbConcFlux_ = new QRadioButton("Conc. Flux", this);
    rbConcentration_->setChecked(true);
    
    soluteHeaderLayout->addWidget(chkSoluteActive_);
    soluteHeaderLayout->addStretch();
    soluteHeaderLayout->addWidget(rbConcentration_);
    soluteHeaderLayout->addWidget(rbConcFlux_);
    soluteLayout->addLayout(soluteHeaderLayout);
    
    // Time series table
    soluteTimeTable_ = new QTableWidget(0, 2, this);
    soluteTimeTable_->setHorizontalHeaderLabels({"Time", "Value"});
    soluteTimeTable_->horizontalHeader()->setStretchLastSection(true);
    soluteTimeTable_->setMaximumHeight(150);
    soluteLayout->addWidget(soluteTimeTable_);
    
    // Add/Remove buttons
    auto* soluteButtonLayout = new QHBoxLayout();
    btnAddSoluteTime_ = new QPushButton("Add", this);
    btnAddSoluteTime_->setMinimumWidth(60);
    btnRemoveSoluteTime_ = new QPushButton("Remove", this);
    btnRemoveSoluteTime_->setMinimumWidth(60);
    soluteButtonLayout->addWidget(btnAddSoluteTime_);
    soluteButtonLayout->addWidget(btnRemoveSoluteTime_);
    soluteButtonLayout->addStretch();
    soluteLayout->addLayout(soluteButtonLayout);
    
    mainLayout->addWidget(soluteGroup_);
    
    // Dialog buttons
    auto* buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    mainLayout->addWidget(buttonBox);
    
    // Connect signals
    connect(chkFlowActive_, &QCheckBox::stateChanged, 
            this, &BoundaryConditionDialog::onFlowActiveChanged);
    connect(chkSoluteActive_, &QCheckBox::stateChanged, 
            this, &BoundaryConditionDialog::onSoluteActiveChanged);
    connect(btnAddFlowTime_, &QPushButton::clicked, 
            this, &BoundaryConditionDialog::onAddFlowTimeStep);
    connect(btnRemoveFlowTime_, &QPushButton::clicked, 
            this, &BoundaryConditionDialog::onRemoveFlowTimeStep);
    connect(btnAddSoluteTime_, &QPushButton::clicked, 
            this, &BoundaryConditionDialog::onAddSoluteTimeStep);
    connect(btnRemoveSoluteTime_, &QPushButton::clicked, 
            this, &BoundaryConditionDialog::onRemoveSoluteTimeStep);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &BoundaryConditionDialog::onAccept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void BoundaryConditionDialog::loadValues() {
    txtName_->setText(QString::fromStdString(bc_->name));
    
    // Load flow BC
    chkFlowActive_->setChecked(bc_->active);
    rbFlux_->setChecked(bc_->isFlux);
    rbHead_->setChecked(!bc_->isFlux);
    
    // Load flow time series
    for (const auto& [time, value] : bc_->waterValues) {
        int row = flowTimeTable_->rowCount();
        flowTimeTable_->insertRow(row);
        flowTimeTable_->setItem(row, 0, new QTableWidgetItem(QString::number(time, 'f', 3)));
        flowTimeTable_->setItem(row, 1, new QTableWidgetItem(QString::number(value, 'e', 6)));
    }
    
    // Load solute BC
    chkSoluteActive_->setChecked(!bc_->soluteValues.empty());
    rbConcFlux_->setChecked(bc_->isSoluteFlux);
    rbConcentration_->setChecked(!bc_->isSoluteFlux);
    
    // Load solute time series
    for (const auto& [time, value] : bc_->soluteValues) {
        int row = soluteTimeTable_->rowCount();
        soluteTimeTable_->insertRow(row);
        soluteTimeTable_->setItem(row, 0, new QTableWidgetItem(QString::number(time, 'f', 3)));
        soluteTimeTable_->setItem(row, 1, new QTableWidgetItem(QString::number(value, 'e', 6)));
    }
    
    // Update UI state
    onFlowActiveChanged(chkFlowActive_->isChecked() ? Qt::Checked : Qt::Unchecked);
    onSoluteActiveChanged(chkSoluteActive_->isChecked() ? Qt::Checked : Qt::Unchecked);
}

void BoundaryConditionDialog::saveValues() {
    bc_->name = txtName_->text().toStdString();
    
    // Save flow BC
    bc_->active = chkFlowActive_->isChecked();
    bc_->isFlux = rbFlux_->isChecked();
    
    // Save flow time series
    bc_->waterValues.clear();
    for (int i = 0; i < flowTimeTable_->rowCount(); ++i) {
        double time = flowTimeTable_->item(i, 0)->text().toDouble();
        double value = flowTimeTable_->item(i, 1)->text().toDouble();
        bc_->waterValues[time] = value;
    }
    
    // Save solute BC
    bc_->isSoluteFlux = rbConcFlux_->isChecked();
    
    // Save solute time series (only if active)
    bc_->soluteValues.clear();
    if (chkSoluteActive_->isChecked()) {
        for (int i = 0; i < soluteTimeTable_->rowCount(); ++i) {
            double time = soluteTimeTable_->item(i, 0)->text().toDouble();
            double value = soluteTimeTable_->item(i, 1)->text().toDouble();
            bc_->soluteValues[time] = value;
        }
    }
}

void BoundaryConditionDialog::onAccept() {
    saveValues();
    accept();
}

void BoundaryConditionDialog::onFlowActiveChanged(int state) {
    bool enabled = (state == Qt::Checked);
    rbHead_->setEnabled(enabled);
    rbFlux_->setEnabled(enabled);
    flowTimeTable_->setEnabled(enabled);
    btnAddFlowTime_->setEnabled(enabled);
    btnRemoveFlowTime_->setEnabled(enabled);
}

void BoundaryConditionDialog::onSoluteActiveChanged(int state) {
    bool enabled = (state == Qt::Checked);
    rbConcentration_->setEnabled(enabled);
    rbConcFlux_->setEnabled(enabled);
    soluteTimeTable_->setEnabled(enabled);
    btnAddSoluteTime_->setEnabled(enabled);
    btnRemoveSoluteTime_->setEnabled(enabled);
}

void BoundaryConditionDialog::onAddFlowTimeStep() {
    int row = flowTimeTable_->rowCount();
    flowTimeTable_->insertRow(row);
    flowTimeTable_->setItem(row, 0, new QTableWidgetItem("0.0"));
    flowTimeTable_->setItem(row, 1, new QTableWidgetItem("0.0"));
}

void BoundaryConditionDialog::onRemoveFlowTimeStep() {
    int row = flowTimeTable_->currentRow();
    if (row >= 0) {
        flowTimeTable_->removeRow(row);
    }
}

void BoundaryConditionDialog::onAddSoluteTimeStep() {
    int row = soluteTimeTable_->rowCount();
    soluteTimeTable_->insertRow(row);
    soluteTimeTable_->setItem(row, 0, new QTableWidgetItem("0.0"));
    soluteTimeTable_->setItem(row, 1, new QTableWidgetItem("0.0"));
}

void BoundaryConditionDialog::onRemoveSoluteTimeStep() {
    int row = soluteTimeTable_->currentRow();
    if (row >= 0) {
        soluteTimeTable_->removeRow(row);
    }
}