# Migration Guide: Refactoring to Three-Layer Architecture

## Overview

This guide explains how to refactor existing code to use the new three-layer architecture.

## Quick Reference

### Before (Old Pattern)
```cpp
// Direct data manipulation in UI
class MaterialsPanel {
    std::vector<MaterialDef> materials_;  // ? Data in UI
    
    void onAssign() {
        materials_[cellId] = materialId;  // ? Direct modification
        updateView();  // ? Manual update
    }
};
```

### After (Three-Layer Pattern)
```cpp
// UI talks to business layer only
class MaterialsPanel {
    void onAssign() {
        // ? Call business layer
        bool success = BusinessLogic::ProjectManager::instance()
            .assignMaterialToCells(cellIds, materialId);
        
        if (!success) {
            showError("Failed to assign material");
        }
        // ? View updates automatically via observer
    }
    
    void onDataChanged() {
        // ? Observer callback - read from business layer
        const auto& data = BusinessLogic::ProjectManager::instance().materialData();
        updateView(data);
    }
};
```

## Step-by-Step Migration

### Step 1: Identify Current Data Storage

Find where data is currently stored in your code:

```cpp
// Example locations to check:
- MainWindow::materialDefs_
- VTKView::grid_
- BCManagerPanel::boundaries_
- etc.
```

### Step 2: Move Data to Data Layer

The data layer is already created. **Do not add new data members** to UI classes.

### Step 3: Replace Direct Data Access

**Old Code (MainWindow.cpp)**:
```cpp
void MainWindow::onNewGrid() {
    // ? Old way - direct data manipulation
    grid_ = GridBuilder::buildHexGrid(nx, ny, nz, dx, dy, dz);
    materialDefs_.clear();
    vtkView_->setGrid(grid_);
}
```

**New Code (MainWindow.cpp)**:
```cpp
void MainWindow::onNewGrid() {
    // ? New way - through business layer
    bool success = BusinessLogic::ProjectManager::instance()
        .createNewGrid(nx, ny, nz, dx, dy, dz);
    
    if (!success) {
        QMessageBox::warning(this, "Error", "Failed to create grid");
    }
    // View updates automatically through observer pattern
}
```

### Step 4: Register as Observer

In your UI class constructor or initialization:

```cpp
// MainWindow.cpp - in constructor or createLayout()
void MainWindow::createLayout() {
    // ... existing code ...
    
    // Register for data change notifications
    auto& pm = BusinessLogic::ProjectManager::instance();
    
    pm.registerGridChangeObserver([this]() {
        onGridDataChanged();
    });
    
    pm.registerMaterialChangeObserver([this]() {
        onMaterialDataChanged();
    });
    
    pm.registerBCChangeObserver([this]() {
        onBCDataChanged();
    });
}

// Add observer callback methods
void MainWindow::onGridDataChanged() {
    const auto& gridData = BusinessLogic::ProjectManager::instance().gridData();
    vtkView_->updateGrid(gridData.grid());
    statusBar()->showMessage(QString("Grid: %1 cells").arg(gridData.totalCells()));
}

void MainWindow::onMaterialDataChanged() {
    const auto& materialData = BusinessLogic::ProjectManager::instance().materialData();
    materialsPanel_->updateMaterials(materialData.getAllMaterials());
    legendPanel_->setMaterials(materialData.getAllMaterials());
}

void MainWindow::onBCDataChanged() {
    const auto& bcData = BusinessLogic::ProjectManager::instance().bcData();
    bcPanel_->updateBoundaryConditions(bcData.getAllFaceBCs(), bcData.getAllNodeBCs());
}
```

### Step 5: Update Material Assignment

**Old Code (MaterialsPanel.cpp)**:
```cpp
void MaterialsPanel::onAssignMaterial() {
    // ? Old - direct VTK manipulation
    for (long cellId : selectedCells) {
        vtkIntArray* array = ...;
        array->SetValue(cellId, materialId);
    }
    emit signalAssignMaterial(selectedCells, materialId);
}
```

