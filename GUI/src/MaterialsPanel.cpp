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
#include "ProjectManager.h"

MaterialsPanel::MaterialsPanel(std::vector<MaterialDef>* materials, QWidget* parent)
    : QWidget(parent), materials_(materials) {
    setupUI();
    updateMaterialsList();
}

void MaterialsPanel::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    
    auto* infoLabel = new QLabel(
        "<b>Material Library</b><br>"
        "<i>Define geological materials with hydraulic properties.</i>",
        this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Table - DYNAMIC SIZE
    tblMaterials_ = new QTableWidget(this);
    tblMaterials_->setColumnCount(3);
    tblMaterials_->setHorizontalHeaderLabels({"Name", "K (m/d)", "Cells"});
    tblMaterials_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblMaterials_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblMaterials_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblMaterials_->horizontalHeader()->setStretchLastSection(true);
    tblMaterials_->setAlternatingRowColors(true);
    tblMaterials_->verticalHeader()->setVisible(false);
    tblMaterials_->setColumnWidth(0, 80);
    tblMaterials_->setColumnWidth(1, 60);
    // REMOVE setMaximumWidth
    tblMaterials_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    tblMaterials_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    layout->addWidget(tblMaterials_);
    
    // Button row - Added Define button
    auto* buttonLayout = new QHBoxLayout();
    
    btnAdd_ = new QPushButton("Add", this);
    btnAdd_->setMinimumWidth(60);
    btnAdd_->setToolTip("Add a new material to the model");
    
    btnRemove_ = new QPushButton("Remove", this);
    btnRemove_->setMinimumWidth(60);
    btnRemove_->setEnabled(false);
    btnRemove_->setToolTip("Remove selected material (only if not used by any cells)");
    
    btnDefine_ = new QPushButton("Edit", this);
    btnDefine_->setMinimumWidth(60);
    btnDefine_->setEnabled(false);
    btnDefine_->setToolTip("Edit detailed properties for selected material");
    
    buttonLayout->addWidget(btnAdd_);
    buttonLayout->addWidget(btnRemove_);
    buttonLayout->addWidget(btnDefine_);
    buttonLayout->addStretch();
    
    layout->addLayout(buttonLayout);
    setLayout(layout);

    // Connect signals
    connect(tblMaterials_, &QTableWidget::itemSelectionChanged, 
            this, &MaterialsPanel::onMaterialSelectionChanged);
    connect(tblMaterials_, &QTableWidget::itemChanged,
            this, &MaterialsPanel::onMaterialItemChanged);
    connect(tblMaterials_, &QTableWidget::cellClicked,
            this, &MaterialsPanel::onMaterialCellClicked);
    connect(tblMaterials_, &QTableWidget::cellDoubleClicked,
            this, &MaterialsPanel::onMaterialCellDoubleClicked);
    connect(btnAdd_, &QPushButton::clicked, this, &MaterialsPanel::onAddMaterial);
    connect(btnRemove_, &QPushButton::clicked, this, &MaterialsPanel::onRemoveMaterial);
    connect(btnDefine_, &QPushButton::clicked, this, &MaterialsPanel::onDefineMaterial);
}

void MaterialsPanel::updateMaterialsList() {
    // Block signals while updating to avoid triggering itemChanged
    tblMaterials_->blockSignals(true);
    tblMaterials_->setRowCount(0);
    
    for (size_t i = 0; i < materials_->size(); ++i) {
        const auto& mat = (*materials_)[i];
        
        int row = tblMaterials_->rowCount();
        tblMaterials_->insertRow(row);
        tblMaterials_->setRowHeight(row, 18);
        
        // Name - NOT editable for "Not Used" material
        auto* itemName = new QTableWidgetItem(mat.name);
        itemName->setData(Qt::UserRole, mat.id);
        
        if (mat.id == 0) {
            // "Not Used" material - make name non-editable and italic
            itemName->setFlags(itemName->flags() & ~Qt::ItemIsEditable);
            QFont font = itemName->font();
            font.setItalic(true);
            itemName->setFont(font);
        }
        
        tblMaterials_->setItem(row, 0, itemName);
        
        // K (average of Kx, Ky, Kz) - show "N/A" for "Not Used"
        QString kStr;
        if (mat.id == 0) {
            kStr = "N/A";
        } else {
            double avgK = (mat.Kx + mat.Ky + mat.Kz) / 3.0;
            kStr = QString::number(avgK, 'e', 1);
        }
        tblMaterials_->setItem(row, 1, new QTableWidgetItem(kStr));
        
        // Assigned cells
        int cellCount = Module::ProjectManager::instance().materialData().getCellsWithMaterial(mat.id).size();
        tblMaterials_->setItem(row, 2, new QTableWidgetItem(QString::number(cellCount)));
        
        // Color code
        tblMaterials_->item(row, 0)->setBackground(mat.color);
    }
    
    tblMaterials_->blockSignals(false);
}

