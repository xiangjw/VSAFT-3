#include "ProjectManager.h"
#include "GridBuilder.h"
#include "GridData.h"
#include "MaterialData.h"
#include "StressData.h"
#include "UndoCommands.h"
#include <algorithm>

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

  // A replaced grid is not undoable: snapshots hold spacing, assignments and properties sized for the
  // old grid, and restoring them onto the new one throws or writes stale ids. Drop the history.
  undoStack_->clear();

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

  undoStack_->clear(); // replaced grid: see createNewGrid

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

  emit materialAssignmentsChanged();
  markDirty();

  return true;
}

namespace {

// Subdivisions per base layer along one axis (refinement level 0 means unrefined).
std::vector<int> layerCounts(const std::vector<unsigned char>& refinement) {
  std::vector<int> counts;
  for (const unsigned char level : refinement) {
    counts.push_back(level == 0 ? 1 : level);
  }
  return counts;
}

// Index map along one axis between the grid before and after a refinement.
struct AxisMap {
  std::vector<int> cell; // new cell -> old cell containing it
  std::vector<int> node; // new node -> old node at the same position, or -1 for a new node
  int oldCells{0};
  int newCells() const { return static_cast<int>(cell.size()); }
};

AxisMap makeAxisMap(const std::vector<int>& before, const std::vector<int>& after) {
  AxisMap map;
  for (size_t layer = 0; layer < before.size(); ++layer) {
    const int oldCount = before[layer];
    const int newCount = after[layer];
    for (int sub = 0; sub < newCount; ++sub) {
      map.cell.push_back(map.oldCells + sub * oldCount / newCount);
      map.node.push_back(sub * oldCount % newCount == 0 ? map.oldCells + sub * oldCount / newCount : -1);
    }
    map.oldCells += oldCount;
  }
  map.node.push_back(map.oldCells);
  return map;
}

// Cells keep the material of the old cell they came from; "Not Used" cells stay not used.
void remapMaterials(Model::MaterialData& materials, const AxisMap axes[3]) {
  const auto old = materials.getAllCellAssignments();
  materials.clearCellAssignments();
  for (int k = 0; k < axes[2].newCells(); ++k) {
    for (int j = 0; j < axes[1].newCells(); ++j) {
      for (int i = 0; i < axes[0].newCells(); ++i) {
        const long oldId = axes[0].cell[i] +
            static_cast<long>(axes[0].oldCells) * (axes[1].cell[j] + static_cast<long>(axes[1].oldCells) * axes[2].cell[k]);
        const auto it = old.find(oldId);
        if (it != old.end()) {
          materials.assignMaterialToCell(i + static_cast<long>(axes[0].newCells()) * (j + static_cast<long>(axes[1].newCells()) * k),
                                         it->second);
        }
      }
    }
  }
}

// Each cell's properties (material-derived or set by hand) follow it to its children; storage follows the
// refined cell count. Index preservation would hand a child the properties of an unrelated cell.
void remapProperties(Model::GridData& grid, const AxisMap axes[3]) {
  std::vector<Model::HydroPropertySet> old;
  for (int id = 0; id < grid.cellPropertyCount(); ++id) {
    old.push_back(grid.getCellProperties(id));
  }
  grid.resizeCellProperties(grid.getTotalCellsWithRefinement());
  for (int k = 0; k < axes[2].newCells(); ++k) {
    for (int j = 0; j < axes[1].newCells(); ++j) {
      for (int i = 0; i < axes[0].newCells(); ++i) {
        const long oldId = axes[0].cell[i] +
            static_cast<long>(axes[0].oldCells) * (axes[1].cell[j] + static_cast<long>(axes[1].oldCells) * axes[2].cell[k]);
        const int newId = i + axes[0].newCells() * (j + axes[1].newCells() * k);
        grid.setCellProperties(newId, oldId < static_cast<long>(old.size()) ? old[oldId] : Model::HydroPropertySet());
      }
    }
  }
}

// Node assignments follow their node to its new id; a node with no counterpart is dropped.
void remapNodes(Model::StressData& stresses, const AxisMap axes[3]) {
  std::vector<int> moved[3]; // old node index -> new node index
  for (int axis = 0; axis < 3; ++axis) {
    moved[axis].assign(axes[axis].oldCells + 1, -1);
    for (size_t node = 0; node < axes[axis].node.size(); ++node) {
      if (axes[axis].node[node] >= 0) {
        moved[axis][axes[axis].node[node]] = static_cast<int>(node);
      }
    }
  }
  const long oldNx = axes[0].oldCells + 1;
  const long oldNy = axes[1].oldCells + 1;
  const long newNx = axes[0].newCells() + 1;
  const long newNy = axes[1].newCells() + 1;
  for (auto& stress : stresses.getAllStresses()) {
    auto* editable = stresses.getStress(stress.id);
    std::map<long, int> remapped;
    for (const auto& [nodeId, bcId] : editable->nodeBCAssignments) {
      const long k = nodeId / (oldNx * oldNy);
      const int i = moved[0][nodeId % oldNx];
      const int j = moved[1][nodeId / oldNx % oldNy];
      if (k <= axes[2].oldCells && i >= 0 && j >= 0 && moved[2][k] >= 0) {
        remapped[i + newNx * (j + newNy * moved[2][k])] = bcId;
      }
    }
    editable->nodeBCAssignments = std::move(remapped);
  }
}

const std::vector<double>& currentSpacing(const Model::GridData& grid, const int axis) {
  return axis == 0 ? grid.xSpacing() : axis == 1 ? grid.ySpacing() : grid.zSpacing();
}

} // namespace

