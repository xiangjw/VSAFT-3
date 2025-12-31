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
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    
    auto* infoLabel = new QLabel(
        "<b>Boundary Conditions</b><br>"
        "<i>Define and assign boundary conditions.</i>",
        this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Table - DYNAMIC SIZE
    tblBCs_ = new QTableWidget(this);
    tblBCs_->setColumnCount(3);
    tblBCs_->setHorizontalHeaderLabels({"Name", "Type", "Faces/Nodes"});
    tblBCs_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblBCs_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblBCs_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblBCs_->horizontalHeader()->setStretchLastSection(true);
    tblBCs_->setAlternatingRowColors(true);
    tblBCs_->verticalHeader()->setVisible(false);
    tblBCs_->setColumnWidth(0, 70);
    tblBCs_->setColumnWidth(1, 50);
    // REMOVE setMaximumWidth
    tblBCs_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    tblBCs_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    layout->addWidget(tblBCs_);
    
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
    
    layout->addLayout(buttonLayout);
    layout->addStretch();

    // Connect signals
    connect(tblBCs_, &QTableWidget::itemSelectionChanged, 
            this, &BCManagerPanel::onBCSelectionChanged);
    connect(tblBCs_, &QTableWidget::itemChanged,
            this, &BCManagerPanel::onBCItemChanged);
    connect(tblBCs_, &QTableWidget::cellDoubleClicked,
            this, &BCManagerPanel::onBCCellDoubleClicked);
    connect(btnAdd_, &QPushButton::clicked, this, &BCManagerPanel::onAddBC);
    connect(btnRemove_, &QPushButton::clicked, this, &BCManagerPanel::onRemoveBC);
    connect(btnEdit_, &QPushButton::clicked, this, &BCManagerPanel::onEditBC);
}

void BCManagerPanel::refreshBCList() {
    tblBCs_->setRowCount(0);
    
    auto& bcData = Module::ProjectManager::instance().bcData();
    const auto& bcDefs = bcData.getAllBCDefinitions();
    
    for (const auto& bcDef : bcDefs) {
        int row = tblBCs_->rowCount();
        tblBCs_->insertRow(row);
        
        // Name
        tblBCs_->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(bcDef.name)));
        
        // Type - based on isFlux flag
        QString typeStr = bcDef.isFlux ? "Flux" : "Head";
        tblBCs_->setItem(row, 1, new QTableWidgetItem(typeStr));
        
        // Assignments (compact format)
        int faceCount = bcData.getFacesWithBC(bcDef.id).size();
        int nodeCount = bcData.getNodesWithBC(bcDef.id).size();
        QString assignStr;
        if (faceCount > 0 && nodeCount > 0) {
            assignStr = QString("%1F/%2N").arg(faceCount).arg(nodeCount);
        } else if (faceCount > 0) {
            assignStr = QString("%1F").arg(faceCount);
        } else if (nodeCount > 0) {
            assignStr = QString("%1N").arg(nodeCount);
        } else {
            assignStr = "0";
        }
        tblBCs_->setItem(row, 2, new QTableWidgetItem(assignStr));
        
        // Store BC ID
        tblBCs_->item(row, 0)->setData(Qt::UserRole, bcDef.id);
        
        // Color code
        tblBCs_->item(row, 0)->setBackground(bcDef.color);
    }
}

void BCManagerPanel::onBCSelectionChanged() {
    bool hasSelection = !tblBCs_->selectedItems().isEmpty();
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
    QString defaultName = QString("BC %1").arg(tblBCs_->rowCount() + 1);
    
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
            for (int i = 0; i < tblBCs_->rowCount(); ++i) {
                if (tblBCs_->item(i, 0)->data(Qt::UserRole).toInt() == newId) {
                    tblBCs_->selectRow(i);
                    break;
                }
            }
            
            emit signalBCModified();
        }
    }
}

void BCManagerPanel::onRemoveBC() {
    int row = tblBCs_->currentRow();
    if (row < 0) return;
    
    int bcId = tblBCs_->item(row, 0)->data(Qt::UserRole).toInt();
    QString bcName = tblBCs_->item(row, 0)->text();
    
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
    int row = tblBCs_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "No Selection", 
            "Please select a boundary condition first.");
        return;
    }
    
    int bcId = tblBCs_->item(row, 0)->data(Qt::UserRole).toInt();
    
    auto& bcData = Module::ProjectManager::instance().bcData();
    auto* bc = bcData.getBCDefinition(bcId);
    
    if (!bc) return;
    
    // Open the Edit dialog
    BoundaryConditionDialog dialog(bc, this);
    if (dialog.exec() == QDialog::Accepted) {
        refreshBCList();
        
        // Re-select the BC
        for (int i = 0; i < tblBCs_->rowCount(); ++i) {
            if (tblBCs_->item(i, 0)->data(Qt::UserRole).toInt() == bcId) {
                tblBCs_->selectRow(i);
                break;
            }
        }
        
        emit signalBCModified();
    }
}
