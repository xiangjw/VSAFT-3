#include "BCManagerPanel.h"
#include "BoundaryConditionData.h"
#include "ProjectManager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QComboBox>
#include <QTableWidget>
#include <QLineEdit>
#include <QCheckBox>
#include <QLabel>
#include <QGroupBox>
#include <QMessageBox>
#include <QColorDialog>
#include <QHeaderView>
#include <QInputDialog>

BCManagerPanel::BCManagerPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    updateBCList();
}

void BCManagerPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    
    // ========== BC List Section ==========
    auto* listGroup = new QGroupBox("Boundary Conditions", this);
    auto* listLayout = new QVBoxLayout(listGroup);
    
    bcListWidget_ = new QListWidget(this);
    connect(bcListWidget_, &QListWidget::itemSelectionChanged, 
            this, &BCManagerPanel::onBCListSelectionChanged);
    listLayout->addWidget(bcListWidget_);
    
    auto* listButtonLayout = new QHBoxLayout();
    btnAddBC_ = new QPushButton("Add", this);
    btnEditBC_ = new QPushButton("Edit", this);
    btnDeleteBC_ = new QPushButton("Delete", this);
    
    connect(btnAddBC_, &QPushButton::clicked, this, &BCManagerPanel::onAddBC);
    connect(btnEditBC_, &QPushButton::clicked, this, &BCManagerPanel::onEditBC);
    connect(btnDeleteBC_, &QPushButton::clicked, this, &BCManagerPanel::onDeleteBC);
    
    listButtonLayout->addWidget(btnAddBC_);
    listButtonLayout->addWidget(btnEditBC_);
    listButtonLayout->addWidget(btnDeleteBC_);
    listLayout->addLayout(listButtonLayout);
    
    mainLayout->addWidget(listGroup);
    
    // ========== BC Details Section ==========
    auto* detailsGroup = new QGroupBox("BC Properties", this);
    auto* detailsLayout = new QVBoxLayout(detailsGroup);
    
    // Name
    auto* nameLayout = new QHBoxLayout();
    nameLayout->addWidget(new QLabel("Name:", this));
    nameEdit_ = new QLineEdit(this);
    nameLayout->addWidget(nameEdit_);
    detailsLayout->addLayout(nameLayout);
    
    // Water BC Type
    chkIsFlux_ = new QCheckBox("Water: Flux BC (unchecked = Head BC)", this);
    detailsLayout->addWidget(chkIsFlux_);
    
    // Solute BC Type
    chkIsSoluteFlux_ = new QCheckBox("Solute: Flux BC (unchecked = Concentration BC)", this);
    detailsLayout->addWidget(chkIsSoluteFlux_);
    
    // Active
    chkActive_ = new QCheckBox("Active", this);
    chkActive_->setChecked(true);
    detailsLayout->addWidget(chkActive_);
    
    // Color
    auto* colorLayout = new QHBoxLayout();
    colorLayout->addWidget(new QLabel("Color:", this));
    btnColor_ = new QPushButton("Choose Color", this);
    connect(btnColor_, &QPushButton::clicked, this, [this]() {
        QColor color = QColorDialog::getColor(currentColor_, this, "Select BC Color");
        if (color.isValid()) {
            currentColor_ = color;
            btnColor_->setStyleSheet(QString("background-color: %1").arg(color.name()));
        }
    });
    colorLayout->addWidget(btnColor_);
    detailsLayout->addLayout(colorLayout);
    
    // Water Time Values Table
    detailsLayout->addWidget(new QLabel("Water Time Values:", this));
    waterTimeTable_ = new QTableWidget(0, 2, this);
    waterTimeTable_->setHorizontalHeaderLabels({"Time (days)", "Value"});
    waterTimeTable_->horizontalHeader()->setStretchLastSection(true);
    detailsLayout->addWidget(waterTimeTable_);
    
    auto* waterButtonLayout = new QHBoxLayout();
    btnAddWaterTime_ = new QPushButton("Add", this);
    btnRemoveWaterTime_ = new QPushButton("Remove", this);
    connect(btnAddWaterTime_, &QPushButton::clicked, this, &BCManagerPanel::onAddTimeValue);
    connect(btnRemoveWaterTime_, &QPushButton::clicked, this, &BCManagerPanel::onRemoveTimeValue);
    waterButtonLayout->addWidget(btnAddWaterTime_);
    waterButtonLayout->addWidget(btnRemoveWaterTime_);
    detailsLayout->addLayout(waterButtonLayout);
    
    // Solute Time Values Table
    detailsLayout->addWidget(new QLabel("Solute Time Values:", this));
    soluteTimeTable_ = new QTableWidget(0, 2, this);
    soluteTimeTable_->setHorizontalHeaderLabels({"Time (days)", "Value"});
    soluteTimeTable_->horizontalHeader()->setStretchLastSection(true);
    detailsLayout->addWidget(soluteTimeTable_);
    
    auto* soluteButtonLayout = new QHBoxLayout();
    btnAddSoluteTime_ = new QPushButton("Add", this);
    btnRemoveSoluteTime_ = new QPushButton("Remove", this);
    soluteButtonLayout->addWidget(btnAddSoluteTime_);
    soluteButtonLayout->addWidget(btnRemoveSoluteTime_);
    detailsLayout->addLayout(soluteButtonLayout);
    
    // Connect solute time value buttons
    connect(btnAddSoluteTime_, &QPushButton::clicked, this, [this]() {
        bool ok;
        double time = QInputDialog::getDouble(this, "Add Solute Time Value", 
            "Time (days):", 0.0, 0.0, 1e9, 3, &ok);
        
        if (!ok) return;
        
        double value = QInputDialog::getDouble(this, "Add Solute Time Value",
            chkIsSoluteFlux_->isChecked() ? "Solute flux value:" : "Concentration:",
            0.0, 0.0, 1e9, 6, &ok);
        
        if (!ok) return;
        
        int row = soluteTimeTable_->rowCount();
        soluteTimeTable_->insertRow(row);
        soluteTimeTable_->setItem(row, 0, new QTableWidgetItem(QString::number(time)));
        soluteTimeTable_->setItem(row, 1, new QTableWidgetItem(QString::number(value)));
        soluteTimeTable_->sortItems(0, Qt::AscendingOrder);
    });
    
    connect(btnRemoveSoluteTime_, &QPushButton::clicked, this, [this]() {
        int currentRow = soluteTimeTable_->currentRow();
        if (currentRow >= 0) {
            soluteTimeTable_->removeRow(currentRow);
        } else {
            QMessageBox::warning(this, "Error", "Please select a time value to remove");
        }
    });
    
    mainLayout->addWidget(detailsGroup);
    
    // ========== Assignment Section ==========
    auto* assignGroup = new QGroupBox("Assign to Geometry", this);
    auto* assignLayout = new QVBoxLayout(assignGroup);
    
    btnPickFaces_ = new QPushButton("Pick Faces", this);
    btnPickNodes_ = new QPushButton("Pick Nodes", this);
    
    connect(btnPickFaces_, &QPushButton::clicked, this, &BCManagerPanel::signalStartFacePicking);
    connect(btnPickNodes_, &QPushButton::clicked, this, &BCManagerPanel::signalStartNodePicking);
    
    assignLayout->addWidget(btnPickFaces_);
    assignLayout->addWidget(btnPickNodes_);
    
    // Face group selection
    auto* faceGroupLayout = new QHBoxLayout();
    faceGroupCombo_ = new QComboBox(this);
    faceGroupCombo_->addItem("Top Faces", static_cast<int>(FaceGroup::Top));
    faceGroupCombo_->addItem("Bottom Faces", static_cast<int>(FaceGroup::Bottom));
    faceGroupCombo_->addItem("XMin Faces", static_cast<int>(FaceGroup::XMin));
    faceGroupCombo_->addItem("XMax Faces", static_cast<int>(FaceGroup::XMax));
    faceGroupCombo_->addItem("YMin Faces", static_cast<int>(FaceGroup::YMin));
    faceGroupCombo_->addItem("YMax Faces", static_cast<int>(FaceGroup::YMax));
    
    btnSelectFaceGroup_ = new QPushButton("Select", this);
    connect(btnSelectFaceGroup_, &QPushButton::clicked, this, [this]() {
        auto group = static_cast<FaceGroup>(faceGroupCombo_->currentData().toInt());
        emit signalSelectFaceGroup(group);
    });
    
    faceGroupLayout->addWidget(faceGroupCombo_);
    faceGroupLayout->addWidget(btnSelectFaceGroup_);
    assignLayout->addLayout(faceGroupLayout);
    
    btnAssign_ = new QPushButton("Assign to Selected", this);
    btnClearSelection_ = new QPushButton("Clear Selection", this);
    
    connect(btnAssign_, &QPushButton::clicked, this, &BCManagerPanel::onAssignToSelected);
    connect(btnClearSelection_, &QPushButton::clicked, this, &BCManagerPanel::onClearSelection);
    
    assignLayout->addWidget(btnAssign_);
    assignLayout->addWidget(btnClearSelection_);
    
    mainLayout->addWidget(assignGroup);
    
    // Initially disable editing controls
    clearBCDetails();
}

