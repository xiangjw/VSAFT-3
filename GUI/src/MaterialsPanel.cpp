#include "MaterialsPanel.h"
#include "MaterialPropertiesDialog.h"
#include "ProjectManager.h"
#include "Types.h"  // ✅ ADD THIS - for ColorUtils
#include <QHBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QHeaderView>
#include <QColorDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QCheckBox>
#include <QComboBox>
#include <QIcon>
#include <QPixmap>

MaterialsPanel::MaterialsPanel(QWidget* parent) : QWidget(parent) {
  // ❌ REMOVED: materials_(materials)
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
  tblMaterials_->setColumnCount(4);
  tblMaterials_->setHorizontalHeaderLabels({"Name", "Color", "Homo", "Cells"});
  tblMaterials_->setSelectionBehavior(QAbstractItemView::SelectRows);
  tblMaterials_->setSelectionMode(QAbstractItemView::SingleSelection);
  tblMaterials_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
  tblMaterials_->horizontalHeader()->setStretchLastSection(false); // Changed to false
  tblMaterials_->setAlternatingRowColors(true);
  tblMaterials_->verticalHeader()->setVisible(false);

  // Set COMPACT column widths to fit without scrolling
  tblMaterials_->setColumnWidth(0, 100); // Name (shortened)
  tblMaterials_->setColumnWidth(1, 50); // Color (narrower)
  tblMaterials_->setColumnWidth(2, 50); // Homo (abbreviated header, narrower)
  tblMaterials_->setColumnWidth(3, 50); // Cells (narrower)

  // Total width: 70+40+45+95+40 = 290px (fits in 300px panel)

  // Set all columns to fixed size (no resizing)
  for (int i = 0; i < 4; ++i) {
    tblMaterials_->horizontalHeader()->setSectionResizeMode(i, QHeaderView::Fixed);
  }

  tblMaterials_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  tblMaterials_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); // Disable horizontal scroll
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
  connect(tblMaterials_, &QTableWidget::itemChanged, // NEW
          this, &MaterialsPanel::onMaterialNameChanged);
  connect(btnAdd_, &QPushButton::clicked, this, &MaterialsPanel::onAddMaterial);
  connect(btnRemove_, &QPushButton::clicked, this, &MaterialsPanel::onRemoveMaterial);
  connect(btnDefine_, &QPushButton::clicked, this, &MaterialsPanel::onDefineMaterial);
}

void MaterialsPanel::updateMaterialsList() const {
  tblMaterials_->blockSignals(true);
  tblMaterials_->setRowCount(0);

  // ✅ CHANGED: Get materials from Module instead of direct pointer
  auto& materialData = Module::ProjectManager::instance().materialData();
  const auto& materials = materialData.getAllMaterials();

  qDebug() << "MaterialsPanel::updateMaterialsList() - Materials count:" << materials.size();

  for (size_t i = 0; i < materials.size(); ++i) {
    const auto& mat = materials[i];
    qDebug() << "  Material[" << i << "]: ID=" << mat.id() << ", Name=" << QString::fromStdString(mat.name())
        << ", Color=" << mat.color();
  }

  // Skip "Not_Used" material (ID 0)
  for (const auto& mat : materials) {
    if (mat.id() == 0) {
      qDebug() << "  Skipping Not_Used material (ID 0)";
      continue;
    }

    int row = tblMaterials_->rowCount();
    tblMaterials_->insertRow(row);
    tblMaterials_->setRowHeight(row, 24);

    qDebug() << "  Adding to table row" << row << ": Material ID" << mat.id()
        << "Name:" << QString::fromStdString(mat.name());

    // CHANGED: Name column - NOW EDITABLE
    auto* itemName = new QTableWidgetItem(QString::fromStdString(mat.name()));
    itemName->setData(Qt::UserRole, mat.id());
    itemName->setFlags(itemName->flags() | Qt::ItemIsEditable); // Make editable
    tblMaterials_->setItem(row, 0, itemName);

    // Color column - show color swatch (keep non-editable, click to change)
    auto* itemColor = new QTableWidgetItem();
    itemColor->setBackground(mat.color());
    itemColor->setText(""); // No text, just color
    itemColor->setFlags(itemColor->flags() & ~Qt::ItemIsEditable); // Not editable
    tblMaterials_->setItem(row, 1, itemColor);

    // Homogeneous column
    QString homogeneousText = mat.isHomogeneous() ? "Yes" : "No";
    auto* itemHomogeneous = new QTableWidgetItem(homogeneousText);
    itemHomogeneous->setTextAlignment(Qt::AlignCenter);
    itemHomogeneous->setFlags(itemHomogeneous->flags() & ~Qt::ItemIsEditable);
    tblMaterials_->setItem(row, 2, itemHomogeneous);

    // Assigned cells
    int cellCount = materialData.countCellsWithMaterial(mat.id());
    auto* itemCells = new QTableWidgetItem(QString::number(cellCount));
    itemCells->setTextAlignment(Qt::AlignCenter);
    itemCells->setFlags(itemCells->flags() & ~Qt::ItemIsEditable);
    tblMaterials_->setItem(row, 3, itemCells);

    // Gray out unused materials
    if (cellCount == 0) {
      for (int col = 0; col < 4; ++col) {
        if (col != 1) {
          // Don't gray out color column
          tblMaterials_->item(row, col)->setForeground(QColor(150, 150, 150));
        }
      }
    }
  }

  tblMaterials_->blockSignals(false);
}

