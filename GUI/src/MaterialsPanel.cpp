#include "MaterialsPanel.h"
#include "MaterialPropertiesDialog.h"
#include "ProjectManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QHeaderView>
#include <QColorDialog>
#include <QInputDialog>
#include <QMessageBox>

MaterialsPanel::MaterialsPanel(std::vector<MaterialDef>* materials, QWidget* parent)
    : QWidget(parent), materials_(materials) {
    setupUI();
    updateMaterialsList();
}

void MaterialsPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(5);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    // ========== Materials List Section ==========
    materialsGroup_ = new QGroupBox("Materials", this);
    auto* materialsLayout = new QVBoxLayout(materialsGroup_);

    // Materials table - shows Name, Color, Usage Count
    materialsTable_ = new QTableWidget(0, 3, this);
    materialsTable_->setHorizontalHeaderLabels({"Name", "Color", "Usage"});
    materialsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    materialsTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    materialsTable_->verticalHeader()->setVisible(false);
    materialsTable_->verticalHeader()->setDefaultSectionSize(18);
    
    // Column widths
    materialsTable_->setColumnWidth(0, 110);  // Name - editable
    materialsTable_->setColumnWidth(1, 50);   // Color - clickable
    materialsTable_->setColumnWidth(2, 50);   // Usage count
    
    materialsTable_->horizontalHeader()->setStretchLastSection(false);
    materialsTable_->setMaximumHeight(120);  // More compact
    materialsTable_->setStyleSheet("QTableWidget { font-size: 8pt; }");
    
    materialsLayout->addWidget(materialsTable_);

    // Button row - Added Define button
    auto* buttonLayout = new QHBoxLayout();
    
    btnAdd_ = new QPushButton("Add", this);
    btnAdd_->setMinimumWidth(60);
    btnAdd_->setToolTip("Add a new material to the model");
    
    btnRemove_ = new QPushButton("Remove", this);
    btnRemove_->setMinimumWidth(60);
    btnRemove_->setEnabled(false);
    btnRemove_->setToolTip("Remove selected material (only if not used by any cells)");
    
    btnDefine_ = new QPushButton("Define", this);
    btnDefine_->setMinimumWidth(60);
    btnDefine_->setEnabled(false);
    btnDefine_->setToolTip("Define detailed properties for selected material");
    
    buttonLayout->addWidget(btnAdd_);
    buttonLayout->addWidget(btnRemove_);
    buttonLayout->addWidget(btnDefine_);
    buttonLayout->addStretch();
    
    materialsLayout->addLayout(buttonLayout);
    mainLayout->addWidget(materialsGroup_);

    mainLayout->addStretch();

    // Connect signals
    connect(materialsTable_, &QTableWidget::itemSelectionChanged, 
            this, &MaterialsPanel::onMaterialSelectionChanged);
    connect(materialsTable_, &QTableWidget::itemChanged,
            this, &MaterialsPanel::onMaterialItemChanged);
    connect(materialsTable_, &QTableWidget::cellClicked,
            this, &MaterialsPanel::onMaterialCellClicked);
    connect(materialsTable_, &QTableWidget::cellDoubleClicked,
            this, &MaterialsPanel::onMaterialCellDoubleClicked);
    connect(btnAdd_, &QPushButton::clicked, this, &MaterialsPanel::onAddMaterial);
    connect(btnRemove_, &QPushButton::clicked, this, &MaterialsPanel::onRemoveMaterial);
    connect(btnDefine_, &QPushButton::clicked, this, &MaterialsPanel::onDefineMaterial);
}