void MaterialsPanel::onMaterialCellClicked(int row, int col) {
    if (col == 1) {  // Color column clicked
        // Get current material
        int materialId = tblMaterials_->item(row, 0)->data(Qt::UserRole).toInt();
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
            tblMaterials_->item(row, 1)->setBackground(newColor);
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
    bool hasSelection = !tblMaterials_->selectedItems().isEmpty();
    btnRemove_->setEnabled(hasSelection);
    btnDefine_->setEnabled(hasSelection);
    
    if (hasSelection) {
        int row = tblMaterials_->currentRow();
        selectedMaterialId_ = tblMaterials_->item(row, 0)->data(Qt::UserRole).toInt();
        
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
        // Find next available ID
        // ID 0 is reserved for "Not Used" (not in this list)
        // Start user materials from ID 1
        int nextId = 1;
        for (const auto& mat : *materials_) {
            if (mat.id >= nextId) {
                nextId = mat.id + 1;
            }
        }
        
        MaterialDef newMat;
        newMat.id = nextId;
        newMat.name = name.trimmed();
        newMat.color = QColor::fromHsv((nextId * 60) % 360, 200, 200);
        newMat.Kx = 1.0;
        newMat.Ky = 1.0;
        newMat.Kz = 0.1;
        newMat.Ss = 0.0001;
        newMat.porosity = 0.3;
        
        materials_->push_back(newMat);
        updateMaterialsList();
        
        // Select the newly added material
        tblMaterials_->selectRow(materials_->size() - 1);
        
        emit signalMaterialsModified();
    }
}

void MaterialsPanel::onRemoveMaterial() {
    if (selectedMaterialId_ < 0) return;
    
    // Check if material is being used
    int row = tblMaterials_->currentRow();
    int usageCount = tblMaterials_->item(row, 2)->text().toInt();
    
    if (usageCount > 0) {
        QMessageBox::warning(this, "Cannot Remove",
            QString("This material is used by %1 cell(s).\n"
                    "Please reassign those cells to another material first.").arg(usageCount));
        return;
    }
    
    QMessageBox::StandardButton reply = QMessageBox::question(this, 
        "Remove Material",
        QString("Are you sure you want to remove material '%1'?")
            .arg(tblMaterials_->item(row, 0)->text()),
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
    int row = tblMaterials_->currentRow();
    if (row < 0 || row >= static_cast<int>(materials_->size())) {
        QMessageBox::information(this, "No Selection", 
            "Please select a material first.");
        return;
    }
    
    // Get the material pointer
    int materialId = tblMaterials_->item(row, 0)->data(Qt::UserRole).toInt();
    
    // Don't allow editing "Not Used" material properties (can only change color)
    if (materialId == 0) {
        QMessageBox::information(this, "Special Material", 
            "The 'Not Used' material is reserved for inactive regions.\n"
            "Only the color can be changed (click on the color cell).");
        return;
    }
    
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
        for (int i = 0; i < tblMaterials_->rowCount(); ++i) {
            if (tblMaterials_->item(i, 0)->data(Qt::UserRole).toInt() == materialId) {
                tblMaterials_->selectRow(i);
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
    for (int row = 0; row < tblMaterials_->rowCount(); ++row) {
        int materialId = tblMaterials_->item(row, 0)->data(Qt::UserRole).toInt();
        int cellCount = materialCellCount[materialId];
        
        tblMaterials_->item(row, 2)->setText(QString::number(cellCount));
        
        // Highlight unused materials (gray them out)
        if (cellCount == 0) {
            for (int col = 0; col < 3; ++col) {
                tblMaterials_->item(row, col)->setForeground(QColor(150, 150, 150));
            }
        } else {
            for (int col = 0; col < 3; ++col) {
                tblMaterials_->item(row, col)->setForeground(Qt::black);
            }
        }
    }
}
