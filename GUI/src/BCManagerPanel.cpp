#include "BCManagerPanel.h"
#include "BoundaryConditionDialog.h"
#include "ProjectManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>

BCManagerPanel::BCManagerPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    refreshBCList();
}

void BCManagerPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(5);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    auto* group = new QGroupBox("Boundary Conditions", this);
    auto* groupLayout = new QVBoxLayout(group);
    groupLayout->setSpacing(5);

    // BC table - shows Name and Type
    bcTable_ = new QTableWidget(0, 2, this);
    bcTable_->setHorizontalHeaderLabels({"Name", "Type"});
    bcTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    bcTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    bcTable_->verticalHeader()->setVisible(false);
    bcTable_->verticalHeader()->setDefaultSectionSize(18);
    
    bcTable_->setColumnWidth(0, 130);  // Name
    bcTable_->setColumnWidth(1, 80);   // Type
    
    bcTable_->horizontalHeader()->setStretchLastSection(false);
    bcTable_->setMaximumHeight(120);
    bcTable_->setStyleSheet("QTableWidget { font-size: 8pt; }");
    
    groupLayout->addWidget(bcTable_);

    // Button row
    auto* buttonLayout = new QHBoxLayout();
    
    btnAdd_ = new QPushButton("Add", this);
    btnAdd_->setMinimumWidth(60);
    btnAdd_->setToolTip("Add a new boundary condition");
    
    btnRemove_ = new QPushButton("Remove", this);
    btnRemove_->setMinimumWidth(60);
    btnRemove_->setEnabled(false);
    btnRemove_->setToolTip("Remove selected boundary condition");
    
    btnEdit_ = new QPushButton("Edit", this);
    btnEdit_->setMinimumWidth(60);
    btnEdit_->setEnabled(false);
    btnEdit_->setToolTip("Edit boundary condition definition");
    
    buttonLayout->addWidget(btnAdd_);
    buttonLayout->addWidget(btnRemove_);
    buttonLayout->addWidget(btnEdit_);
    buttonLayout->addStretch();
    
    groupLayout->addLayout(buttonLayout);
    mainLayout->addWidget(group);
    mainLayout->addStretch();

    // Connect signals
    connect(bcTable_, &QTableWidget::itemSelectionChanged, 
            this, &BCManagerPanel::onBCSelectionChanged);
    connect(bcTable_, &QTableWidget::itemChanged,
            this, &BCManagerPanel::onBCItemChanged);
    connect(bcTable_, &QTableWidget::cellDoubleClicked,
            this, &BCManagerPanel::onBCCellDoubleClicked);
    connect(btnAdd_, &QPushButton::clicked, this, &BCManagerPanel::onAddBC);
    connect(btnRemove_, &QPushButton::clicked, this, &BCManagerPanel::onRemoveBC);
    connect(btnEdit_, &QPushButton::clicked, this, &BCManagerPanel::onEditBC);
}

void BCManagerPanel::refreshBCList() {
    bcTable_->blockSignals(true);
    bcTable_->setRowCount(0);
    
    auto& bcData = Module::ProjectManager::instance().bcData();
    const auto& allBCs = bcData.getAllBCDefinitions();
    
    for (const auto& bc : allBCs) {
        int row = bcTable_->rowCount();
        bcTable_->insertRow(row);
        bcTable_->setRowHeight(row, 18);
        
        // Name - EDITABLE
        auto* itemName = new QTableWidgetItem(QString::fromStdString(bc.name));
        itemName->setData(Qt::UserRole, bc.id);
        bcTable_->setItem(row, 0, itemName);
        
        // Type - NOT editable
        QString typeStr = bc.isFlux ? "Flux" : "Head";
        auto* itemType = new QTableWidgetItem(typeStr);
        itemType->setFlags(itemType->flags() & ~Qt::ItemIsEditable);
        itemType->setTextAlignment(Qt::AlignCenter);
        bcTable_->setItem(row, 1, itemType);
    }
    
    bcTable_->blockSignals(false);
}