**New Code (MaterialsPanel.cpp)**:
```cpp
void MaterialsPanel::onAssignMaterial() {
    // ? New - through business layer
    std::vector<long> cellIds = getSelectedCells();
    int materialId = getCurrentMaterialId();
    
    bool success = BusinessLogic::ProjectManager::instance()
        .assignMaterialToCells(cellIds, materialId);
    
    if (success) {
        clearSelection();
        statusBar()->showMessage("Material assigned successfully");
    } else {
        QMessageBox::warning(this, "Error", "Failed to assign material");
    }
}

// Observer callback
void MaterialsPanel::onMaterialDataChanged() {
    // Update UI to reflect current data
    const auto& data = BusinessLogic::ProjectManager::instance().materialData();
    updateMaterialList(data.getAllMaterials());
}
```

### Step 6: Update VTKView

**Old Code (VTKView.cpp)**:
```cpp
void VTKView::buildGrid(int nx, int ny, int nz, double dx, double dy, double dz) {
    // ? Old - VTKView creates and owns data
    grid_ = GridBuilder::buildHexGrid(nx, ny, nz, dx, dy, dz);
    mapper_->SetInputData(grid_);
    // ...
}
```

**New Code (VTKView.cpp)**:
```cpp
// VTKView should ONLY handle visualization
void VTKView::onGridDataChanged() {
    // ? New - VTKView reads data from business layer
    const auto& gridData = BusinessLogic::ProjectManager::instance().gridData();
    
    if (gridData.isValid()) {
        mapper_->SetInputData(gridData.grid());
        resetCamera();
        renderWindow()->Render();
    }
}

// Remove data storage members from VTKView.h:
// ? Remove: vtkSmartPointer<vtkUnstructuredGrid> grid_;
// ? VTKView only stores visualization objects (mapper, actor, renderer)
```

## Common Patterns

### Pattern 1: Create/Update/Delete Operations

```cpp
// CREATE
bool success = ProjectManager::instance().createNewGrid(...);

// UPDATE (through assignment)
bool success = ProjectManager::instance().assignMaterialToCells(...);

// DELETE (through clear)
ProjectManager::instance().newProject();  // Clears all data
```

### Pattern 2: Reading Data

```cpp
// Always read through const references
const DataLayer::GridData& gridData = ProjectManager::instance().gridData();
const DataLayer::MaterialData& matData = ProjectManager::instance().materialData();

// Access specific items
const MaterialDefinition* mat = matData.getMaterial(materialId);
if (mat) {
    double kx = mat->Kx;
    // ...
}
```

### Pattern 3: Validation

```cpp
// UI-level validation (quick checks)
if (materialName.empty()) {
    QMessageBox::warning(this, "Error", "Material name cannot be empty");
    return;
}

// Business-level validation: blocking reasons stop the run
const auto eligibility = Module::assessSimulationInput(ProjectManager::instance());
if (!eligibility.canRun()) {
    QMessageBox::critical(this, "Cannot Run", eligibility.blocking.join("

"));
    return;
}
```

## Checklist for Each UI Class

For each panel/dialog, verify:

- [ ] No data members storing application data (grid, materials, BCs)
- [ ] All data access goes through `ProjectManager::instance()`
- [ ] Registered as observer for relevant data changes
- [ ] Observer callbacks read from business layer and update UI
- [ ] All modifications call business layer methods
- [ ] Error handling for failed business layer calls
- [ ] No direct VTK data manipulation (unless visualization-only)

## Example: Complete Refactoring of MaterialsPanel

**Before**:
```cpp
// MaterialsPanel.h
class MaterialsPanel : public QWidget {
    Q_OBJECT
private:
    std::vector<MaterialDef>* materialDefs_;  // ? Pointer to shared data
    QListWidget* materialList_;
    
signals:
    void signalAssignMaterial(std::vector<long> cellIds, int matId);
};

// MaterialsPanel.cpp
MaterialsPanel::MaterialsPanel(std::vector<MaterialDef>* materials, QWidget* parent)
    : QWidget(parent), materialDefs_(materials) {  // ? Takes pointer
    // ...
}

void MaterialsPanel::onAddMaterial() {
    MaterialDef newMat;
    // ... get properties from UI ...
    materialDefs_->push_back(newMat);  // ? Direct modification
    updateList();
}
```

