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
#include <QTextEdit>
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
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // ========== Well Table ==========
    tblWells_ = new QTableWidget(this);
    tblWells_->setColumnCount(5);
    tblWells_->setHorizontalHeaderLabels({"Name", "Type", "Location (X, Y)", "Depth Range", "Active"});
    tblWells_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblWells_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblWells_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblWells_->horizontalHeader()->setStretchLastSection(false);
    tblWells_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    tblWells_->setAlternatingRowColors(true);
    mainLayout->addWidget(tblWells_, 3);

    // ========== Buttons ==========
    auto* buttonLayout = new QHBoxLayout();
    
    btnAdd_ = new QPushButton("Add Well", this);
    btnAdd_->setToolTip("Create a new well");
    buttonLayout->addWidget(btnAdd_);
    
    btnEdit_ = new QPushButton("Edit Well", this);
    btnEdit_->setToolTip("Edit selected well");
    btnEdit_->setEnabled(false);
    buttonLayout->addWidget(btnEdit_);
    
    btnRemove_ = new QPushButton("Remove Well", this);
    btnRemove_->setToolTip("Remove selected well");
    btnRemove_->setEnabled(false);
    buttonLayout->addWidget(btnRemove_);
    
    btnAssignToGrid_ = new QPushButton("Assign to Grid", this);
    btnAssignToGrid_->setToolTip("Automatically assign well to grid nodes based on location");
    btnAssignToGrid_->setEnabled(false);
    buttonLayout->addWidget(btnAssignToGrid_);
    
    buttonLayout->addStretch();
    mainLayout->addLayout(buttonLayout);

    // ========== Info Display ==========
    auto* infoGroup = new QGroupBox("Well Information", this);
    auto* infoLayout = new QVBoxLayout(infoGroup);
    
    txtInfo_ = new QTextEdit(this);
    txtInfo_->setReadOnly(true);
    txtInfo_->setMaximumHeight(100);
    txtInfo_->setHtml("<i>Select a well to view details</i>");
    infoLayout->addWidget(txtInfo_);
    
    mainLayout->addWidget(infoGroup, 1);

    // Connect signals
    connect(btnAdd_, &QPushButton::clicked, this, &WellPanel::onAddWell);
    connect(btnEdit_, &QPushButton::clicked, this, &WellPanel::onEditWell);
    connect(btnRemove_, &QPushButton::clicked, this, &WellPanel::onRemoveWell);
    connect(btnAssignToGrid_, &QPushButton::clicked, this, &WellPanel::onAssignToGrid);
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
        
        // Name
        tblWells_->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(well.name)));
        
        // Type
        QString typeStr = QString::fromStdString(Model::wellTypeToString(well.type));
        tblWells_->setItem(row, 1, new QTableWidgetItem(typeStr));
        
        // Location
        QString locStr = QString("(%1, %2)").arg(well.x, 0, 'f', 2).arg(well.y, 0, 'f', 2);
        tblWells_->setItem(row, 2, new QTableWidgetItem(locStr));
        
        // Depth range
        QString depthStr = QString("%1 to %2 m").arg(well.topZ, 0, 'f', 2).arg(well.bottomZ, 0, 'f', 2);
        tblWells_->setItem(row, 3, new QTableWidgetItem(depthStr));
        
        // Active
        tblWells_->setItem(row, 4, new QTableWidgetItem(well.active ? "Yes" : "No"));
        
        // Store well ID in first item
        tblWells_->item(row, 0)->setData(Qt::UserRole, well.id);
        
        // Color code by type
        QColor rowColor;
        switch (well.type) {
            case Model::WellType::Pumping: rowColor = QColor(255, 200, 200); break;
            case Model::WellType::Injection: rowColor = QColor(200, 255, 200); break;
            case Model::WellType::Monitoring: rowColor = QColor(200, 200, 255); break;
            case Model::WellType::Recharge: rowColor = QColor(200, 255, 255); break;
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
    dialog.resize(400, 500);
    
    auto* layout = new QFormLayout(&dialog);
    
    // Name
    auto* txtName = new QLineEdit(&dialog);
    txtName->setText("New Well");
    layout->addRow("Name:", txtName);
    
    // Type
    auto* cmbType = new QComboBox(&dialog);
    cmbType->addItem("Pumping", static_cast<int>(Model::WellType::Pumping));
    cmbType->addItem("Injection", static_cast<int>(Model::WellType::Injection));
    cmbType->addItem("Monitoring", static_cast<int>(Model::WellType::Monitoring));
    cmbType->addItem("Recharge", static_cast<int>(Model::WellType::Recharge));
    layout->addRow("Type:", cmbType);
    
    // Location
    auto* spnX = new QDoubleSpinBox(&dialog);
    spnX->setRange(-10000, 10000);
    spnX->setDecimals(2);
    spnX->setSuffix(" m");
    layout->addRow("X Coordinate:", spnX);
    
    auto* spnY = new QDoubleSpinBox(&dialog);
    spnY->setRange(-10000, 10000);
    spnY->setDecimals(2);
    spnY->setSuffix(" m");
    layout->addRow("Y Coordinate:", spnY);
    
    // Depth
    auto* spnTopZ = new QDoubleSpinBox(&dialog);
    spnTopZ->setRange(-1000, 1000);
    spnTopZ->setValue(0.0);
    spnTopZ->setDecimals(2);
    spnTopZ->setSuffix(" m");
    layout->addRow("Top Elevation:", spnTopZ);
    
    auto* spnBottomZ = new QDoubleSpinBox(&dialog);
    spnBottomZ->setRange(-1000, 1000);
    spnBottomZ->setValue(-10.0);
    spnBottomZ->setDecimals(2);
    spnBottomZ->setSuffix(" m");
    layout->addRow("Bottom Elevation:", spnBottomZ);
    
    // Radius
    auto* spnRadius = new QDoubleSpinBox(&dialog);
    spnRadius->setRange(0.01, 10.0);
    spnRadius->setValue(0.1);
    spnRadius->setDecimals(3);
    spnRadius->setSuffix(" m");
    layout->addRow("Well Radius:", spnRadius);
    
    // Pumping rate (for pumping wells)
    auto* spnRate = new QDoubleSpinBox(&dialog);
    spnRate->setRange(-10000, 10000);
    spnRate->setValue(-100.0);
    spnRate->setDecimals(2);
    spnRate->setSuffix(" m³/day");
    spnRate->setToolTip("Negative for pumping, positive for injection");
    layout->addRow("Pumping Rate:", spnRate);
    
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
        well.topZ = spnTopZ->value();
        well.bottomZ = spnBottomZ->value();
        well.radius = spnRadius->value();
        well.description = txtDesc->text().toStdString();
        well.active = chkActive->isChecked();
        
        // Add pumping rate at time 0
        if (well.type == Model::WellType::Pumping || well.type == Model::WellType::Injection) {
            well.pumpingRate[0.0] = spnRate->value();
        }
        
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
    
    // TODO: Create full well editor dialog (similar to onAddWell but pre-filled)
    QMessageBox::information(this, "Edit Well",
        QString("Edit functionality for well '%1' will be implemented here.\n"
                "This will include time series editing for pumping rates and concentrations.")
        .arg(QString::fromStdString(well->name)));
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
        QString("Remove well '%1'?\nThis will also remove all node assignments.")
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
    btnAssignToGrid_->setEnabled(hasSelection);
    
    if (hasSelection) {
        int row = selectedItems.first()->row();
        int wellId = tblWells_->item(row, 0)->data(Qt::UserRole).toInt();
        
        auto& wellData = Module::ProjectManager::instance().wellData();
        const auto* well = wellData.getWell(wellId);
        if (well) {
            QString info = QString(
                "<b>%1</b><br>"
                "Type: %2<br>"
                "Location: (%3, %4) m<br>"
                "Depth: %5 to %6 m<br>"
                "Radius: %7 m<br>"
                "Status: %8<br>")
                .arg(QString::fromStdString(well->name))
                .arg(QString::fromStdString(Model::wellTypeToString(well->type)))
                .arg(well->x, 0, 'f', 2)
                .arg(well->y, 0, 'f', 2)
                .arg(well->topZ, 0, 'f', 2)
                .arg(well->bottomZ, 0, 'f', 2)
                .arg(well->radius, 0, 'f', 3)
                .arg(well->active ? "Active" : "Inactive");
            
            if (!well->description.empty()) {
                info += QString("<br><i>%1</i>").arg(QString::fromStdString(well->description));
            }
            
            // Show pumping rate info
            if (!well->pumpingRate.empty()) {
                info += QString("<br><br><b>Pumping Schedule:</b><br>");
                int count = 0;
                for (const auto& [time, rate] : well->pumpingRate) {
                    if (count++ < 3) {
                        info += QString("t=%1d: %2 m³/day<br>").arg(time, 0, 'f', 1).arg(rate, 0, 'f', 2);
                    }
                }
                if (well->pumpingRate.size() > 3) {
                    info += QString("<i>... and %1 more time points</i>").arg(well->pumpingRate.size() - 3);
                }
            }
            
            txtInfo_->setHtml(info);
        }
    } else {
        txtInfo_->setHtml("<i>Select a well to view details</i>");
    }
}

void WellPanel::onAssignToGrid() {
    auto selectedItems = tblWells_->selectedItems();
    if (selectedItems.isEmpty()) return;
    
    int row = selectedItems.first()->row();
    int wellId = tblWells_->item(row, 0)->data(Qt::UserRole).toInt();
    
    auto& gridData = Module::ProjectManager::instance().gridData();
    if (!gridData.isValid()) {
        QMessageBox::warning(this, "No Grid", "Please create a grid first.");
        return;
    }
    
    Module::ProjectManager::instance().assignWellToGrid(wellId);
    
    QMessageBox::information(this, "Well Assigned",
        "Well has been automatically assigned to grid nodes based on its location and depth range.");
    
    emit signalWellsChanged();
}