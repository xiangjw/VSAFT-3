#include "WellPanel.h"
#include "ProjectManager.h"
#include "WellDefinition.h"
#include "WellData.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QCheckBox>

WellPanel::WellPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    loadWells();
}

void WellPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(5);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    // ========== Well Management Group ==========
    wellGroup_ = new QGroupBox("Well Management", this);
    auto* wellLayout = new QVBoxLayout(wellGroup_);
    wellLayout->setSpacing(5);

    // Well Table - MORE COMPACT
    tblWells_ = new QTableWidget(this);
    tblWells_->setColumnCount(3);  // Reduce from 4 to 3 columns
    tblWells_->setHorizontalHeaderLabels({"Name", "Type", "Location"});  // Remove Elevation
    tblWells_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblWells_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblWells_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblWells_->verticalHeader()->setVisible(false);
    tblWells_->verticalHeader()->setDefaultSectionSize(18);
    tblWells_->setColumnWidth(0, 60);   // Name - narrower
    tblWells_->setColumnWidth(1, 50);   // Type - narrower
    tblWells_->setColumnWidth(2, 80);   // Location - narrower
    tblWells_->horizontalHeader()->setStretchLastSection(false);
    tblWells_->setAlternatingRowColors(true);
    tblWells_->setMaximumHeight(150);
    tblWells_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    tblWells_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);  // ADD THIS
    tblWells_->setStyleSheet("QTableWidget { font-size: 8pt; }");
    wellLayout->addWidget(tblWells_);

    // Buttons
    auto* buttonLayout = new QHBoxLayout();
    
    btnAdd_ = new QPushButton("Add", this);
    btnAdd_->setToolTip("Create a new well");
    btnAdd_->setMinimumWidth(60);
    btnAdd_->setMinimumHeight(26);
    buttonLayout->addWidget(btnAdd_);
    
    btnEdit_ = new QPushButton("Edit", this);
    btnEdit_->setToolTip("Edit selected well");
    btnEdit_->setMinimumWidth(60);
    btnEdit_->setMinimumHeight(26);
    btnEdit_->setEnabled(false);
    buttonLayout->addWidget(btnEdit_);
    
    btnRemove_ = new QPushButton("Remove", this);
    btnRemove_->setToolTip("Remove selected well");
    btnRemove_->setMinimumWidth(60);
    btnRemove_->setMinimumHeight(26);
    btnRemove_->setEnabled(false);
    buttonLayout->addWidget(btnRemove_);
    
    buttonLayout->addStretch();
    wellLayout->addLayout(buttonLayout);

    mainLayout->addWidget(wellGroup_);
    mainLayout->addStretch();

    // Connect signals
    connect(btnAdd_, &QPushButton::clicked, this, &WellPanel::onAddWell);
    connect(btnEdit_, &QPushButton::clicked, this, &WellPanel::onEditWell);
    connect(btnRemove_, &QPushButton::clicked, this, &WellPanel::onRemoveWell);
    connect(tblWells_, &QTableWidget::itemSelectionChanged, this, &WellPanel::onWellSelectionChanged);
    connect(tblWells_, &QTableWidget::cellDoubleClicked, this, &WellPanel::onEditWell);
}

void WellPanel::loadWells() {
    refreshWellTable();
}