void MaterialsPanel::onMaterialCellClicked(int row, int col) {
  if (col == 1) {
    int materialId = tblMaterials_->item(row, 0)->data(Qt::UserRole).toInt();

    // ✅ FIXED: Get const pointer
    const auto& materialData = Module::ProjectManager::instance().materialData();
    const Model::MaterialDefinition* originalMat = materialData.getMaterial(materialId);

    if (!originalMat)
      return;

    QColor newColor = QColorDialog::getColor(
        originalMat->color(), this, QString("Choose color for %1").arg(QString::fromStdString(originalMat->name())));

    if (newColor.isValid()) {
      // ✅ FIXED: Create copy, modify, update
      Model::MaterialDefinition materialCopy = *originalMat;
      materialCopy.setColor(newColor);
      Module::ProjectManager::instance().updateMaterial(materialId, materialCopy);
    }
  }
}


void MaterialsPanel::onMaterialCellDoubleClicked(const int row, [[maybe_unused]] int column) {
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

    // ✅ CHANGED: Get material from Module
    auto& materialData = Module::ProjectManager::instance().materialData();

    if (const Model::MaterialDefinition* mat = materialData.getMaterial(selectedMaterialId_)) {
      emit signalMaterialSelected(mat->id(), mat->Kx(), mat->Ky(), mat->Kz(), mat->specificStorage());
    }
  } else {
    selectedMaterialId_ = -1;
  }
}

void MaterialsPanel::onAddMaterial() {
  bool ok;

  // ✅ CHANGED: Get materials from Module to count them
  auto& materialData = Module::ProjectManager::instance().materialData();
  const auto& materials = materialData.getAllMaterials();

  int userMaterialCount = 0;
  for (const auto& mat : materials) {
    if (mat.id() != 0) {
      userMaterialCount++;
    }
  }

  QString name = QInputDialog::getText(this, "Add Material", "Enter material name:", QLineEdit::Normal,
                                       QString("Material%1").arg(userMaterialCount + 1), &ok);

  if (ok && !name.trimmed().isEmpty()) {
    Model::MaterialDefinition newMat(0, name.trimmed().toStdString());

    newMat.setColor(ColorUtils::getDistinctColor(userMaterialCount));

    // Set default properties
    newMat.setKx(1.0e-5);
    newMat.setKy(1.0e-5);
    newMat.setKz(1.0e-6);
    newMat.setSpecificStorage(1.0e-5);
    newMat.setPorosity(0.3);
    newMat.setHomogeneous(true);
    newMat.setConstitutiveModel(Model::ConstitutiveModel::VanGenuchten);

    // ✅ Use Module API
    int assignedId = materialData.addMaterial(newMat);

    // Select the newly added material
    for (int i = 0; i < tblMaterials_->rowCount(); ++i) {
      if (tblMaterials_->item(i, 0)->data(Qt::UserRole).toInt() == assignedId) {
        tblMaterials_->selectRow(i);
        break;
      }
    }
  }
}

void MaterialsPanel::onRemoveMaterial() {
  if (selectedMaterialId_ < 0 || selectedMaterialId_ == 0)
    return;

  // Check if material is being used
  int row = tblMaterials_->currentRow();
  int usageCount = tblMaterials_->item(row, 3)->text().toInt(); // ✅ CHANGED: Column 3 (Cells)

  if (usageCount > 0) {
    QMessageBox::warning(this, "Cannot Remove",
                         QString("This material is used by %1 cell(s).\n"
                             "Please reassign those cells to another material first.")
                         .arg(usageCount));
    return;
  }

  QMessageBox::StandardButton reply = QMessageBox::question(
      this, "Remove Material",
      QString("Are you sure you want to remove material '%1'?").arg(tblMaterials_->item(row, 0)->text()),
      QMessageBox::Yes | QMessageBox::No);

  if (reply == QMessageBox::Yes) {
    // ✅ NEW: Use Module API instead of direct vector manipulation
    auto& materialData = Module::ProjectManager::instance().materialData();
    materialData.removeMaterial(selectedMaterialId_);
  }
}

