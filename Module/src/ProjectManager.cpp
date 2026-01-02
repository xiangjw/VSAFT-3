#include "ProjectManager.h"
#include "GridBuilder.h" 
#include "GridData.h"
#include "MaterialData.h"
#include "BoundaryConditionData.h"
#include "TimeStepData.h"
#include "WellData.h"
#include "Stress.h"
#include "HardData.h"
#include <algorithm>

using Model::GridData;
using Model::MaterialData;
using Model::MaterialDefinition;
using Model::BoundaryConditionData;
using Model::BoundaryConditionDefinition;
using Model::TimeStepData;
using Model::GridBuilder;

namespace Module {

ProjectManager& ProjectManager::instance() {
    static ProjectManager instance;
    return instance;
}

ProjectManager::ProjectManager() 
    : gridData_(std::make_unique<Model::GridData>()),
      materialData_(std::make_unique<Model::MaterialData>()),
      bcData_(std::make_unique<Model::BoundaryConditionData>()),
      timeStepData_(std::make_unique<Model::TimeStepData>()),
      wellData_(std::make_unique<Model::WellData>()),
      stressData_(std::make_unique<Model::StressData>()),
      hardData_(std::make_unique<Model::HardData>())
{
    // Initialize with default materials immediately (before any grid exists)
    materialData_->initializeWithDefaultMaterial(0);  // 0 cells initially
    
    qDebug() << "ProjectManager: Constructor completed";
    qDebug() << "  Default materials initialized:" << materialData_->getAllMaterials().size();
}

// ========== Grid Operations ==========

bool ProjectManager::createNewGrid(int nx, int ny, int nz, double dx, double dy, double dz) {
    // Business rule validation
    if (nx <= 0 || ny <= 0 || nz <= 0) {
        return false;
    }
    
    if (dx <= 0.0 || dy <= 0.0 || dz <= 0.0) {
        return false;
    }
    
    // Check reasonable limits (prevent memory issues)
    const int MAX_CELLS = 1000000;
    if (nx * ny * nz > MAX_CELLS) {
        return false;
    }
    
    // Generate grid using GridBuilder
    auto grid = GridBuilder::BuildStructuredHexGrid(nx, ny, nz, dx, dy, dz);
    if (!grid) {
        return false;
    }
    
    // Update data layer
    gridData_->setDimensions(nx, ny, nz);
    gridData_->setUniformSpacing(dx, dy, dz);
    gridData_->setOrigin(0.0, 0.0, 0.0);
    gridData_->setGrid(grid);
    
    int numCells = nx * ny * nz;
    
    // Materials already exist from constructor
    // Just update cell assignments to Material1
    materialData_->clearCellAssignments();
    for (int i = 0; i < numCells; ++i) {
        materialData_->assignMaterialToCell(i, 1);  // Assign all to Material1
    }
    
    // Clear other existing assignments when new grid is created
    bcData_->clearAllFaceAssignments();
    bcData_->clearAllNodeAssignments();
    
    qDebug() << "ProjectManager::createNewGrid completed";
    qDebug() << "  Grid cells:" << numCells;
    qDebug() << "  Materials count:" << materialData_->getAllMaterials().size();
    qDebug() << "  Cell assignments:" << materialData_->getAllCellAssignments().size();
    
    // Notify observers
    notifyGridChanged();
    notifyMaterialChanged();
    notifyBCChanged();
    
    markDirty();
    return true;
}

bool ProjectManager::createVariableGrid(
    const std::vector<double>& xSpacing,
    const std::vector<double>& ySpacing,
    const std::vector<double>& zSpacing,
    double originX,
    double originY,
    double originZ) {
    
    // Validation
    if (xSpacing.empty() || ySpacing.empty() || zSpacing.empty()) {
        return false;
    }
    
    for (double dx : xSpacing) {
        if (dx <= 0.0) return false;
    }
    for (double dy : ySpacing) {
        if (dy <= 0.0) return false;
    }
    for (double dz : zSpacing) {
        if (dz <= 0.0) return false;
    }
    
    // Generate grid
    auto grid = GridBuilder::BuildVariableSpacingHexGrid(
        xSpacing, ySpacing, zSpacing, originX, originY, originZ);
    
    if (!grid) {
        return false;
    }
    
    // Update data layer
    gridData_->setDimensions(
        static_cast<int>(xSpacing.size()),
        static_cast<int>(ySpacing.size()),
        static_cast<int>(zSpacing.size()));
    gridData_->setXSpacing(xSpacing);
    gridData_->setYSpacing(ySpacing);
    gridData_->setZSpacing(zSpacing);
    gridData_->setOrigin(originX, originY, originZ);
    gridData_->setGrid(grid);
    
    // Clear existing assignments
    materialData_->clearCellAssignments();
    bcData_->clearAllFaceAssignments();
    bcData_->clearAllNodeAssignments();
    
    notifyGridChanged();
    notifyMaterialChanged();
    notifyBCChanged();
    
    markDirty();
    return true;
}

bool ProjectManager::refineGridCells(char direction, int start, int end, unsigned char level) {
    if (!gridData_->isValid()) {
        return false;
    }
    
    // Get material assignments BEFORE refinement
    auto oldMaterialAssignments = materialData_->getAllCellAssignments();
    
    // Apply refinement to grid data
    gridData_->refineCellsInDirection(direction, start, end, level);
    
    // Rebuild the VTK grid with refined structure
    auto newGrid = Model::GridBuilder::BuildRefinedGrid(
        gridData_->xSpacing(),
        gridData_->ySpacing(),
        gridData_->zSpacing(),
        gridData_->xRefinement(),
        gridData_->yRefinement(),
        gridData_->zRefinement(),
        gridData_->originX(),
        gridData_->originY(),
        gridData_->originZ()
    );
    
    if (!newGrid) {
        return false;
    }
    
    // Update grid data with new grid
    gridData_->setGrid(newGrid);
    
    // Calculate cell mapping: old cell ID -> new cell IDs
    auto cellMapping = calculateCellMappingAfterRefinement(direction, start, end, level);
    
    // Apply material assignments to new cells
    for (const auto& [oldCellId, newCellIds] : cellMapping) {
        // Find material for old cell
        int materialId = materialData_->getCellMaterialId(oldCellId);
        
        // Assign same material to all new cells
        for (long newCellId : newCellIds) {
            materialData_->assignMaterialToCell(newCellId, materialId);
        }
    }
    
    // Notify observers
    notifyGridChanged();
    notifyMaterialChanged();
    
    markDirty();
    return true;
}

// Helper function to calculate cell mapping
std::unordered_map<long, std::vector<long>> ProjectManager::calculateCellMappingAfterRefinement(
    char direction, int start, int end, unsigned char level) {
    
    std::unordered_map<long, std::vector<long>> mapping;
    
    int nx = gridData_->nx();
    int ny = gridData_->ny();
    int nz = gridData_->nz();
    
    // Calculate how many cells each refined cell splits into
    int splitFactor = static_cast<int>(level);  // ✅ Direct subdivision count (not 2^level)
    
    // Iterate through all cells
    for (int k = 0; k < nz; ++k) {
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                long oldCellId = i + j * nx + k * nx * ny;
                
                bool isRefined = false;
                
                // Check if this cell is in the refined range
                switch (direction) {
                    case 'X':
                    case 'x':
                        if (i >= start && i <= end) {
                            isRefined = true;
                        }
                        break;
                    case 'Y':
                    case 'y':
                        if (j >= start && j <= end) {
                            isRefined = true;
                        }
                        break;
                    case 'Z':
                    case 'z':
                        if (k >= start && k <= end) {
                            isRefined = true;
                        }
                        break;
                }
                
                std::vector<long> newCellIds;
                
                if (isRefined) {
                    // Cell was refined - map to multiple new cells
                    for (int s = 0; s < splitFactor; ++s) {
                        long newCellId = calculateNewCellId(i, j, k, s, direction, start, 
                                                           splitFactor, nx, ny, nz);
                        newCellIds.push_back(newCellId);
                    }
                } else {
                    // Cell was not refined - map to single new cell (ID may have shifted)
                    long newCellId = calculateNewCellId(i, j, k, 0, direction, start, 
                                                        splitFactor, nx, ny, nz);
                    newCellIds.push_back(newCellId);
                }
                
                mapping[oldCellId] = newCellIds;
            }
        }
    }
    
    return mapping;
}