void BCManagerPanel::updateBCList() {
    bcListWidget_->clear();
    
    auto& pm = Module::ProjectManager::instance();
    const auto& bcDefinitions = pm.bcData().getAllBCDefinitions();
    
    for (const auto& bcDef : bcDefinitions) {
        auto* item = new QListWidgetItem(QString::fromStdString(bcDef.name));
        item->setData(Qt::UserRole, bcDef.id);
        item->setForeground(bcDef.color);
        bcListWidget_->addItem(item);
    }
}

void BCManagerPanel::onAddBC() {
    // Create new BC definition
    Model::BoundaryConditionDefinition bcDef;
    bcDef.name = "New BC";
    bcDef.isFlux = false;
    bcDef.isSoluteFlux = false;
    bcDef.waterValues[0.0] = 0.0;
    bcDef.color = QColor(200, 100, 100);
    
    int newId = Module::ProjectManager::instance().addBCDefinition(bcDef);
    
    if (newId >= 0) {
        updateBCList();
        QMessageBox::information(this, "Success", "BC definition added");
    } else {
        QMessageBox::warning(this, "Error", "Failed to add BC definition");
    }
}

void BCManagerPanel::onAssignToSelected() {
    if (currentBCDefinitionId_ < 0) {
        QMessageBox::warning(this, "Error", "Please select a BC definition first");
        return;
    }
    
    auto& pm = Module::ProjectManager::instance();
    
    if (!selectedFaces_.empty()) {
        bool success = pm.assignBCToFaces(currentBCDefinitionId_, selectedFaces_);
        if (success) {
            QMessageBox::information(this, "Success", 
                QString("Assigned BC to %1 faces").arg(selectedFaces_.size()));
        }
    }
    
    if (!selectedNodes_.empty()) {
        bool success = pm.assignBCToNodes(currentBCDefinitionId_, selectedNodes_);
        if (success) {
            QMessageBox::information(this, "Success", 
                QString("Assigned BC to %1 nodes").arg(selectedNodes_.size()));
        }
    }
}