void MaterialsPanel::updateMaterialsList() {
    // Block signals while updating to avoid triggering itemChanged
    materialsTable_->blockSignals(true);
    materialsTable_->setRowCount(0);
    
    for (size_t i = 0; i < materials_->size(); ++i) {
        const auto& mat = (*materials_)[i];
        
        int row = materialsTable_->rowCount();
        materialsTable_->insertRow(row);
        materialsTable_->setRowHeight(row, 18);
        
        // Name - EDITABLE (double-click to edit)
        auto* itemName = new QTableWidgetItem(mat.name);
        itemName->setData(Qt::UserRole, mat.id);  // Store ID in user data
        materialsTable_->setItem(row, 0, itemName);
        
        // Color - Show as colored cell (NOT editable, but clickable)
        auto* itemColor = new QTableWidgetItem();
        itemColor->setBackground(mat.color);
        itemColor->setFlags(itemColor->flags() & ~Qt::ItemIsEditable);
        itemColor->setToolTip("Click to change color");
        materialsTable_->setItem(row, 1, itemColor);
        
        // Usage count - NOT editable
        auto* itemCells = new QTableWidgetItem("0");
        itemCells->setTextAlignment(Qt::AlignCenter);
        itemCells->setFlags(itemCells->flags() & ~Qt::ItemIsEditable);
        itemCells->setToolTip("Number of cells using this material");
        materialsTable_->setItem(row, 2, itemCells);
    }
    
    materialsTable_->blockSignals(false);
}

void MaterialsPanel::onMaterialCellClicked(int row, int col) {
    if (col == 1) {  // Color column clicked
        // Get current material
        int materialId = materialsTable_->item(row, 0)->data(Qt::UserRole).toInt();
        MaterialDef* mat = nullptr;
        for (auto& m : *materials_) {
            if (m.id == materialId) {
                mat = &m;
                break;
            }
        }
        
        if (!mat) return;
        
        // Show color picker
        QColor newColor = QColorDialog::getColor(mat->color, this, 
            QString("Choose color for %1").arg(mat->name));
        
        if (newColor.isValid()) {
            mat->color = newColor;
            materialsTable_->item(row, 1)->setBackground(newColor);
            emit signalMaterialsModified();
        }
    }
}

void MaterialsPanel::onMaterialCellDoubleClicked(int row, int column) {
    if (column == 0) {
        // Double-click on name opens Define dialog
        onDefineMaterial();
    } else if (column == 1) {
        // Double-click on color also opens color picker
        onMaterialCellClicked(row, column);
    }
}

void MaterialsPanel::onMaterialItemChanged(QTableWidgetItem* item) {
    if (!item || item->column() != 0) return;  // Only handle name changes
    
    int materialId = item->data(Qt::UserRole).toInt();
    QString newName = item->text().trimmed();
    
    if (newName.isEmpty()) {
        QMessageBox::warning(this, "Invalid Name", "Material name cannot be empty.");
        updateMaterialsList();  // Reset to original
        return;
    }
    
    // Find and update material
    for (auto& mat : *materials_) {
        if (mat.id == materialId) {
            mat.name = newName;
            emit signalMaterialsModified();
            break;
        }
    }
}

void MaterialsPanel::onMaterialSelectionChanged() {
    bool hasSelection = !materialsTable_->selectedItems().isEmpty();
    btnRemove_->setEnabled(hasSelection);
    btnDefine_->setEnabled(hasSelection);
    
    if (hasSelection) {
        int row = materialsTable_->currentRow();
        selectedMaterialId_ = materialsTable_->item(row, 0)->data(Qt::UserRole).toInt();
        
        // Emit signal with material properties
        for (const auto& mat : *materials_) {
            if (mat.id == selectedMaterialId_) {
                emit signalMaterialSelected(mat.id, mat.Kx, mat.Ky, mat.Kz, mat.Ss);
                break;
            }
        }
    } else {
        selectedMaterialId_ = -1;
    }
}