**After**:
```cpp
// MaterialsPanel.h
class MaterialsPanel : public QWidget {
    Q_OBJECT
public:
    MaterialsPanel(QWidget* parent = nullptr);
    
private slots:
    void onAddMaterial();
    void onAssignMaterial();
    void onMaterialDataChanged();  // ? Observer callback
    
private:
    QListWidget* materialList_;
    // ? NO data members for materials
};

// MaterialsPanel.cpp
MaterialsPanel::MaterialsPanel(QWidget* parent)
    : QWidget(parent) {
    setupUi();
    
    // ? Register as observer
    BusinessLogic::ProjectManager::instance()
        .registerMaterialChangeObserver([this]() {
            onMaterialDataChanged();
        });
    
    // Initial update
    onMaterialDataChanged();
}

void MaterialsPanel::onAddMaterial() {
    // Get properties from UI
    DataLayer::MaterialDefinition newMat;
    newMat.name = nameEdit->text().toStdString();
    newMat.Kx = kxSpin->value();
    // ... etc ...
    
    // ? Add through business layer
    auto& matData = const_cast<DataLayer::MaterialData&>(
        BusinessLogic::ProjectManager::instance().materialData());
    matData.addMaterial(newMat);
    
    // ? Notify (should be done by ProjectManager)
    // For now, trigger update manually
    onMaterialDataChanged();
}

void MaterialsPanel::onAssignMaterial() {
    // ? Call business layer
    std::vector<long> cells = getSelectedCells();
    int materialId = getCurrentMaterialId();
    
    bool success = BusinessLogic::ProjectManager::instance()
        .assignMaterialToCells(cells, materialId);
    
    if (!success) {
        QMessageBox::warning(this, "Error", "Failed to assign material");
    }
}

void MaterialsPanel::onMaterialDataChanged() {
    // ? Observer callback - read and update UI
    const auto& data = BusinessLogic::ProjectManager::instance().materialData();
    
    materialList_->clear();
    for (const auto& mat : data.getAllMaterials()) {
        auto* item = new QListWidgetItem(QString::fromStdString(mat.name));
        item->setData(Qt::UserRole, mat.id);
        item->setBackground(mat.color);
        materialList_->addItem(item);
    }
}
```

## Testing the Migration

### Unit Tests (Data Layer)
```cpp
TEST(MaterialDataTest, AddAndRetrieve) {
    DataLayer::MaterialData data;
    DataLayer::MaterialDefinition mat;
    mat.name = "Test Material";
    mat.Kx = 1.5;
    
    data.addMaterial(mat);
    EXPECT_EQ(data.getMaterialCount(), 2);  // Including default
}
```

### Integration Tests (Business Logic)
```cpp
TEST(ProjectManagerTest, CreateGrid) {
    auto& pm = BusinessLogic::ProjectManager::instance();
    pm.newProject();
    
    EXPECT_TRUE(pm.createNewGrid(10, 10, 5, 1.0, 1.0, 1.0));
    EXPECT_EQ(pm.gridData().totalCells(), 500);
}
```

## Troubleshooting

### Issue: UI doesn't update after data change
**Solution**: Make sure you registered as observer and the business layer calls notify methods.

### Issue: Dangling pointers or crashes
**Solution**: Don't store pointers to data. Always access through `ProjectManager::instance()`.

### Issue: Circular dependencies
**Solution**: Presentation layer depends on Business Logic, Business Logic depends on Data Layer. Never reverse.

## Next Steps

1. Start with MainWindow - move grid creation
2. Refactor MaterialsPanel - material management
3. Refactor BCManagerPanel - boundary conditions
4. Update VTKView - visualization only
5. Test thoroughly after each refactoring

## Benefits After Migration

? **Testable**: Business logic can be unit tested without UI
? **Maintainable**: Clear separation of concerns
? **Flexible**: Easy to add new UI or replace Qt
? **Reliable**: Observer pattern ensures UI consistency
? **Clean**: No spaghetti code or circular dependencies

---

**Need Help?** See `docs/ARCHITECTURE.md` for detailed architecture documentation.