void BCManagerPanel::onFacePicked(long volumeCellId, long surfaceCellId) {
    (void)volumeCellId;
    selectedFaces_.push_back(surfaceCellId);
}

void BCManagerPanel::onNodePicked(long nodeId) {
    selectedNodes_.push_back(nodeId);
}

void BCManagerPanel::onClearSelection() {
    selectedFaces_.clear();
    selectedNodes_.clear();
    QMessageBox::information(this, "Info", "Selection cleared");
}

void BCManagerPanel::onBCListSelectionChanged() {
    auto* item = bcListWidget_->currentItem();
    if (item) {
        currentBCDefinitionId_ = item->data(Qt::UserRole).toInt();
        loadBCForEditing(currentBCDefinitionId_);
    }
}

void BCManagerPanel::loadBCForEditing(int bcDefinitionId) {
    auto& pm = Module::ProjectManager::instance();
    const auto* bcDef = pm.bcData().getBCDefinition(bcDefinitionId);
    
    if (!bcDef) return;
    
    nameEdit_->setText(QString::fromStdString(bcDef->name));
    chkIsFlux_->setChecked(bcDef->isFlux);
    chkIsSoluteFlux_->setChecked(bcDef->isSoluteFlux);
    chkActive_->setChecked(bcDef->active);
    currentColor_ = bcDef->color;
    btnColor_->setStyleSheet(QString("background-color: %1").arg(currentColor_.name()));
    
    // Load water time values
    waterTimeTable_->setRowCount(0);
    for (const auto& [time, value] : bcDef->waterValues) {
        int row = waterTimeTable_->rowCount();
        waterTimeTable_->insertRow(row);
        waterTimeTable_->setItem(row, 0, new QTableWidgetItem(QString::number(time)));
        waterTimeTable_->setItem(row, 1, new QTableWidgetItem(QString::number(value)));
    }
    
    // Load solute time values
    soluteTimeTable_->setRowCount(0);
    for (const auto& [time, value] : bcDef->soluteValues) {
        int row = soluteTimeTable_->rowCount();
        soluteTimeTable_->insertRow(row);
        soluteTimeTable_->setItem(row, 0, new QTableWidgetItem(QString::number(time)));
        soluteTimeTable_->setItem(row, 1, new QTableWidgetItem(QString::number(value)));
    }
}

