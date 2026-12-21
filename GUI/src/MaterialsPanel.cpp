#include "MaterialsPanel.h"
#include <QGroupBox>
#include "MaterialPropertiesDialog.h"
#include "ProjectManager.h"
#include "ProjectRefreshNotifier.h"
#include "ThemeLoader.h"
#include "Types.h"
#include <QGridLayout>
#include <QVBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QHeaderView>
#include <QColorDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QCheckBox>
#include <QComboBox>
#include <QIcon>

MaterialsPanel::MaterialsPanel(QWidget* parent, ProjectRefreshNotifier* refreshNotifier) : QWidget(parent) {
  // ❌ REMOVED: materials_(materials)
  setupUI();
  updateMaterialsList();
  if (refreshNotifier) {
    connect(refreshNotifier, &ProjectRefreshNotifier::ready, this, &MaterialsPanel::refreshFromProject);
  }
}

void MaterialsPanel::refreshFromProject() {
  auto& project = Module::ProjectManager::instance();
  updateMaterialsList();
  updateMaterialUsage(project.materialData().getAllCellAssignments());
}

void MaterialsPanel::setupUI() {
  auto* outerLayout = new QVBoxLayout(this);
  outerLayout->setContentsMargins(0, 0, 0, 0);
  auto* group = new QGroupBox(tr("Materials"), this);
  outerLayout->addWidget(group);
  auto* layout = new QVBoxLayout(group);
  layout->setSpacing(4);

  tblMaterials_ = new Theme::SidebarTable(group, 1);
  tblMaterials_->setColumnCount(4);
  tblMaterials_->setHorizontalHeaderLabels({"Name", "Color", "Homogeneous", "Cells"});
  tblMaterials_->horizontalHeaderItem(1)->setTextAlignment(Qt::AlignCenter);
  tblMaterials_->horizontalHeaderItem(2)->setTextAlignment(Qt::AlignCenter);
  tblMaterials_->horizontalHeaderItem(3)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
  tblMaterials_->setSelectionBehavior(QAbstractItemView::SelectRows);
  tblMaterials_->setSelectionMode(QAbstractItemView::SingleSelection);
  tblMaterials_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
  tblMaterials_->setAlternatingRowColors(true);
  tblMaterials_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  tblMaterials_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);

  layout->addWidget(tblMaterials_);

  // Button row
  auto* buttonLayout = new QGridLayout();
  buttonLayout->setSpacing(Theme::sidebarFieldSpacing);

  btnAdd_ = new QPushButton("Add", this);
  btnAdd_->setToolTip("Add a new material to the model");

  btnRemove_ = new QPushButton("Delete", this);
  btnRemove_->setEnabled(false);
  btnRemove_->setToolTip("Select a material in the table first");

  btnDefine_ = new QPushButton("Edit", this);
  btnDefine_->setEnabled(false);
  btnDefine_->setToolTip("Select a material in the table first");

  buttonLayout->addWidget(btnAdd_, 0, 0);
  buttonLayout->addWidget(btnDefine_, 0, 1);
  buttonLayout->addWidget(btnRemove_, 0, 2);
  for (int column = 0; column < 3; ++column)
    buttonLayout->setColumnStretch(column, 1);

  layout->addLayout(buttonLayout);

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
  const int keepId = selectedMaterialId();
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

    qDebug() << "  Adding to table row" << row << ": Material ID" << mat.id()
        << "Name:" << QString::fromStdString(mat.name());

    // CHANGED: Name column - NOW EDITABLE
    auto* itemName = new QTableWidgetItem(QString::fromStdString(mat.name()));
    itemName->setData(Qt::UserRole, mat.id());
    itemName->setFlags(itemName->flags() | Qt::ItemIsEditable); // Make editable
    tblMaterials_->setItem(row, 0, itemName);

    // Color column - show color swatch (keep non-editable, click to change)
    auto* itemColor = new QTableWidgetItem();
    itemColor->setIcon(Theme::colorSwatch(ColorUtils::materialDisplayColor(mat.id(), mat.color())));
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
    itemCells->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    itemCells->setFlags(itemCells->flags() & ~Qt::ItemIsEditable);
    tblMaterials_->setItem(row, 3, itemCells);
  }

  // The rebuild cleared the selection with signals blocked: re-apply it if the row survived
  for (int row = 0; row < tblMaterials_->rowCount(); ++row) {
    if (tblMaterials_->item(row, 0)->data(Qt::UserRole).toInt() == keepId) {
      tblMaterials_->selectRow(row);
      break;
    }
  }
  tblMaterials_->blockSignals(false);
  updateButtons();
}

