#include "ProjectManager.h"
#include "GridBuilder.h"
#include "GridData.h"

using Model::GridData;
using Model::GridBuilder;

namespace Module {

// ========== Grid Operations ==========

bool ProjectManager::createNewGrid(const int nx, const int ny, const int nz, const double dx, const double dy,
                                   const double dz) {
  // Business rule validation
  if (nx <= 0 || ny <= 0 || nz <= 0) {
    return false;
  }

  if (dx <= 0.0 || dy <= 0.0 || dz <= 0.0) {
    return false;
  }

  // Check reasonable limits (prevent memory issues)
  constexpr int MAX_CELLS = 1000000;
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
    materialData_->assignMaterialToCell(i, 1); // Assign all to Material1
  }

  // ✅ Clear random fields in MaterialData (domain size changed)
  materialData_->clearAllRandomFields();

  // ✅ Initialize cell properties from materials (including random fields)
  updateCellPropertiesFromMaterials();

  // Clear BC node assignments when new grid is created
  stressData_->clearAllBCAssignments();

  // Notify observers
  notifyGridChanged();

  emit materialAssignmentsChanged();
  markDirty();
  return true;
}

bool ProjectManager::createVariableGrid(
    const std::vector<double>& xSpacing,
    const std::vector<double>& ySpacing,
    const std::vector<double>& zSpacing,
    const double originX,
    const double originY,
    const double originZ) {

  // Validation
  if (xSpacing.empty() || ySpacing.empty() || zSpacing.empty()) {
    return false;
  }

  for (double dx : xSpacing) {
    if (dx <= 0.0)
      return false;
  }
  for (double dy : ySpacing) {
    if (dy <= 0.0)
      return false;
  }
  for (double dz : zSpacing) {
    if (dz <= 0.0)
      return false;
  }

  // Generate grid
  auto grid = GridBuilder::BuildVariableSpacingHexGrid(
      xSpacing, ySpacing, zSpacing, originX, originY, originZ);

  if (!grid) {
    return false;
  }

  // Update GridData
  int nx = static_cast<int>(xSpacing.size());
  int ny = static_cast<int>(ySpacing.size());
  int nz = static_cast<int>(zSpacing.size());

  gridData_->setDimensions(nx, ny, nz);
  gridData_->setXSpacing(xSpacing);
  gridData_->setYSpacing(ySpacing);
  gridData_->setZSpacing(zSpacing);
  gridData_->setOrigin(originX, originY, originZ);
  gridData_->setGrid(grid);

  int numCells = nx * ny * nz;

  // Assign all cells to Material1
  materialData_->clearCellAssignments();
  for (int i = 0; i < numCells; ++i) {
    materialData_->assignMaterialToCell(i, 1);
  }

  // ✅ Clear random fields in MaterialData (domain size changed)
  materialData_->clearAllRandomFields();

  // ✅ Initialize cell properties from materials (including random fields)
  updateCellPropertiesFromMaterials();

  // Clear BC assignments
  stressData_->clearAllBCAssignments();

  notifyGridChanged();
  emit materialAssignmentsChanged();
  markDirty();

  return true;
}

bool ProjectManager::refineGridCells(const char direction, const int start, const int end, const unsigned char level) {
  if (!gridData_->isInitialized()) {
    return false;
  }

  if (direction != 'X' && direction != 'Y' && direction != 'Z') {
    return false;
  }

  if (level < 2 || level > 10) {
    return false;
  }

  // Get current dimensions
  int nx = gridData_->nx();
  int ny = gridData_->ny();
  int nz = gridData_->nz();

  int maxIndex = 0;
  if (direction == 'X')
    maxIndex = nx;
  else if (direction == 'Y')
    maxIndex = ny;
  else
    maxIndex = nz;

  if (start < 0 || end >= maxIndex || start > end) {
    return false;
  }

  // Calculate cell mapping BEFORE refinement
  auto cellMapping = calculateCellMappingAfterRefinement(direction, start, end, level);

  // Apply refinement to GridData
  gridData_->refineCellsInDirection(direction, start, end, level);

  // Map material assignments using the cell mapping
  std::unordered_map<long, int> oldAssignments = materialData_->getAllCellAssignments();
  materialData_->clearCellAssignments();

  for (const auto& [oldCellId, newCellIds] : cellMapping) {
    // Get material from old cell
    int materialId = 1; // Default
    auto it = oldAssignments.find(oldCellId);
    if (it != oldAssignments.end()) {
      materialId = it->second;
    }

    // Assign same material to all refined cells
    for (long newCellId : newCellIds) {
      materialData_->assignMaterialToCell(newCellId, materialId);
    }
  }

  // ✅ NOTE: Refinement doesn't change base grid dimensions,
  // so random fields don't need regeneration
  // But we need to update cell properties after refinement
  updateCellPropertiesFromMaterials();

  // ✅ Rebuild VTK grid with refinement
  auto grid = GridBuilder::BuildRefinedGrid(
      gridData_->xSpacing(),
      gridData_->ySpacing(),
      gridData_->zSpacing(),
      gridData_->xRefinement(),
      gridData_->yRefinement(),
      gridData_->zRefinement(),
      gridData_->originX(),
      gridData_->originY(),
      gridData_->originZ());

  if (!grid) {
    return false;
  }

  gridData_->setGrid(grid);

  notifyGridChanged();
  emit materialAssignmentsChanged();
  markDirty();

  return true;
}

// ========== Helper Methods ==========

std::unordered_map<long, std::vector<long>> ProjectManager::calculateCellMappingAfterRefinement(
    const char direction, const int start, const int end, const unsigned char level) const {

  std::unordered_map<long, std::vector<long>> mapping;

  int nx = gridData_->nx();
  int ny = gridData_->ny();
  int nz = gridData_->nz();

  int splitFactor = level;

  // Iterate through all original cells
  for (int k = 0; k < nz; ++k) {
    for (int j = 0; j < ny; ++j) {
      for (int i = 0; i < nx; ++i) {
        long oldCellId = k * nx * ny + j * nx + i;

        bool isRefined = false;

        if (direction == 'X' && i >= start && i <= end) {
          isRefined = true;
        } else if (direction == 'Y' && j >= start && j <= end) {
          isRefined = true;
        } else if (direction == 'Z' && k >= start && k <= end) {
          isRefined = true;
        }

        if (isRefined) {
          // This cell is refined - map to multiple new cells
          std::vector<long> newCellIds;
          for (int sub = 0; sub < splitFactor; ++sub) {
            long newId = calculateNewCellId(i, j, k, sub, direction, start, splitFactor, nx, ny, nz);
            newCellIds.push_back(newId);
          }
          mapping[oldCellId] = newCellIds;
        } else {
          // This cell is not refined - maps to single new cell
          long newId = calculateNewCellId(i, j, k, 0, direction, start, splitFactor, nx, ny, nz);
          mapping[oldCellId] = {newId};
        }
      }
    }
  }

  return mapping;
}

long ProjectManager::calculateNewCellId(const int i, const int j, const int k, const int subIndex,
                                        const char direction, const int refineStart, const int splitFactor,
                                        const int nx, const int ny, [[maybe_unused]] int nz) {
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