// Helper to calculate new cell ID after refinement
long ProjectManager::calculateNewCellId(int i, int j, int k, int subIndex, 
                                        char direction, int refineStart, int splitFactor, 
                                        int nx, int ny, [[maybe_unused]] int nz) {
    // Calculate the new cell ID considering the refinement
    // This depends on your grid numbering scheme
    
    int newI = i, newJ = j, newK = k;
    
    switch (direction) {
        case 'X':
        case 'x':
            if (i >= refineStart) {
                newI = refineStart + (i - refineStart) * splitFactor + subIndex;
            }
            break;
        case 'Y':
        case 'y':
            if (j >= refineStart) {
                newJ = refineStart + (j - refineStart) * splitFactor + subIndex;
            }
            break;
        case 'Z':
        case 'z':
            if (k >= refineStart) {
                newK = refineStart + (k - refineStart) * splitFactor + subIndex;
            }
            break;
    }
    
    // Calculate new grid dimensions
    int newNx = nx, newNy = ny;
    // Adjust based on refinement...
    
    return newI + newJ * newNx + newK * newNx * newNy;
}

// ========== Material Operations ==========

bool ProjectManager::assignMaterialToCells(const std::vector<long>& cellIds, int materialId) {
    // Validate material exists (0 is valid for "Not Used")
    if (materialId != 0 && !materialData_->getMaterial(materialId)) {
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
    
    notifyMaterialChanged();
    markDirty();
    return true;
}

int ProjectManager::addMaterial(const Model::MaterialDefinition& material) {
    if (!material.isValid()) {
        return -1;
    }
    
    int newId = materialData_->addMaterial(material);
    
    notifyMaterialChanged();
    markDirty();
    return newId;
}

bool ProjectManager::updateMaterial(int materialId, const Model::MaterialDefinition& material) {
    if (!material.isValid()) {
        return false;
    }
    
    // Get the material and update it
    auto* mat = materialData_->getMaterial(materialId);
    if (!mat) {
        return false;
    }
    
    *mat = material;
    mat->setId(materialId);  // Preserve the ID
    
    notifyMaterialChanged();
    markDirty();
    return true;
}

bool ProjectManager::removeMaterial(int materialId) {
    // Don't allow removing "Not Used" material (ID 0)
    if (materialId <= 0) {
        return false;
    }
    
    bool result = materialData_->removeMaterial(materialId);
    if (result) {
        notifyMaterialChanged();
        markDirty();
    }
    return result;
}

// ========== Boundary Condition Operations ==========

int ProjectManager::addBCDefinition(const Model::BoundaryConditionDefinition& bcDef) {
    if (!bcDef.isValid()) {
        return -1;
    }
    
    int newId = bcData_->addBCDefinition(bcDef);
    notifyBCChanged();
    markDirty();
    return newId;
}

bool ProjectManager::updateBCDefinition(int bcDefinitionId, const Model::BoundaryConditionDefinition& bcDef) {
    if (!bcDef.isValid()) {
        return false;
    }
    
    // Check if BC definition exists
    if (!bcData_->getBCDefinition(bcDefinitionId)) {
        return false;
    }
    
    bcData_->updateBCDefinition(bcDefinitionId, bcDef);
    notifyBCChanged();
    markDirty();
    return true;
}

bool ProjectManager::assignBCToFaces(int bcDefinitionId, const std::vector<long>& faceIds) {
    if (!bcData_->getBCDefinition(bcDefinitionId)) {
        return false;
    }
    
    bcData_->assignBCToFaces(bcDefinitionId, faceIds);
    notifyBCChanged();
    markDirty();
    return true;
}

bool ProjectManager::assignBCToNodes(int bcDefinitionId, const std::vector<long>& nodeIds) {
    if (!bcData_->getBCDefinition(bcDefinitionId)) {
        return false;
    }
    
    // Validate node IDs
    int totalNodes = gridData_->totalNodes();
    for (long nodeId : nodeIds) {
        if (nodeId < 0 || nodeId >= totalNodes) {
            return false;
        }
    }
    
    bcData_->assignBCToNodes(bcDefinitionId, nodeIds);
    notifyBCChanged();
    markDirty();
    return true;
}

bool ProjectManager::removeBCDefinition(int bcDefinitionId) {
    // Don't allow removing default BC (ID 0)
    if (bcDefinitionId <= 0) {
        return false;
    }
    
    bcData_->removeBCDefinition(bcDefinitionId);
    notifyBCChanged();
    markDirty();
    return true;
}

// ========== Time Step Operations ==========

bool ProjectManager::updateTimeStepSettings(double initialDt, double maxDt, double multiplier, 
                                            double totalTime, int reductionFactor) {
    // Validate inputs
    if (initialDt <= 0.0 || maxDt < initialDt || multiplier < 1.0 || 
        totalTime <= 0.0 || reductionFactor <= 0) {
        return false;
    }
    
    timeStepData_->setInitialTimeStep(initialDt);
    timeStepData_->setMaximumTimeStep(maxDt);
    timeStepData_->setTimeStepMultiplier(multiplier);
    timeStepData_->setTotalSimulationTime(totalTime);
    timeStepData_->setReductionFactor(reductionFactor);
    
    notifyTimeStepChanged();
    markDirty();
    return true;
}

bool ProjectManager::addOutputTime(double time) {
    if (time < 0.0 || time > timeStepData_->totalSimulationTime()) {
        return false;
    }
    
    timeStepData_->addOutputTime(time);
    notifyTimeStepChanged();
    markDirty();
    return true;
}

// ========== Validation ==========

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
    
    // Validate time step settings
    if (!timeStepData_->isValid()) {
        errorMessage = "Time Step: " + timeStepData_->validationMessage();
        return false;
    }
    
    errorMessage = "Project is valid";
    return true;
}

