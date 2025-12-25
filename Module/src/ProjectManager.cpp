#include "ProjectManager.h"
#include "GridBuilder.h" 
#include "GridData.h"
#include "MaterialData.h"
#include "BoundaryConditionData.h"
#include <algorithm>

using Model::GridData;
using Model::MaterialData;
using Model::BoundaryConditionData;
using Model::BCType;
using Model::FaceBoundaryCondition;
using Model::NodeBoundaryCondition;
using Model::GridBuilder;  // Add this line to resolve GridBuilder identifier

namespace Module {

ProjectManager& ProjectManager::instance() {
    static ProjectManager instance;
    return instance;
}

ProjectManager::ProjectManager() 
    : gridData_(std::make_unique<Model::GridData>())
    , materialData_(std::make_unique<Model::MaterialData>())
    , bcData_(std::make_unique<Model::BoundaryConditionData>())
{
}

bool ProjectManager::createNewGrid(int nx, int ny, int nz, double dx, double dy, double dz) {
    // Business rule validation
    if (nx <= 0 || ny <= 0 || nz <= 0) {
        return false;
    }
    
    if (dx <= 0 || dy <= 0 || dz <= 0) {
        return false;
    }
    
    // Check reasonable limits (prevent memory issues)
    const int MAX_CELLS = 1000000;
    if (nx * ny * nz > MAX_CELLS) {
        return false;
    }
    
    // Generate grid using GridBuilder (now resolved via using declaration)
    auto grid = GridBuilder::BuildStructuredHexGrid(nx, ny, nz, dx, dy, dz);
    if (!grid) {
        return false;
    }
    
    // Update data layer
    gridData_->setDimensions(nx, ny, nz);
    gridData_->setSpacing(dx, dy, dz);
    gridData_->setGrid(grid);
    
    // Clear existing assignments when new grid is created
    materialData_->clearCellAssignments();
    bcData_->clearAll();
    
    // Notify observers
    notifyGridChanged();
    notifyMaterialChanged();
    notifyBCChanged();
    
    isDirty_ = true;
    return true;
}

bool ProjectManager::assignMaterialToCells(const std::vector<long>& cellIds, int materialId) {
    // Validate material exists
    if (!materialData_->getMaterial(materialId)) {
        return false;
    }
    
    // Validate cell IDs are within grid bounds
    int totalCells = gridData_->totalCells();
    for (long cellId : cellIds) {
        if (cellId < 0 || cellId >= totalCells) {
            return false;
        }
    }
    
    // Perform assignment
    materialData_->assignMaterialToCells(cellIds, materialId);
    
    // Notify observers
    notifyMaterialChanged();
    
    isDirty_ = true;
    return true;
}

bool ProjectManager::addFaceBoundaryCondition(long faceId, Model::BCType type, 
                                                double value, const std::string& name) {
    // Validate face ID (implementation depends on how faces are mapped)
    if (faceId < 0) {
        return false;
    }
    
    // Business rule: Check for conflicts with existing BCs
    const auto* existing = bcData_->getFaceBC(faceId);
    if (existing && existing->type != type) {
        // Conflict: same face with different BC type
        return false;
    }
    
    // Create and add BC
    Model::FaceBoundaryCondition bc;
    bc.faceId = faceId;
    bc.type = type;
    bc.value = value;
    bc.name = name;
    
    if (!bc.isValid()) {
        return false;
    }
    
    bcData_->addFaceBC(bc);
    
    // Notify observers
    notifyBCChanged();
    
    isDirty_ = true;
    return true;
}

bool ProjectManager::addNodeBoundaryCondition(long nodeId, Model::BCType type,
                                                double value, const std::string& name) {
    // Validate node ID
    int totalNodes = gridData_->totalNodes();
    if (nodeId < 0 || nodeId >= totalNodes) {
        return false;
    }
    
    // Create and add BC
    Model::NodeBoundaryCondition bc;
    bc.nodeId = nodeId;
    bc.type = type;
    bc.value = value;
    bc.name = name;
    
    if (!bc.isValid()) {
        return false;
    }
    
    bcData_->addNodeBC(bc);
    
    // Notify observers
    notifyBCChanged();
    
    isDirty_ = true;
    return true;
}

bool ProjectManager::validateProject(std::string& errorMessage) const {
    // Validate grid
    if (!gridData_->isValid()) {
        errorMessage = "Grid: " + gridData_->validationMessage();
        return false;
    }
    
    // Validate materials
    if (!materialData_->isValid()) {
        errorMessage = "Materials: " + materialData_->validationMessage();
        return false;
    }
    
    // Validate boundary conditions
    if (!bcData_->isValid()) {
        errorMessage = "Boundary Conditions: " + bcData_->validationMessage();
        return false;
    }
    
    errorMessage = "Project is valid";
    return true;
}

bool ProjectManager::canRunSimulation() const {
    // Business rule: Need valid grid, at least one material, and at least one BC
    return gridData_->isValid() && 
           materialData_->getMaterialCount() > 0 &&
           (bcData_->getFaceBCCount() > 0 || bcData_->getNodeBCCount() > 0);
}

void ProjectManager::registerGridChangeObserver(const DataChangeCallback& callback) {
    gridObservers_.push_back(callback);
}

void ProjectManager::registerMaterialChangeObserver(const DataChangeCallback& callback) {
    materialObservers_.push_back(callback);
}

void ProjectManager::registerBCChangeObserver(const DataChangeCallback& callback) {
    bcObservers_.push_back(callback);
}

void ProjectManager::newProject() {
    // Reset all data
    gridData_ = std::make_unique<Model::GridData>();
    materialData_ = std::make_unique<Model::MaterialData>();
    bcData_ = std::make_unique<Model::BoundaryConditionData>();
    
    projectFilename_.clear();
    isDirty_ = false;
    
    // Notify all observers
    notifyGridChanged();
    notifyMaterialChanged();
    notifyBCChanged();
}

bool ProjectManager::loadProject(const std::string& filename) {
    // TODO: Implement file loading
    // This would use a separate persistence layer
    (void)filename;  // Suppress unused parameter warning
    projectFilename_ = filename;
    isDirty_ = false;
    return false;  // Not implemented yet
}

bool ProjectManager::saveProject(const std::string& filename) const {
    // TODO: Implement file saving
    // This would use a separate persistence layer
    (void)filename;  // Suppress unused parameter warning
    return false;  // Not implemented yet
}

void ProjectManager::notifyGridChanged() {
    for (const auto& observer : gridObservers_) {
        observer();
    }
}

void ProjectManager::notifyMaterialChanged() {
    for (const auto& observer : materialObservers_) {
        observer();
    }
}

void ProjectManager::notifyBCChanged() {
    for (const auto& observer : bcObservers_) {
        observer();
    }
}

} // namespace Module