bool ProjectManager::rebuildGrid() {
  auto grid = GridBuilder::BuildRefinedGrid(
      gridData_->xSpacing(), gridData_->ySpacing(), gridData_->zSpacing(),
      gridData_->xRefinement(), gridData_->yRefinement(), gridData_->zRefinement(),
      gridData_->originX(), gridData_->originY(), gridData_->originZ());
  if (!grid) {
    return false;
  }
  gridData_->setGrid(grid);
  return true;
}

bool ProjectManager::applyGridRefinement(const char direction, const int start, const int end,
                                         const unsigned char level) {
  const std::vector<int> before[3] = {layerCounts(gridData_->xRefinement()), layerCounts(gridData_->yRefinement()),
                                      layerCounts(gridData_->zRefinement())};
  gridData_->refineCellsInDirection(direction, start, end, level);
  const std::vector<int> after[3] = {layerCounts(gridData_->xRefinement()), layerCounts(gridData_->yRefinement()),
                                     layerCounts(gridData_->zRefinement())};
  const AxisMap axes[3] = {makeAxisMap(before[0], after[0]), makeAxisMap(before[1], after[1]),
                           makeAxisMap(before[2], after[2])};

  remapProperties(*gridData_, axes);
  remapMaterials(*materialData_, axes);
  remapNodes(*stressData_, axes);
  // Refinement doesn't change the base dimensions, so random fields stay.

  return rebuildGrid(); // the caller signals: gridChanged first, then the assignments on the new grid
}

bool ProjectManager::refineGridCells(const char direction, const int start, const int end, const unsigned char level) {
  if (!gridData_->isInitialized()) {
    return false;
  }

  int maxIndex = 0;
  if (direction == 'X') {
    maxIndex = gridData_->nx();
  } else if (direction == 'Y') {
    maxIndex = gridData_->ny();
  } else if (direction == 'Z') {
    maxIndex = gridData_->nz();
  } else {
    return false;
  }

  if (level < 2 || level > kMaxRefinementLevel) {
    return false;
  }
  if (start < 0 || end >= maxIndex || start > end) {
    return false;
  }
  // Already at this level: nothing changes, so no undo step, no dirty, no redo dropped.
  const auto& levels = direction == 'X' ? gridData_->xRefinement()
                       : direction == 'Y' ? gridData_->yRefinement() : gridData_->zRefinement();
  if (std::all_of(levels.begin() + start, levels.begin() + end + 1,
                  [level](const unsigned char current) { return current == level; })) {
    return true;
  }

  auto before = GridState::capture(*this);
  if (!applyGridRefinement(direction, start, end, level)) {
    before.restoreTo(*this);
    return false;
  }
  undoStack_->push(new GridEditCommand(QString("Refine %1 layers").arg(direction), std::move(before),
                                       GridState::capture(*this), this));
  emit gridChanged();
  emit materialAssignmentsChanged();
  emit bcAssignmentsChanged();
  return true;
}