void BCManagerPanel::onEditBC() {
    auto* item = bcListWidget_->currentItem();
    if (!item) {
        QMessageBox::warning(this, "Error", "Please select a BC definition to edit");
        return;
    }
    
    currentBCDefinitionId_ = item->data(Qt::UserRole).toInt();
    loadBCForEditing(currentBCDefinitionId_);
    
    // Show/enable editing controls
    nameEdit_->setEnabled(true);
    chkIsFlux_->setEnabled(true);
    chkIsSoluteFlux_->setEnabled(true);
    chkActive_->setEnabled(true);
    btnColor_->setEnabled(true);
    waterTimeTable_->setEnabled(true);
    soluteTimeTable_->setEnabled(true);
    btnAddWaterTime_->setEnabled(true);
    btnRemoveWaterTime_->setEnabled(true);
    btnAddSoluteTime_->setEnabled(true);
    btnRemoveSoluteTime_->setEnabled(true);
}

void BCManagerPanel::onDeleteBC() {
    auto* item = bcListWidget_->currentItem();
    if (!item) {
        QMessageBox::warning(this, "Error", "Please select a BC definition to delete");
        return;
    }
    
    int bcDefId = item->data(Qt::UserRole).toInt();
    
    // Don't allow deleting default BC
    if (bcDefId == 0) {
        QMessageBox::warning(this, "Error", "Cannot delete the default BC");
        return;
    }
    
    auto reply = QMessageBox::question(this, "Confirm Delete",
        QString("Are you sure you want to delete BC '%1'?").arg(item->text()),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        bool success = Module::ProjectManager::instance().removeBCDefinition(bcDefId);
        if (success) {
            updateBCList();
            clearBCDetails();
            QMessageBox::information(this, "Success", "BC definition deleted");
        } else {
            QMessageBox::warning(this, "Error", "Failed to delete BC definition");
        }
    }
}

void BCManagerPanel::clearBCDetails() {
    nameEdit_->clear();
    chkIsFlux_->setChecked(false);
    chkIsSoluteFlux_->setChecked(false);
    chkActive_->setChecked(true);
    waterTimeTable_->setRowCount(0);
    soluteTimeTable_->setRowCount(0);
    currentBCDefinitionId_ = -1;
    
    // Disable editing controls
    nameEdit_->setEnabled(false);
    chkIsFlux_->setEnabled(false);
    chkIsSoluteFlux_->setEnabled(false);
    chkActive_->setEnabled(false);
    btnColor_->setEnabled(false);
    waterTimeTable_->setEnabled(false);
    soluteTimeTable_->setEnabled(false);
    btnAddWaterTime_->setEnabled(false);
    btnRemoveWaterTime_->setEnabled(false);
    btnAddSoluteTime_->setEnabled(false);
    btnRemoveSoluteTime_->setEnabled(false);
}

