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
#include <QCheckBox>

namespace {
    // Distinct color sequence for materials
    // Using primary and secondary colors to maximize visual distinction
const QColor distinctColors[] = {
    QColor(0, 0, 255),     QColor(64, 255, 0),    QColor(0, 255, 255),   QColor(255, 0, 0),     QColor(255, 0, 213),
    QColor(85, 0, 255),    QColor(255, 64, 0),    QColor(255, 255, 0),   QColor(0, 128, 255),   QColor(46, 139, 86),
    QColor(183, 0, 31),    QColor(170, 0, 255),   QColor(255, 128, 0),   QColor(102, 51, 51),   QColor(79, 99, 45),
    QColor(80, 117, 94),   QColor(255, 191, 0),   QColor(102, 102, 255), QColor(0, 0, 153),     QColor(221, 204, 255),
    QColor(153, 102, 255), QColor(51, 0, 153),    QColor(212, 127, 255), QColor(102, 0, 153),   QColor(255, 217, 249),
    QColor(255, 102, 230), QColor(153, 0, 128),   QColor(255, 204, 204), QColor(255, 102, 102), QColor(153, 0, 0),
    QColor(255, 140, 102), QColor(153, 38, 0),    QColor(255, 179, 102), QColor(153, 77, 0),    QColor(255, 242, 204),
    QColor(255, 217, 102), QColor(153, 115, 0),   QColor(255, 255, 204), QColor(255, 255, 102), QColor(153, 153, 0),
    QColor(217, 255, 204), QColor(179, 255, 153), QColor(38, 153, 0),    QColor(178, 255, 255), QColor(0, 153, 153),
    QColor(217, 236, 255), QColor(127, 191, 255), QColor(0, 77, 153),    QColor(252, 245, 151), QColor(189, 184, 107),
    QColor(51, 64, 29),    QColor(166, 83, 83),   QColor(64, 32, 32),    QColor(72, 217, 135),  QColor(30, 89, 55),
    QColor(255, 102, 128), QColor(115, 0, 19),    QColor(126, 184, 148), QColor(49, 71, 57)};
    
    
    QColor getDistinctColor(int index) {
        const int numColors = sizeof(distinctColors) / sizeof(distinctColors[0]);
        return distinctColors[index % numColors];
    }
}

MaterialsPanel::MaterialsPanel(std::vector<Model::MaterialDefinition>* materials, QWidget* parent)
    : QWidget(parent), materials_(materials) {
    setupUI();
    updateMaterialsList();
}

void MaterialsPanel::setupUI() {
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(5, 5, 5, 5);

  auto* infoLabel = new QLabel(
      "<b>Material</b><br>"
      "<i>Define geological materials with hydraulic properties.</i>",
      this);
  infoLabel->setWordWrap(true);
  layout->addWidget(infoLabel);

  // Table with compact columns
  tblMaterials_ = new QTableWidget(this);
  tblMaterials_->setColumnCount(5);
  tblMaterials_->setHorizontalHeaderLabels({"Name", "Color", "Homo", "Model", "Cells"});
  tblMaterials_->setSelectionBehavior(QAbstractItemView::SelectRows);
  tblMaterials_->setSelectionMode(QAbstractItemView::SingleSelection);
  tblMaterials_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
  tblMaterials_->horizontalHeader()->setStretchLastSection(false);  // Changed to false
  tblMaterials_->setAlternatingRowColors(true);
  tblMaterials_->verticalHeader()->setVisible(false);

  // Set COMPACT column widths to fit without scrolling
  tblMaterials_->setColumnWidth(0, 60);  // Name (shortened)
  tblMaterials_->setColumnWidth(1, 40);  // Color (narrower)
  tblMaterials_->setColumnWidth(2, 45);  // Homo (abbreviated header, narrower)
  tblMaterials_->setColumnWidth(3, 90);  // Model (shortened)
  tblMaterials_->setColumnWidth(4, 40);  // Cells (narrower)

  // Total width: 70+40+45+95+40 = 290px (fits in 300px panel)

  // Set all columns to fixed size (no resizing)
  for (int i = 0; i < 5; ++i) {
    tblMaterials_->horizontalHeader()->setSectionResizeMode(i, QHeaderView::Fixed);
  }

  tblMaterials_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  tblMaterials_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);  // Disable horizontal scroll
  layout->addWidget(tblMaterials_);
    
    // Button row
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
    connect(tblMaterials_, &QTableWidget::cellClicked,
            this, &MaterialsPanel::onMaterialCellClicked);
    connect(tblMaterials_, &QTableWidget::cellDoubleClicked,
            this, &MaterialsPanel::onMaterialCellDoubleClicked);
    connect(tblMaterials_, &QTableWidget::itemChanged,  // NEW
            this, &MaterialsPanel::onMaterialNameChanged);
    connect(btnAdd_, &QPushButton::clicked, this, &MaterialsPanel::onAddMaterial);
    connect(btnRemove_, &QPushButton::clicked, this, &MaterialsPanel::onRemoveMaterial);
    connect(btnDefine_, &QPushButton::clicked, this, &MaterialsPanel::onDefineMaterial);
}

