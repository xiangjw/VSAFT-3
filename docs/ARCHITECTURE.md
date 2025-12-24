# Three-Layer Architecture Documentation

## Overview

This project follows a **three-layer architecture** pattern to ensure separation of concerns, maintainability, and testability.

```
???????????????????????????????????????????????????????
?          PRESENTATION LAYER (UI)                     ?
?  MainWindow, Panels, Dialogs, VTKView              ?
?  - User interaction                                  ?
?  - Visualization                                     ?
?  - Input validation                                  ?
???????????????????????????????????????????????????????
                 ? Calls business methods
                 ? Observes data changes
                 ?
???????????????????????????????????????????????????????
?        BUSINESS LOGIC LAYER                          ?
?  ProjectManager, GridManager, MaterialManager       ?
?  - Domain rules                                      ?
?  - Workflow coordination                             ?
?  - Validation logic                                  ?
???????????????????????????????????????????????????????
                 ? Reads/writes data
                 ? Notifies changes
                 ?
???????????????????????????????????????????????????????
?            DATA LAYER                                ?
?  GridData, MaterialData, BoundaryConditionData      ?
?  - Pure data storage                                 ?
?  - No business logic                                 ?
?  - Basic validation only                             ?
???????????????????????????????????????????????????????
```

## Layer Responsibilities

### 1. Data Layer (`src/DataLayer/`, `include/DataLayer/`)

**Purpose**: Pure data storage with no business logic or UI dependencies

**Classes**:
- `GridData`: Stores grid dimensions, spacing, and VTK grid
- `MaterialData`: Stores material definitions and cell assignments
- `BoundaryConditionData`: Stores face and node BCs

**Rules**:
- ? Contains only data structures and getters/setters
- ? Basic validation (e.g., positive values)
- ? No Qt dependencies (except QColor for serialization)
- ? NO business rules
- ? NO UI code
- ? NO file I/O (handled by business layer)

### 2. Business Logic Layer (`src/BusinessLogic/`, `include/BusinessLogic/`)

**Purpose**: Implements domain logic, coordinates workflows, enforces business rules

**Classes**:
- `ProjectManager`: Central coordinator (Singleton)
- `GridManager`: Grid generation and manipulation logic
- `MaterialManager`: Material assignment rules
- `BoundaryConditionManager`: BC validation and conflicts

**Responsibilities**:
- Grid generation algorithms
- Material assignment validation
- BC conflict detection
- Project save/load coordination
- Observer pattern for data changes
- Transaction management

**Rules**:
- ? Depends on Data Layer
- ? Implements domain workflows
- ? Validates complex business rules
- ? Notifies observers of changes
- ? NO direct UI manipulation
- ? NO Qt widgets (QObject for signals is OK)

### 3. Presentation Layer (`src/`, `include/`)

**Purpose**: User interface, visualization, user input

**Classes**:
- `MainWindow`: Main application window
- Panels: `BCManagerPanel`, `MaterialsPanel`, etc.
- `VTKView`: 3D visualization
- `SelectionManager`: User selection handling

**Responsibilities**:
- Display data from business layer
- Capture user input
- Call business layer methods
- Update UI when data changes (Observer pattern)
- Handle user interactions (picking, zooming, etc.)

**Rules**:
- ? Depends on Business Logic Layer
- ? Reads data through business layer
- ? Uses Qt for UI
- ? Registers as observer for data changes
- ? NO direct data modification
- ? NO business logic in UI code

## Data Flow Examples

### Example 1: Creating a New Grid

```cpp
// USER ACTION: User clicks "New Grid" and enters dimensions

// PRESENTATION LAYER (MainWindow.cpp)
void MainWindow::onNewGrid() {
    int nx = 10, ny = 10, nz = 5;
    double dx = 1.0, dy = 1.0, dz = 1.0;
    
    // Call business layer
    bool success = BusinessLogic::ProjectManager::instance()
        .createNewGrid(nx, ny, nz, dx, dy, dz);
    
    if (!success) {
        QMessageBox::warning(this, "Error", "Failed to create grid");
    }
    // UI updates automatically via observer callback
}

// BUSINESS LOGIC LAYER (ProjectManager.cpp)
bool ProjectManager::createNewGrid(int nx, int ny, int nz, 
                                    double dx, double dy, double dz) {
    // Validate business rules
    if (nx * ny * nz > 1000000) {
        return false; // Too large
    }
    
    // Create grid using GridBuilder
    auto grid = GridBuilder::buildHexGrid(nx, ny, nz, dx, dy, dz);
    
    // Update data layer
    gridData_->setDimensions(nx, ny, nz);
    gridData_->setSpacing(dx, dy, dz);
    gridData_->setGrid(grid);
    
    // Notify observers
    notifyGridChanged();
    
    isDirty_ = true;
    return true;
}

// DATA LAYER (GridData.cpp)
void GridData::setGrid(vtkSmartPointer<vtkUnstructuredGrid> grid) {
    grid_ = grid;
    if (grid_) {
        grid_->GetBounds(bounds_);
    }
}

// PRESENTATION LAYER (VTKView.cpp) - Observer callback
void VTKView::onGridDataChanged() {
    const auto& gridData = BusinessLogic::ProjectManager::instance().gridData();
    updateVisualization(gridData.grid());
    resetCamera();
}
```