void WellPanel::refreshWellTable() {
    tblWells_->setRowCount(0);
    
    auto& wellData = Module::ProjectManager::instance().wellData();
    const auto& wells = wellData.getAllWells();
    
    for (const auto& well : wells) {
        int row = tblWells_->rowCount();
        tblWells_->insertRow(row);
        tblWells_->setRowHeight(row, 18);
        
        // Name
        tblWells_->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(well.name)));
        
        // Type - abbreviated
        QString typeStr;
        switch (well.type) {
            case Model::WellType::Pumping: typeStr = "Pump"; break;
            case Model::WellType::Monitoring: typeStr = "Mon"; break;
        }
        tblWells_->setItem(row, 1, new QTableWidgetItem(typeStr));
        
        // Location (more compact format)
        QString locStr = QString("(%1,%2)").arg(well.x, 0, 'f', 0).arg(well.y, 0, 'f', 0);  // No decimals
        tblWells_->setItem(row, 2, new QTableWidgetItem(locStr));
        
        // Store well ID in first item
        tblWells_->item(row, 0)->setData(Qt::UserRole, well.id);
        
        // Color code by type
        QColor rowColor;
        switch (well.type) {
            case Model::WellType::Pumping: rowColor = QColor(255, 220, 220); break;
            case Model::WellType::Monitoring: rowColor = QColor(220, 220, 255); break;
        }
        
        for (int col = 0; col < tblWells_->columnCount(); ++col) {
            tblWells_->item(row, col)->setBackground(rowColor);
        }
    }
}

void WellPanel::onAddWell() {
    // Create well editor dialog
    QDialog dialog(this);
    dialog.setWindowTitle("Add New Well");
    dialog.resize(350, 220);  // Further reduced height
    
    auto* layout = new QFormLayout(&dialog);
    
    // Name
    auto* txtName = new QLineEdit(&dialog);
    txtName->setText("New Well");
    layout->addRow("Name:", txtName);
    
    // Type
    auto* cmbType = new QComboBox(&dialog);
    cmbType->addItem("Pumping", static_cast<int>(Model::WellType::Pumping));
    cmbType->addItem("Monitoring", static_cast<int>(Model::WellType::Monitoring));
    layout->addRow("Type:", cmbType);
    
    // Location
    auto* spnX = new QDoubleSpinBox(&dialog);
    spnX->setRange(-10000, 10000);
    spnX->setDecimals(2);
    layout->addRow("X Coordinate:", spnX);
    
    auto* spnY = new QDoubleSpinBox(&dialog);
    spnY->setRange(-10000, 10000);
    spnY->setDecimals(2);
    layout->addRow("Y Coordinate:", spnY);
    
    // Elevation (bottom only)
    auto* spnElevation = new QDoubleSpinBox(&dialog);
    spnElevation->setRange(-1000, 1000);
    spnElevation->setValue(-10.0);
    spnElevation->setDecimals(2);
    spnElevation->setToolTip("Bottom elevation of the well");
    layout->addRow("Elevation:", spnElevation);
    
    // Description
    auto* txtDesc = new QLineEdit(&dialog);
    layout->addRow("Description:", txtDesc);
    
    // Active
    auto* chkActive = new QCheckBox("Active", &dialog);
    chkActive->setChecked(true);
    layout->addRow("", chkActive);
    
    // Buttons
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(buttonBox);
    
    if (dialog.exec() == QDialog::Accepted) {
        Model::WellDefinition well;
        well.name = txtName->text().toStdString();
        well.type = static_cast<Model::WellType>(cmbType->currentData().toInt());
        well.x = spnX->value();
        well.y = spnY->value();
        well.bottomZ = spnElevation->value();
        well.description = txtDesc->text().toStdString();
        well.active = chkActive->isChecked();
        
        if (!well.isValid()) {
            QMessageBox::warning(this, "Invalid Well",
                QString("Well validation failed: %1").arg(QString::fromStdString(well.validationMessage())));
            return;
        }
        
        Module::ProjectManager::instance().addWell(well);
        refreshWellTable();
        emit signalWellsChanged();
    }
}