void BCManagerPanel::onAddTimeValue() {
    // This is for adding water time values
    bool ok;
    double time = QInputDialog::getDouble(this, "Add Time Value", 
        "Time (days):", 0.0, 0.0, 1e9, 3, &ok);
    
    if (!ok) return;
    
    double value = QInputDialog::getDouble(this, "Add Time Value",
        chkIsFlux_->isChecked() ? "Flux value:" : "Head value (m):",
        0.0, -1e9, 1e9, 6, &ok);
    
    if (!ok) return;
    
    // Add to table
    int row = waterTimeTable_->rowCount();
    waterTimeTable_->insertRow(row);
    waterTimeTable_->setItem(row, 0, new QTableWidgetItem(QString::number(time)));
    waterTimeTable_->setItem(row, 1, new QTableWidgetItem(QString::number(value)));
    
    // Sort by time
    waterTimeTable_->sortItems(0, Qt::AscendingOrder);
}

void BCManagerPanel::onRemoveTimeValue() {
    // Remove selected water time value
    int currentRow = waterTimeTable_->currentRow();
    if (currentRow >= 0) {
        waterTimeTable_->removeRow(currentRow);
    } else {
        QMessageBox::warning(this, "Error", "Please select a time value to remove");
    }
}

void BCManagerPanel::onUpdateBC() {
    if (currentBCDefinitionId_ < 0) {
        QMessageBox::warning(this, "Error", "No BC selected for editing");
        return;
    }
    
    // Get BC definition from UI
    Model::BoundaryConditionDefinition bcDef = getBCFromUI();
    
    // Validate
    if (!bcDef.isValid()) {
        QMessageBox::warning(this, "Error", 
            QString("Invalid BC: %1").arg(QString::fromStdString(bcDef.validationMessage())));
        return;
    }
    
    // Update via ProjectManager
    bool success = Module::ProjectManager::instance().updateBCDefinition(currentBCDefinitionId_, bcDef);
    
    if (success) {
        updateBCList();
        QMessageBox::information(this, "Success", "BC definition updated");
    } else {
        QMessageBox::warning(this, "Error", "Failed to update BC definition");
    }
}

Model::BoundaryConditionDefinition BCManagerPanel::getBCFromUI() const {
    Model::BoundaryConditionDefinition bcDef;
    
    bcDef.id = currentBCDefinitionId_;
    bcDef.name = nameEdit_->text().toStdString();
    bcDef.isFlux = chkIsFlux_->isChecked();
    bcDef.isSoluteFlux = chkIsSoluteFlux_->isChecked();
    bcDef.active = chkActive_->isChecked();
    bcDef.color = currentColor_;
    
    // Read water time values from table
    bcDef.waterValues.clear();
    for (int row = 0; row < waterTimeTable_->rowCount(); ++row) {
        double time = waterTimeTable_->item(row, 0)->text().toDouble();
        double value = waterTimeTable_->item(row, 1)->text().toDouble();
        bcDef.waterValues[time] = value;
    }
    
    // Read solute time values from table
    bcDef.soluteValues.clear();
    for (int row = 0; row < soluteTimeTable_->rowCount(); ++row) {
        double time = soluteTimeTable_->item(row, 0)->text().toDouble();
        double value = soluteTimeTable_->item(row, 1)->text().toDouble();
        bcDef.soluteValues[time] = value;
    }
    
    return bcDef;
}

void BCManagerPanel::updateTimeValueTable() {
    // This method can be used to refresh time value tables if needed
    // Currently handled by loadBCForEditing
}