### Example 2: Assigning Material to Cells

```cpp
// PRESENTATION LAYER (MaterialsPanel.cpp)
void MaterialsPanel::onAssignClicked() {
    int materialId = selectedMaterialId_;
    std::vector<long> cellIds = getSelectedCells();
    
    bool success = BusinessLogic::ProjectManager::instance()
        .assignMaterialToCells(cellIds, materialId);
    
    if (success) {
        clearSelection();
    }
}

// BUSINESS LOGIC LAYER (ProjectManager.cpp)
bool ProjectManager::assignMaterialToCells(
    const std::vector<long>& cellIds, int materialId) {
    
    // Validate material exists
    if (!materialData_->getMaterial(materialId)) {
        return false;
    }
    
    // Validate cell IDs
    int totalCells = gridData_->totalCells();
    for (long cellId : cellIds) {
        if (cellId < 0 || cellId >= totalCells) {
            return false;
        }
    }
    
    // Assign in data layer
    materialData_->assignMaterialToCells(cellIds, materialId);
    
    // Notify observers
    notifyMaterialChanged();
    
    isDirty_ = true;
    return true;
}
```

## Benefits of This Architecture

### 1. **Testability**
- Data layer can be unit tested without UI
- Business logic can be tested without Qt
- Mock data layer for business logic tests

### 2. **Maintainability**
- Clear separation of concerns
- Easy to locate bugs (which layer?)
- Changes in one layer don't affect others

### 3. **Flexibility**
- Can replace UI framework without changing business logic
- Can add CLI, web UI, or scripting interface
- Easy to add new features

### 4. **Reusability**
- Business logic can be reused in different applications
- Data layer is framework-agnostic
- Clear APIs between layers

## Migration Guide

### For Existing Code

When refactoring existing code:

1. **Identify the layer**:
   - Pure data? ? Data Layer
   - Business rules/validation? ? Business Logic Layer
   - UI code? ? Presentation Layer

2. **Move data to Data Layer**:
   ```cpp
   // Before (in MainWindow)
   std::vector<MaterialDef> materials_;
   
   // After (in Data Layer)
   MaterialData materialData_;
   ```

3. **Move logic to Business Logic Layer**:
   ```cpp
   // Before (in MaterialsPanel)
   void assignMaterial(int cellId, int materialId) {
       materials_[cellId] = materialId;
   }
   
   // After (in ProjectManager)
   bool assignMaterialToCell(long cellId, int materialId) {
       // Validation logic
       if (!isValidCell(cellId)) return false;
       
       materialData_->assignMaterialToCell(cellId, materialId);
       notifyMaterialChanged();
       return true;
   }
   ```

4. **Update UI to use Business Logic Layer**:
   ```cpp
   // Before
   materials_[cellId] = materialId;
   
   // After
   ProjectManager::instance().assignMaterialToCell(cellId, materialId);
   ```

## Best Practices

### DO:
- ? Use observer pattern for data updates
- ? Validate in business layer
- ? Keep data structures simple
- ? Use const references when reading data
- ? Return bool/enum for operation results

### DON'T:
- ? Access data layer directly from UI
- ? Put business logic in data classes
- ? Put UI code in business logic
- ? Use global variables for data
- ? Mix concerns across layers

## File Organization

```
include/
??? DataLayer/
?   ??? GridData.h
?   ??? MaterialData.h
?   ??? BoundaryConditionData.h
??? BusinessLogic/
?   ??? ProjectManager.h
?   ??? GridManager.h
?   ??? MaterialManager.h
??? Presentation/
    ??? MainWindow.h
    ??? VTKView.h
    ??? Panels/...

src/
??? DataLayer/
?   ??? GridData.cpp
?   ??? MaterialData.cpp
?   ??? BoundaryConditionData.cpp
??? BusinessLogic/
?   ??? ProjectManager.cpp
?   ??? GridManager.cpp
?   ??? MaterialManager.cpp
??? Presentation/
    ??? MainWindow.cpp
    ??? VTKView.cpp
    ??? Panels/...
```

## Testing Strategy

### Unit Tests (Data Layer)
```cpp
TEST(GridDataTest, ValidDimensions) {
    GridData grid;
    grid.setDimensions(10, 10, 5);
    EXPECT_TRUE(grid.isValid());
}
```

### Integration Tests (Business Logic)
```cpp
TEST(ProjectManagerTest, CreateGridWithValidation) {
    ProjectManager& pm = ProjectManager::instance();
    EXPECT_TRUE(pm.createNewGrid(10, 10, 5, 1.0, 1.0, 1.0));
}
```

### UI Tests (Presentation)
```cpp
TEST(MainWindowTest, NewGridDialog) {
    MainWindow window;
    // Simulate user input
    // Verify business layer was called
}
```

## Future Enhancements

- Add persistence layer for file I/O
- Implement undo/redo with command pattern
- Add plugin architecture for custom solvers
- Create REST API for remote access
- Add scripting interface (Python/Lua)

---

**Last Updated**: 2024
**Version**: 1.0.0