void MaterialsPanel::updateMaterialsList() {
    tblMaterials_->blockSignals(true);
    tblMaterials_->setRowCount(0);
    
    // DEBUG: Print what's in the materials vector
    qDebug() << "MaterialsPanel::updateMaterialsList() - Materials count:" << materials_->size();
    for (size_t i = 0; i < materials_->size(); ++i) {
        const auto& mat = (*materials_)[i];
        qDebug() << "  Material[" << i << "]: ID=" << mat.id() 
                 << ", Name=" << QString::fromStdString(mat.name())
                 << ", Color=" << mat.color();
    }
    
    // Skip "Not_Used" material (ID 0) - don't add it to the table
    int addedRows = 0;
    for (size_t i = 0; i < materials_->size(); ++i) {
        const auto& mat = (*materials_)[i];
        
        // Skip the "Not_Used" material
        if (mat.id() == 0) {
            qDebug() << "  Skipping Not_Used material (ID 0)";
            continue;
        }
        
        int row = tblMaterials_->rowCount();
        tblMaterials_->insertRow(row);
        tblMaterials_->setRowHeight(row, 24);
        
        qDebug() << "  Adding to table row" << row << ": Material ID" << mat.id() 
                 << "Name:" << QString::fromStdString(mat.name());
        addedRows++;
        
        // CHANGED: Name column - NOW EDITABLE
        auto* itemName = new QTableWidgetItem(QString::fromStdString(mat.name()));
        itemName->setData(Qt::UserRole, mat.id());
        itemName->setFlags(itemName->flags() | Qt::ItemIsEditable);  // Make editable
        tblMaterials_->setItem(row, 0, itemName);
        
        // Color column - show color swatch (keep non-editable, click to change)
        auto* itemColor = new QTableWidgetItem();
        itemColor->setBackground(mat.color());
        itemColor->setText("");  // No text, just color
        itemColor->setFlags(itemColor->flags() & ~Qt::ItemIsEditable);  // Not editable
        tblMaterials_->setItem(row, 1, itemColor);
        
        // Homogeneous column
        QString homogeneousText = mat.isHomogeneous() ? "Yes" : "No";
        auto* itemHomogeneous = new QTableWidgetItem(homogeneousText);
        itemHomogeneous->setTextAlignment(Qt::AlignCenter);
        itemHomogeneous->setFlags(itemHomogeneous->flags() & ~Qt::ItemIsEditable);
        tblMaterials_->setItem(row, 2, itemHomogeneous);
        
        // Constitutive Model column
        QString modelText = QString::fromStdString(
            Model::constitutiveModelToString(mat.constitutiveModel())
        );
        auto* itemModel = new QTableWidgetItem(modelText);
        itemModel->setFlags(itemModel->flags() & ~Qt::ItemIsEditable);
        tblMaterials_->setItem(row, 3, itemModel);
        
        // Assigned cells
        int cellCount = Module::ProjectManager::instance().materialData().countCellsWithMaterial(mat.id());
        auto* itemCells = new QTableWidgetItem(QString::number(cellCount));
        itemCells->setTextAlignment(Qt::AlignCenter);
        itemCells->setFlags(itemCells->flags() & ~Qt::ItemIsEditable);
        tblMaterials_->setItem(row, 4, itemCells);
        
        // Gray out unused materials
        if (cellCount == 0) {
            for (int col = 0; col < 5; ++col) {
                if (col != 1) {  // Don't gray out color column
                    tblMaterials_->item(row, col)->setForeground(QColor(150, 150, 150));
                }
            }
        }
    }
    
    tblMaterials_->blockSignals(false);
}

void MaterialsPanel::onMaterialCellClicked(int row, int col) {
    if (col == 1) {  // Color column clicked
        // Get current material
        int materialId = tblMaterials_->item(row, 0)->data(Qt::UserRole).toInt();
        Model::MaterialDefinition* mat = nullptr;
        for (auto& m : *materials_) {
            if (m.id() == materialId) {
                mat = &m;
                break;
            }
        }
        
        if (!mat) return;
        
        // Show color picker
        QColor newColor = QColorDialog::getColor(mat->color(), this, 
            QString("Choose color for %1").arg(QString::fromStdString(mat->name())));
        
        if (newColor.isValid()) {
            mat->setColor(newColor);
            tblMaterials_->item(row, 1)->setBackground(newColor);
            emit signalMaterialsModified();
        }
    }
}