int MaterialsPanel::selectedMaterialId() const {
  const int row = tblMaterials_->currentRow();
  if (row < 0 || !tblMaterials_->item(row, 0) || tblMaterials_->selectedItems().isEmpty())
    return -1;
  return tblMaterials_->item(row, 0)->data(Qt::UserRole).toInt();
}

void MaterialsPanel::updateButtons() const {
  const bool hasSelection = selectedMaterialId() >= 0;
  btnRemove_->setEnabled(hasSelection);
  btnDefine_->setEnabled(hasSelection);
  const QString why = hasSelection ? QString() : tr("Select a material in the table first");
  btnRemove_->setToolTip(hasSelection ? tr("Delete selected material (only if not used by any cells)") : why);
  btnDefine_->setToolTip(hasSelection ? tr("Edit detailed properties for selected material") : why);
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
  updateButtons();

  if (const int id = selectedMaterialId(); id >= 0) {
    auto& materialData = Module::ProjectManager::instance().materialData();
    if (const Model::MaterialDefinition* mat = materialData.getMaterial(id)) {
      emit signalMaterialSelected(mat->id(), mat->Kx(), mat->Ky(), mat->Kz(), mat->specificStorage());
    }
  }
}

void MaterialsPanel::onAddMaterial() {
  bool ok;

  auto& project = Module::ProjectManager::instance();
  const auto& materials = project.materialData().getAllMaterials();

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

    newMat.setColor(ColorUtils::materialColor(userMaterialCount));

    // Set default properties
    newMat.setKx(1.0e-5);
    newMat.setKy(1.0e-5);
    newMat.setKz(1.0e-6);
    newMat.setSpecificStorage(1.0e-5);
    newMat.setPorosity(0.3);
    newMat.setHomogeneous(true);
    newMat.setConstitutiveModel(Model::ConstitutiveModel::VanGenuchten);

    const int assignedId = project.addMaterial(newMat);
    if (assignedId < 0) return;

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
  const int materialId = selectedMaterialId();
  if (materialId <= 0)
    return;

  auto& pm = Module::ProjectManager::instance();
  const int row = tblMaterials_->currentRow();
  const int usageCount = pm.materialCellCount(materialId);

  if (usageCount > 0) {
    QMessageBox::warning(this, "Cannot Delete",
                         QString("This material is used by %1 cell(s).\n"
                             "Please reassign those cells to another material first.")
                         .arg(usageCount));
    return;
  }

  QMessageBox::StandardButton reply = QMessageBox::question(
      this, "Delete Material",
      QString("Are you sure you want to delete material '%1'?").arg(tblMaterials_->item(row, 0)->text()),
      QMessageBox::Yes | QMessageBox::No);

  if (reply == QMessageBox::Yes) {
    pm.removeMaterial(materialId); // undoable; Module enforces the in-use rule
  }
}

void MaterialsPanel::onDefineMaterial() {
  const int materialId = selectedMaterialId();
  if (materialId < 0) {
    QMessageBox::information(this, "No Selection", "Please select a material first.");
    return;
  }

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
    if (!Module::ProjectManager::instance().updateMaterial(materialId, materialCopy)) {
      QMessageBox::warning(this, "Material Not Updated", "The material could not be updated.");
      return;
    }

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
    const QIcon icon = Theme::colorSwatch(ColorUtils::materialDisplayColor(mat.id(), mat.color()));

    // Add material to combo box
    const auto label = mat.id() == 0 ? tr("No material") : QString::fromStdString(mat.name());
    combo->addItem(icon, label, mat.id());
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
  if (item->text() != newName) {
    const QSignalBlocker blocker(tblMaterials_);
    item->setText(newName);
  }
  Module::ProjectManager::instance().updateMaterial(materialId, materialCopy);
}