bool ProjectManager::canRunSimulation() const {
    // Business rule: Need valid grid, at least one material, and at least one BC
    return gridData_->isValid() && 
           materialData_->materialCount() > 0 &&  // ✅ FIXED: Changed from getMaterialCount()
           (bcData_->getAssignedFaceCount() > 0 || bcData_->getAssignedNodeCount() > 0);
}

// ========== Observers ==========

void ProjectManager::registerGridChangeObserver(const DataChangeCallback& callback) {
    gridObservers_.push_back(callback);
}

void ProjectManager::registerMaterialChangeObserver(const DataChangeCallback& callback) {
    materialObservers_.push_back(callback);
}

void ProjectManager::registerBCChangeObserver(const DataChangeCallback& callback) {
    bcObservers_.push_back(callback);
}

void ProjectManager::registerTimeStepChangeObserver(const DataChangeCallback& callback) {
    timeStepObservers_.push_back(callback);
}

// ========== Project Operations ==========

void ProjectManager::newProject() {
    // Reset all data
    gridData_ = std::make_unique<Model::GridData>();
    materialData_ = std::make_unique<Model::MaterialData>();
    bcData_ = std::make_unique<Model::BoundaryConditionData>();
    timeStepData_ = std::make_unique<Model::TimeStepData>();
    wellData_ = std::make_unique<Model::WellData>();
    stressData_ = std::make_unique<Model::StressData>();
    hardData_ = std::make_unique<Model::HardData>();
    
    // Re-initialize default materials
    materialData_->initializeWithDefaultMaterial(0);
    
    projectFilename_.clear();
    isDirty_ = false;
    
    qDebug() << "ProjectManager::newProject() - Reset to defaults";
    
    // Notify all observers
    notifyGridChanged();
    notifyMaterialChanged();
    notifyBCChanged();
    notifyTimeStepChanged();
}