void BCManagerPanel::onBCSelectionChanged() {
    bool hasSelection = !bcTable_->selectedItems().isEmpty();
    btnRemove_->setEnabled(hasSelection);
    btnEdit_->setEnabled(hasSelection);
}

void BCManagerPanel::onBCItemChanged(QTableWidgetItem* item) {
    if (!item || item->column() != 0) return;  // Only handle name changes
    
    int bcId = item->data(Qt::UserRole).toInt();
    QString newName = item->text().trimmed();
    
    if (newName.isEmpty()) {
        QMessageBox::warning(this, "Invalid Name", "BC name cannot be empty.");
        refreshBCList();
        return;
    }
    
    auto& bcData = Module::ProjectManager::instance().bcData();
    auto* bc = bcData.getBCDefinition(bcId);
    
    if (bc) {
        Model::BoundaryConditionDefinition updatedBC = *bc;
        updatedBC.name = newName.toStdString();
        bcData.updateBCDefinition(bcId, updatedBC);
        emit signalBCModified();
    } else {
        refreshBCList();
    }
}

void BCManagerPanel::onBCCellDoubleClicked(int /*row*/, int /*column*/) {
    onEditBC();
}

void BCManagerPanel::onAddBC() {
    // Default name is "BC 1", "BC 2", etc.
    QString defaultName = QString("BC %1").arg(bcTable_->rowCount() + 1);
    
    bool ok;
    QString name = QInputDialog::getText(this, "Add Boundary Condition",
        "Enter BC name:", QLineEdit::Normal, defaultName, &ok);
    
    if (ok && !name.trimmed().isEmpty()) {
        Model::BoundaryConditionDefinition newBC;
        newBC.name = name.trimmed().toStdString();
        newBC.isFlux = false;  // Default to Head BC
        newBC.active = true;
        newBC.waterValues[0.0] = 0.0;  // Add default time-value pair
        
        auto& bcData = Module::ProjectManager::instance().bcData();
        int newId = bcData.addBCDefinition(newBC);
        
        if (newId >= 0) {
            refreshBCList();
            
            // Select the newly added BC
            for (int i = 0; i < bcTable_->rowCount(); ++i) {
                if (bcTable_->item(i, 0)->data(Qt::UserRole).toInt() == newId) {
                    bcTable_->selectRow(i);
                    break;
                }
            }
            
            emit signalBCModified();
        }
    }
}

void BCManagerPanel::onRemoveBC() {
    int row = bcTable_->currentRow();
    if (row < 0) return;
    
    int bcId = bcTable_->item(row, 0)->data(Qt::UserRole).toInt();
    QString bcName = bcTable_->item(row, 0)->text();
    
    QMessageBox::StandardButton reply = QMessageBox::question(this, 
        "Remove Boundary Condition",
        QString("Are you sure you want to remove BC '%1'?").arg(bcName),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        auto& bcData = Module::ProjectManager::instance().bcData();
        bcData.removeBCDefinition(bcId);
        refreshBCList();
        emit signalBCModified();
    }
}

void BCManagerPanel::onEditBC() {
    int row = bcTable_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "No Selection", 
            "Please select a boundary condition first.");
        return;
    }
    
    int bcId = bcTable_->item(row, 0)->data(Qt::UserRole).toInt();
    
    auto& bcData = Module::ProjectManager::instance().bcData();
    auto* bc = bcData.getBCDefinition(bcId);
    
    if (!bc) return;
    
    // Open the Edit dialog
    BoundaryConditionDialog dialog(bc, this);
    if (dialog.exec() == QDialog::Accepted) {
        refreshBCList();
        
        // Re-select the BC
        for (int i = 0; i < bcTable_->rowCount(); ++i) {
            if (bcTable_->item(i, 0)->data(Qt::UserRole).toInt() == bcId) {
                bcTable_->selectRow(i);
                break;
            }
        }
        
        emit signalBCModified();
    }
}