void MaterialsPanel::onAddMaterial() {
    bool ok;
    QString name = QInputDialog::getText(this, "Add Material",
        "Enter material name:", QLineEdit::Normal, 
        QString("Material %1").arg(materials_->size() + 1), &ok);
    
    if (ok && !name.trimmed().isEmpty()) {
        MaterialDef newMat;
        newMat.id = materials_->empty() ? 0 : (*materials_)[materials_->size()-1].id + 1;
        newMat.name = name.trimmed();
        newMat.color = QColor::fromHsv((newMat.id * 60) % 360, 200, 200);
        newMat.Kx = 1.0;
        newMat.Ky = 1.0;
        newMat.Kz = 0.1;
        newMat.Ss = 0.0001;
        
        materials_->push_back(newMat);
        updateMaterialsList();
        
        // Select the newly added material
        materialsTable_->selectRow(materials_->size() - 1);
        
        emit signalMaterialsModified();
    }
}

void MaterialsPanel::onRemoveMaterial() {
    if (selectedMaterialId_ < 0) return;
    
    // Don't allow removing default material
    if (selectedMaterialId_ == 0) {
        QMessageBox::warning(this, "Cannot Remove", 
            "The default material cannot be removed.");
        return;
    }
    
    // Check if material is being used
    int row = materialsTable_->currentRow();
    int usageCount = materialsTable_->item(row, 2)->text().toInt();
    
    if (usageCount > 0) {
        QMessageBox::warning(this, "Cannot Remove",
            QString("This material is used by %1 cell(s).\n"
                    "Please reassign those cells to another material first.").arg(usageCount));
        return;
    }
    
    QMessageBox::StandardButton reply = QMessageBox::question(this, 
        "Remove Material",
        QString("Are you sure you want to remove material '%1'?")
            .arg(materialsTable_->item(row, 0)->text()),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        // Remove from vector
        materials_->erase(
            std::remove_if(materials_->begin(), materials_->end(),
                [this](const MaterialDef& m) { return m.id == selectedMaterialId_; }),
            materials_->end()
        );
        
        updateMaterialsList();
        emit signalMaterialsModified();
    }
}

void MaterialsPanel::onDefineMaterial() {
    int row = materialsTable_->currentRow();
    if (row < 0 || row >= static_cast<int>(materials_->size())) {
        QMessageBox::information(this, "No Selection", 
            "Please select a material first.");
        return;
    }
    
    // Get the material pointer
    int materialId = materialsTable_->item(row, 0)->data(Qt::UserRole).toInt();
    MaterialDef* mat = nullptr;
    for (auto& m : *materials_) {
        if (m.id == materialId) {
            mat = &m;
            break;
        }
    }
    
    if (!mat) return;
    
    // Open the Define dialog
    MaterialPropertiesDialog dialog(mat, this);
    if (dialog.exec() == QDialog::Accepted) {
        // Refresh the table to show any name/color changes
        updateMaterialsList();
        
        // Re-select the material
        for (int i = 0; i < materialsTable_->rowCount(); ++i) {
            if (materialsTable_->item(i, 0)->data(Qt::UserRole).toInt() == materialId) {
                materialsTable_->selectRow(i);
                break;
            }
        }
        
        emit signalMaterialsModified();
    }
}

void MaterialsPanel::updateMaterialUsage(const std::unordered_map<long, int>& cellMaterialMap) {
    // Count cells for each material
    std::unordered_map<int, int> materialCellCount;
    for (const auto& [cellId, materialId] : cellMaterialMap) {
        materialCellCount[materialId]++;
    }
    
    // Update the table
    for (int row = 0; row < materialsTable_->rowCount(); ++row) {
        int materialId = materialsTable_->item(row, 0)->data(Qt::UserRole).toInt();
        int cellCount = materialCellCount[materialId];
        
        materialsTable_->item(row, 2)->setText(QString::number(cellCount));
        
        // Highlight unused materials (gray them out)
        if (cellCount == 0) {
            for (int col = 0; col < 3; ++col) {
                materialsTable_->item(row, col)->setForeground(QColor(150, 150, 150));
            }
        } else {
            for (int col = 0; col < 3; ++col) {
                materialsTable_->item(row, col)->setForeground(Qt::black);
            }
        }
    }
}