void MaterialsPanel::onDefineMaterial() {
  int row = tblMaterials_->currentRow();
  if (row < 0) {
    QMessageBox::information(this, "No Selection", "Please select a material first.");
    return;
  }

  // Get the material ID
  int materialId = tblMaterials_->item(row, 0)->data(Qt::UserRole).toInt();

  // ✅ Get material from Module
  auto& materialData = Module::ProjectManager::instance().materialData();
  const Model::MaterialDefinition* mat = materialData.getMaterial(materialId); // ✅ Get const pointer

  if (!mat)
    return;

  // ✅ CREATE A COPY to pass to the dialog
  Model::MaterialDefinition materialCopy = *mat;

  // Open the Define dialog with the COPY
  MaterialPropertiesDialog dialog(materialCopy, false, this); // ✅ Pass copy
  if (dialog.exec() == QDialog::Accepted) {
    // ✅ Now materialCopy contains the modified values, original is untouched
    Module::ProjectManager::instance().updateMaterial(materialId, materialCopy);

    // Re-select the material
    for (int i = 0; i < tblMaterials_->rowCount(); ++i) {
      if (tblMaterials_->item(i, 0)->data(Qt::UserRole).toInt() == materialId) {
        tblMaterials_->selectRow(i);
        break;
      }
    }
  }
}

void MaterialsPanel::populateAssignCombo(QComboBox* combo) {
  if (!combo) return;

  // Save current selection
  int currentId = combo->currentData().toInt();

  // Clear and repopulate
  combo->clear();

  auto& materialData = Module::ProjectManager::instance().materialData();
  const auto& materials = materialData.getAllMaterials();

  // Add all materials including "Not_Used" (ID 0)
  for (const auto& mat : materials) {
    // Create colored icon for the combo box
    QPixmap pixmap(16, 16);
    pixmap.fill(mat.color());
    QIcon icon(pixmap);

    // Add material to combo box
    combo->addItem(icon, QString::fromStdString(mat.name()), mat.id());
  }

  // Default to Material1 (ID=1) instead of Not_Used
  if (currentId == -1 || combo->findData(currentId) < 1) {
    // No valid previous selection - default to Material1 (ID=1)
    int material1Index = combo->findData(1);
    if (material1Index >= 0) {
      combo->setCurrentIndex(material1Index);
    } else if (combo->count() > 1) {
      combo->setCurrentIndex(1); // Second item (skip Not_Used)
    }
  } else {
    // Restore previous selection
    int index = combo->findData(currentId);
    combo->setCurrentIndex(index);
  }
}

void MaterialsPanel::updateMaterialUsage(const std::unordered_map<long, int>& cellMaterialMap) const {
  // Count cells for each material
  std::unordered_map<int, int> materialCellCount;
  for (const auto& [cellId, materialId] : cellMaterialMap) {
    materialCellCount[materialId]++;
  }

  // Update the table
  for (int row = 0; row < tblMaterials_->rowCount(); ++row) {
    int materialId = tblMaterials_->item(row, 0)->data(Qt::UserRole).toInt();
    int cellCount = materialCellCount[materialId];

    tblMaterials_->item(row, 3)->setText(QString::number(cellCount));

    // Highlight unused materials (gray them out)
    if (cellCount == 0) {
      for (int col = 0; col < 4; ++col) {
        if (col != 1) {
          // Don't gray out color column
          tblMaterials_->item(row, col)->setForeground(QColor(150, 150, 150));
        }
      }
    } else {
      for (int col = 0; col < 4; ++col) {
        tblMaterials_->item(row, col)->setForeground(Qt::black);
      }
    }
  }
}

void MaterialsPanel::onMaterialNameChanged(QTableWidgetItem* item) {
  if (!item || item->column() != 0) {
    return;
  }

  QString newName = item->text().trimmed();
  int materialId = item->data(Qt::UserRole).toInt();

  const auto& materialData = Module::ProjectManager::instance().materialData();
  const Model::MaterialDefinition* originalMat = materialData.getMaterial(materialId);

  if (!originalMat) {
    return;
  }

  if (newName.isEmpty()) {
    QMessageBox::warning(this, "Invalid Name", "Material name cannot be empty.");

    // ✅ FIXED: Restore from const source
    tblMaterials_->blockSignals(true);
    item->setText(QString::fromStdString(originalMat->name()));
    tblMaterials_->blockSignals(false);
    return;
  }

  // ✅ FIXED: Create copy, modify, update
  Model::MaterialDefinition materialCopy = *originalMat;
  materialCopy.setName(newName.toStdString());
  Module::ProjectManager::instance().updateMaterial(materialId, materialCopy);
}