void WellPanel::onEditWell() {
    auto selectedItems = tblWells_->selectedItems();
    if (selectedItems.isEmpty()) return;
    
    int row = selectedItems.first()->row();
    int wellId = tblWells_->item(row, 0)->data(Qt::UserRole).toInt();
    
    auto& wellData = Module::ProjectManager::instance().wellData();
    const auto* well = wellData.getWell(wellId);
    if (!well) return;
    
    // Create edit dialog
    QDialog dialog(this);
    dialog.setWindowTitle(QString("Edit Well: %1").arg(QString::fromStdString(well->name)));
    dialog.resize(350, 220);  // Further reduced height
    
    auto* layout = new QFormLayout(&dialog);
    
    // Name
    auto* txtName = new QLineEdit(&dialog);
    txtName->setText(QString::fromStdString(well->name));
    layout->addRow("Name:", txtName);
    
    // Type
    auto* cmbType = new QComboBox(&dialog);
    cmbType->addItem("Pumping", static_cast<int>(Model::WellType::Pumping));
    cmbType->addItem("Monitoring", static_cast<int>(Model::WellType::Monitoring));
    cmbType->setCurrentIndex(static_cast<int>(well->type));
    layout->addRow("Type:", cmbType);
    
    // Location
    auto* spnX = new QDoubleSpinBox(&dialog);
    spnX->setRange(-10000, 10000);
    spnX->setDecimals(2);
    spnX->setValue(well->x);
    layout->addRow("X Coordinate:", spnX);
    
    auto* spnY = new QDoubleSpinBox(&dialog);
    spnY->setRange(-10000, 10000);
    spnY->setDecimals(2);
    spnY->setValue(well->y);
    layout->addRow("Y Coordinate:", spnY);
    
    // Elevation (bottom only)
    auto* spnElevation = new QDoubleSpinBox(&dialog);
    spnElevation->setRange(-1000, 1000);
    spnElevation->setValue(well->bottomZ);
    spnElevation->setDecimals(2);
    spnElevation->setToolTip("Bottom elevation of the well");
    layout->addRow("Elevation:", spnElevation);
    
    // Description
    auto* txtDesc = new QLineEdit(&dialog);
    txtDesc->setText(QString::fromStdString(well->description));
    layout->addRow("Description:", txtDesc);
    
    // Active
    auto* chkActive = new QCheckBox("Active", &dialog);
    chkActive->setChecked(well->active);
    layout->addRow("", chkActive);
    
    // Buttons
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(buttonBox);
    
    if (dialog.exec() == QDialog::Accepted) {
        Model::WellDefinition updatedWell = *well;
        updatedWell.name = txtName->text().toStdString();
        updatedWell.type = static_cast<Model::WellType>(cmbType->currentData().toInt());
        updatedWell.x = spnX->value();
        updatedWell.y = spnY->value();
        updatedWell.bottomZ = spnElevation->value();
        updatedWell.description = txtDesc->text().toStdString();
        updatedWell.active = chkActive->isChecked();
        
        if (!updatedWell.isValid()) {
            QMessageBox::warning(this, "Invalid Well",
                QString("Well validation failed: %1").arg(QString::fromStdString(updatedWell.validationMessage())));
            return;
        }
        
        Module::ProjectManager::instance().updateWell(wellId, updatedWell);
        refreshWellTable();
        emit signalWellsChanged();
    }
}

void WellPanel::onRemoveWell() {
    auto selectedItems = tblWells_->selectedItems();
    if (selectedItems.isEmpty()) return;
    
    int row = selectedItems.first()->row();
    int wellId = tblWells_->item(row, 0)->data(Qt::UserRole).toInt();
    
    auto& wellData = Module::ProjectManager::instance().wellData();
    const auto* well = wellData.getWell(wellId);
    if (!well) return;
    
    auto reply = QMessageBox::question(this, "Remove Well",
        QString("Remove well '%1'?")
        .arg(QString::fromStdString(well->name)),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        Module::ProjectManager::instance().removeWell(wellId);
        refreshWellTable();
        emit signalWellsChanged();
    }
}

void WellPanel::onWellSelectionChanged() {
    auto selectedItems = tblWells_->selectedItems();
    bool hasSelection = !selectedItems.isEmpty();
    
    btnEdit_->setEnabled(hasSelection);
    btnRemove_->setEnabled(hasSelection);
    
}