void MaterialsPanel::onMaterialCellDoubleClicked(int row, [[maybe_unused]] int column) {
    if (row >= 0) {
        // Double-click on any column opens Edit dialog
        onDefineMaterial();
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
            if (mat.id() == selectedMaterialId_) {
                emit signalMaterialSelected(mat.id(), mat.Kx(), mat.Ky(), mat.Kz(), mat.specificStorage());
                break;
            }
        }
    } else {
        selectedMaterialId_ = -1;
    }
}

void MaterialsPanel::onAddMaterial() {
    bool ok;
    
    // Count actual user-defined materials (skip "Not_Used" with ID 0)
    int userMaterialCount = 0;
    for (const auto& mat : *materials_) {
        if (mat.id() != 0) {
            userMaterialCount++;
        }
    }
    
    QString name = QInputDialog::getText(this, "Add Material",
        "Enter material name:", QLineEdit::Normal, 
        QString("Material%1").arg(userMaterialCount + 1), &ok);
    
    if (ok && !name.trimmed().isEmpty()) {
        int nextId = 1;
        for (const auto& mat : *materials_) {
            if (mat.id() >= nextId) {
                nextId = mat.id() + 1;
            }
        }
        
        Model::MaterialDefinition newMat(nextId, name.trimmed().toStdString());
        
        // Use distinct color sequence
        newMat.setColor(getDistinctColor(userMaterialCount));
        
        // Set default properties
        newMat.setKx(1.0e-5);
        newMat.setKy(1.0e-5);
        newMat.setKz(1.0e-6);
        newMat.setSpecificStorage(1.0e-5);
        newMat.setPorosity(0.3);
        newMat.setHomogeneous(true);
        newMat.setConstitutiveModel(Model::ConstitutiveModel::VanGenuchten);
        
        materials_->push_back(newMat);
        updateMaterialsList();
        
        // Select the newly added material
        for (int i = 0; i < tblMaterials_->rowCount(); ++i) {
            if (tblMaterials_->item(i, 0)->data(Qt::UserRole).toInt() == nextId) {
                tblMaterials_->selectRow(i);
                break;
            }
        }
        
        emit signalMaterialsModified();
    }
}

void MaterialsPanel::onRemoveMaterial() {
    if (selectedMaterialId_ < 0 || selectedMaterialId_ == 0) return;
    
    // Check if material is being used
    int row = tblMaterials_->currentRow();
    int usageCount = tblMaterials_->item(row, 4)->text().toInt();
    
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
                           [this](const Model::MaterialDefinition& m) { return m.id() == selectedMaterialId_; }),
            materials_->end()
        );
        
        updateMaterialsList();
        emit signalMaterialsModified();
    }
}

void MaterialsPanel::onDefineMaterial() {
    int row = tblMaterials_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "No Selection", 
            "Please select a material first.");
        return;
    }
    
    // Get the material pointer
    int materialId = tblMaterials_->item(row, 0)->data(Qt::UserRole).toInt();
    
    Model::MaterialDefinition* mat = nullptr;
    for (auto& m : *materials_) {
        if (m.id() == materialId) {
            mat = &m;
            break;
        }
    }
    
    if (!mat) return;
    
    // Open the Define dialog
    MaterialPropertiesDialog dialog(*mat, false, this);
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
        
        tblMaterials_->item(row, 4)->setText(QString::number(cellCount));
        
        // Highlight unused materials (gray them out)
        if (cellCount == 0) {
            for (int col = 0; col < 5; ++col) {
                if (col != 1) {  // Don't gray out color column
                    tblMaterials_->item(row, col)->setForeground(QColor(150, 150, 150));
                }
            }
        } else {
            for (int col = 0; col < 5; ++col) {
                tblMaterials_->item(row, col)->setForeground(Qt::black);
            }
        }
    }
}

void MaterialsPanel::onMaterialNameChanged(QTableWidgetItem* item) {
    // Only process name column changes
    if (!item || item->column() != 0) {
        return;
    }
    
    QString newName = item->text().trimmed();
    if (newName.isEmpty()) {
        QMessageBox::warning(this, "Invalid Name", "Material name cannot be empty.");
        // Restore original name
        int materialId = item->data(Qt::UserRole).toInt();
        for (auto& mat : *materials_) {
            if (mat.id() == materialId) {
                item->setText(QString::fromStdString(mat.name()));
                break;
            }
        }
        return;
    }
    
    // Update the material name
    int materialId = item->data(Qt::UserRole).toInt();
    for (auto& mat : *materials_) {
        if (mat.id() == materialId) {
            mat.setName(newName.toStdString());
            emit signalMaterialsModified();
            qDebug() << "Material" << materialId << "renamed to:" << newName;
            break;
        }
    }
}