bool ProjectManager::loadProject(const std::string& filename) {
    // TODO: Implement file loading
    (void)filename;
    return false;
}

bool ProjectManager::saveProject(const std::string& filename) const {
    // TODO: Implement file saving
    (void)filename;
    return false;
}

// ========== Private Helpers ==========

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

void ProjectManager::notifyTimeStepChanged() {
    for (const auto& observer : timeStepObservers_) {
        observer();
    }
}

void ProjectManager::markDirty() {
    isDirty_ = true;
}

// ========== Well Operations ==========

int ProjectManager::addWell(const Model::WellDefinition& well) {
    if (!well.isValid()) {
        return -1;
    }
    
    int newId = wellData_->addWell(well);
    markDirty();
    return newId;
}

bool ProjectManager::updateWell(int wellId, const Model::WellDefinition& well) {
    if (!well.isValid()) {
        return false;
    }
    
    wellData_->updateWell(wellId, well);
    markDirty();
    return true;
}

bool ProjectManager::removeWell(int wellId) {
    wellData_->removeWell(wellId);
    markDirty();
    return true;
}

// ========== Stress Operations ==========

int ProjectManager::addStress(const Model::Stress& stress) {
    if (!stress.isValid()) return -1;
    int id = stressData_->addStress(stress);
    markDirty();
    return id;
}

void ProjectManager::updateStress(int stressId, const Model::Stress& stress) {
    stressData_->updateStress(stressId, stress);
    markDirty();
}

void ProjectManager::removeStress(int stressId) {
    stressData_->removeStress(stressId);
    markDirty();
}

void ProjectManager::moveStress(int stressId, int newPosition) {
    stressData_->moveStress(stressId, newPosition);
    markDirty();
}

// ========== Hard Data Operations ==========

int ProjectManager::addHardDataPoint(const Model::HardDataPoint& point) {
    int index = hardData_->addDataPoint(point);
    markDirty();
    return index;
}

void ProjectManager::removeHardDataPoint(int index) {
    hardData_->removeDataPoint(index);
    markDirty();
}

bool ProjectManager::importHardDataFromCSV(const std::string& filename, std::string& errorMsg) {
    bool result = hardData_->importFromCSV(filename, errorMsg);
    if (result) markDirty();
    return result;
}

bool ProjectManager::exportHardDataToCSV(const std::string& filename, std::string& errorMsg) const {
    return hardData_->exportToCSV(filename, errorMsg);
}

} // namespace Module