bool ProjectManager::setGridSpacing(const char direction, const std::vector<double>& spacing) {
  if (!gridData_->isInitialized()) {
    return false;
  }
  const int axis = direction == 'X' ? 0 : direction == 'Y' ? 1 : direction == 'Z' ? 2 : -1;
  const int cells[3] = {gridData_->nx(), gridData_->ny(), gridData_->nz()};
  if (axis < 0 || spacing.size() != static_cast<size_t>(cells[axis])) {
    return false;
  }
  if (std::any_of(spacing.begin(), spacing.end(), [](const double size) { return size <= 0.0; })) {
    return false;
  }

  if (spacing == currentSpacing(*gridData_, axis)) {
    return true; // unchanged: no undo step, no dirty, no redo dropped
  }

  auto before = GridState::capture(*this, false); // spacing keeps every cell, so no per-cell snapshot
  gridData_->updateSpacing(direction, spacing);
  if (!rebuildGrid()) {
    before.restoreTo(*this);
    return false;
  }
  undoStack_->push(new GridEditCommand(QString("Change %1 spacing").arg(direction), std::move(before),
                                       GridState::capture(*this, false), this));
  emit gridChanged();
  return true;
}

bool ProjectManager::applyAxisEdit(const char direction, const std::vector<double>& spacing,
                                   const std::vector<unsigned char>& levels) {
  if (!gridData_->isInitialized()) {
    return false;
  }
  const int axis = direction == 'X' ? 0 : direction == 'Y' ? 1 : direction == 'Z' ? 2 : -1;
  const int cells[3] = {gridData_->nx(), gridData_->ny(), gridData_->nz()};
  if (axis < 0 || spacing.size() != static_cast<size_t>(cells[axis]) || levels.size() != spacing.size()) {
    return false;
  }
  if (std::any_of(spacing.begin(), spacing.end(), [](const double size) { return size <= 0.0; }) ||
      std::any_of(levels.begin(), levels.end(),
                  [](const unsigned char level) { return level < 1 || level > kMaxRefinementLevel; })) {
    return false;
  }

  // A level > 1 only counts when it differs from the layer's current level (same notion as refineGridCells).
  const auto& current = direction == 'X' ? gridData_->xRefinement()
                        : direction == 'Y' ? gridData_->yRefinement() : gridData_->zRefinement();
  std::vector<bool> refine(levels.size());
  for (size_t layer = 0; layer < levels.size(); ++layer) {
    refine[layer] = levels[layer] > 1 && (layer >= current.size() || current[layer] != levels[layer]);
  }
  const bool refines = std::any_of(refine.begin(), refine.end(), [](const bool r) { return r; });
  if (!refines && spacing == currentSpacing(*gridData_, axis)) {
    return true; // nothing to apply: no undo step, no dirty, no redo dropped
  }
  auto before = GridState::capture(*this, refines); // spacing alone keeps every cell, so no per-cell snapshot
  gridData_->updateSpacing(direction, spacing);
  bool ok = rebuildGrid();
  for (int layer = 0; ok && layer < static_cast<int>(levels.size()); ++layer) {
    if (refine[layer]) {
      ok =applyGridRefinement(direction, layer, layer, levels[layer]);
    }
  }
  if (!ok) {
    before.restoreTo(*this);
    return false;
  }
  undoStack_->push(new GridEditCommand(QString("Change %1 spacing").arg(direction), std::move(before),
                                       GridState::capture(*this, refines), this));
  emit gridChanged();
  if (refines) {
    emit materialAssignmentsChanged();
    emit bcAssignmentsChanged();
  }
  return true;
}

} // namespace Module
