#include "ProjectManager.h"
#include "GridBuilder.h"
#include "GridData.h"
#include <algorithm>

using Model::GridData;
using Model::GridBuilder;

namespace Module {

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
    
    // Clear BC node assignments when new grid is created
    stressData_->clearAllBCAssignments();
    
    // Notify observers
    notifyGridChanged();
    notifyMaterialChanged();
    notifyBCChanged();
    emit materialAssignmentsChanged();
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
    stressData_->clearAllBCAssignments();
    
    
    notifyGridChanged();
    notifyMaterialChanged();
    notifyBCChanged();
    emit materialAssignmentsChanged();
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
    
    // Note: Node BC assignments may need to be cleared or remapped
    // For now, clear them as grid topology has changed
    stressData_->clearAllBCAssignments();
        
    // Notify observers
    notifyGridChanged();
    notifyMaterialChanged();
    notifyBCChanged();
    emit materialAssignmentsChanged();
    markDirty();
    return true;
}

// ========== Grid Helper Functions ==========

std::unordered_map<long, std::vector<long>> ProjectManager::calculateCellMappingAfterRefinement(
    char direction, int start, int end, unsigned char level) {
    
    std::unordered_map<long, std::vector<long>> mapping;
    
    int nx = gridData_->nx();
    int ny = gridData_->ny();
    int nz = gridData_->nz();
    
    // Calculate how many cells each refined cell splits into
    int splitFactor = static_cast<int>(level);
    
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

long ProjectManager::calculateNewCellId(int i, int j, int k, int subIndex, 
                                        char direction, int refineStart, int splitFactor, 
                                        int nx, int ny, [[maybe_unused]] int nz) {
    // Calculate the new cell ID considering the refinement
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

} // namespace Module