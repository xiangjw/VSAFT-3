#include "ProjectManager.h"
#include "AxisCoordinates.h"
#include "GridBuilder.h"
#include "GridData.h"
#include "MaterialData.h"
#include "StressData.h"
#include "UndoCommands.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <QSignalBlocker>

using Model::GridData;
using Model::GridBuilder;

namespace Module {

namespace {
// A cell size must be finite and positive: inf or NaN would build infinite coordinates.
bool validSize(const double size) { return std::isfinite(size) && size > 0.0; }

// Validates exactly the coordinates GridBuilder builds (Model::axisCoordinates): finite and strictly increasing,
// so no width is lost to rounding (1e16 then 1) and no base boundary moves. `subdivisions` as in axisCoordinates.
bool axisRepresentable(const double origin, const std::vector<double>& spacing,
                       const std::vector<unsigned char>& subdivisions = {}) {
  return Model::axisRepresentable(Model::axisCoordinates(origin, spacing, subdivisions));
}
} // namespace

// ========== Grid Operations ==========

bool ProjectManager::createNewGrid(const int nx, const int ny, const int nz, const double dx, const double dy,
                                   const double dz) {
  // Business rule validation
  if (nx <= 0 || ny <= 0 || nz <= 0) {
    return false;
  }

  if (!validSize(dx) || !validSize(dy) || !validSize(dz)) {
    return false;
  }

  // Check reasonable limits (prevent memory issues)
  constexpr int MAX_CELLS = 1000000;
  if (nx * ny * nz > MAX_CELLS) {
    return false;
  }
  if (!axisRepresentable(0.0, std::vector<double>(nx, dx)) || !axisRepresentable(0.0, std::vector<double>(ny, dy)) ||
      !axisRepresentable(0.0, std::vector<double>(nz, dz))) {
    return false;
  }

  // Generate grid using GridBuilder
  auto grid = GridBuilder::BuildStructuredHexGrid(nx, ny, nz, dx, dy, dz);
  if (!grid) {
    return false;
  }

  // A replaced grid is not undoable: snapshots hold spacing, assignments and properties sized for the
  // old grid, and restoring them onto the new one throws or writes stale ids. Drop the history.
  const DirtyBatch batch(*this);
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

  // Clear BC node assignments when new grid is created. Initial-condition overrides are keyed by node id too:
  // they would land on unrelated nodes of the new mesh. The uniform values stay.
  stressData_->clearAllBCAssignments();
  initialConditionData_.clearAllOverrides();

  emit materialAssignmentsChanged();
  emit bcAssignmentsChanged();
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

  for (const auto* axis : {&xSpacing, &ySpacing, &zSpacing}) {
    if (!std::all_of(axis->begin(), axis->end(), validSize))
      return false;
  }
  if (!axisRepresentable(originX, xSpacing) || !axisRepresentable(originY, ySpacing) ||
      !axisRepresentable(originZ, zSpacing)) {
    return false;
  }

  // Generate grid
  auto grid = GridBuilder::BuildVariableSpacingHexGrid(
      xSpacing, ySpacing, zSpacing, originX, originY, originZ);

  if (!grid) {
    return false;
  }

  const DirtyBatch batch(*this); // replaced grid: see createNewGrid
  undoStack_->clear();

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

  // Clear BC assignments and node overrides: see createNewGrid
  stressData_->clearAllBCAssignments();
  initialConditionData_.clearAllOverrides();

  emit materialAssignmentsChanged();
  emit bcAssignmentsChanged();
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

// Decided per base layer: a layer whose two endpoints keep their exact coordinate pairs its nodes by generated
// coordinate, so a node that coincides with another after rounding (1e16 + 2 in a 3- and a 4-split) still follows,
// whatever happens to the other layers. A layer whose endpoints moved pairs by subdivision fraction instead.
// `oldSpacing` is the base before the edit, `newSpacing` after; identical for a pure refinement.
AxisMap makeRefinementNodeMap(const double origin, const std::vector<double>& oldSpacing,
                              const std::vector<double>& newSpacing, const std::vector<unsigned char>& from,
                              const std::vector<unsigned char>& to) {
  const auto oldCounts = layerCounts(from);
  const auto newCounts = layerCounts(to);
  AxisMap map = makeAxisMap(oldCounts, newCounts);
  const auto oldCoords = Model::axisCoordinates(origin, oldSpacing, from);
  const auto newCoords = Model::axisCoordinates(origin, newSpacing, to);
  if (oldCoords.size() != static_cast<size_t>(map.oldCells) + 1 || newCoords.size() != map.node.size()) {
    return map;
  }
  size_t oldFirst = 0;
  size_t newFirst = 0;
  for (size_t layer = 0; layer < oldCounts.size(); ++layer) {
    const size_t oldLast = oldFirst + oldCounts[layer];
    const size_t newLast = newFirst + newCounts[layer];
    if (oldCoords[oldFirst] == newCoords[newFirst] && oldCoords[oldLast] == newCoords[newLast]) {
      for (size_t node = newFirst; node < newLast; ++node) { // the layer's last node is the next layer's first
        const auto begin = oldCoords.begin() + oldFirst;
        const auto end = oldCoords.begin() + oldLast + 1;
        const auto it = std::lower_bound(begin, end, newCoords[node]);
        map.node[node] = it != end && *it == newCoords[node] ? static_cast<int>(it - oldCoords.begin()) : -1;
      }
    }
    oldFirst = oldLast;
    newFirst = newLast;
  }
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

// Node-indexed data (BC assignments of every stress, initial-condition overrides) follows its node to the new
// id; a node with no counterpart is dropped. One map serves them all, so they cannot diverge.
class NodeMap {
public:
  explicit NodeMap(const AxisMap axes[3]) {
    for (int axis = 0; axis < 3; ++axis) {
      moved_[axis].assign(axes[axis].oldCells + 1, -1);
      for (size_t node = 0; node < axes[axis].node.size(); ++node) {
        if (axes[axis].node[node] >= 0) {
          moved_[axis][axes[axis].node[node]] = static_cast<int>(node);
        }
      }
      oldCells_[axis] = axes[axis].oldCells;
      newCells_[axis] = axes[axis].newCells();
    }
  }
  // New id of an old node, or -1 if it has no counterpart.
  long operator()(const long nodeId) const {
    const long oldNx = oldCells_[0] + 1;
    const long oldNy = oldCells_[1] + 1;
    const long k = nodeId / (oldNx * oldNy);
    if (nodeId < 0 || k > oldCells_[2]) {
      return -1;
    }
    const int i = moved_[0][nodeId % oldNx];
    const int j = moved_[1][nodeId / oldNx % oldNy];
    if (i < 0 || j < 0 || moved_[2][k] < 0) {
      return -1;
    }
    const long newNx = newCells_[0] + 1;
    const long newNy = newCells_[1] + 1;
    return i + newNx * (j + newNy * moved_[2][k]);
  }

private:
  std::vector<int> moved_[3]; // old node index -> new node index
  int oldCells_[3]{};
  int newCells_[3]{};
};

// `restore` is in the numbering `axes` maps to; `back` maps that numbering to the one being left. Its entries
// whose node has no counterpart there are exactly what the remap above dropped, and are given back.
void remapNodes(Model::StressData& stresses, Model::InitialConditionData& initial, const AxisMap axes[3],
                const NodeSnapshot* restore = nullptr, const AxisMap back[3] = nullptr) {
  const NodeMap newId(axes);
  const std::optional<NodeMap> backId = restore ? std::optional<NodeMap>(NodeMap(back)) : std::nullopt; // built once
  const auto lost = [&](const long nodeId) { return backId && (*backId)(nodeId) < 0; };
  for (auto& stress : stresses.getAllStresses()) {
    auto* editable = stresses.getStress(stress.id);
    std::map<long, int> remapped;
    for (const auto& [nodeId, bcId] : editable->nodeBCAssignments) {
      if (const long id = newId(nodeId); id >= 0) {
        remapped[id] = bcId;
      }
    }
    if (restore) {
      if (const auto it = restore->bc.find(stress.id); it != restore->bc.end()) {
        for (const auto& [nodeId, bcId] : it->second) {
          if (lost(nodeId)) {
            remapped[nodeId] = bcId;
          }
        }
      }
    }
    editable->nodeBCAssignments = std::move(remapped);
  }
  if (initial.overrideCount() == 0 && !(restore && !restore->overrides.empty())) {
    return;
  }
  auto data = initial.serialize();
  std::unordered_map<long, Model::State> overrides;
  for (const auto& [nodeId, state] : data.nodeOverrides) {
    if (const long id = newId(nodeId); id >= 0) {
      overrides[id] = state;
    }
  }
  if (restore) {
    for (const auto& [nodeId, state] : restore->overrides) {
      if (lost(nodeId)) {
        overrides[nodeId] = state;
      }
    }
  }
  data.nodeOverrides = std::move(overrides);
  const QSignalBlocker quiet(&initial); // a renumbering is not an edit: no dirty, and undo back to clean stays clean
  initial.deserialize(data);
}

double currentOrigin(const Model::GridData& grid, const int axis) {
  return axis == 0 ? grid.originX() : axis == 1 ? grid.originY() : grid.originZ();
}

const std::vector<unsigned char>& currentRefinement(const Model::GridData& grid, const int axis) {
  return axis == 0 ? grid.xRefinement() : axis == 1 ? grid.yRefinement() : grid.zRefinement();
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

bool ProjectManager::applyGridRefinement(const char direction, const std::vector<unsigned char>& levels,
                                         const std::vector<double>& priorSpacing) {
  const std::vector<unsigned char> before[3] = {gridData_->xRefinement(), gridData_->yRefinement(),
                                                gridData_->zRefinement()};
  for (size_t layer = 0; layer < levels.size(); ++layer) {
    if (levels[layer] > 0) {
      gridData_->refineCellsInDirection(direction, static_cast<int>(layer), static_cast<int>(layer), levels[layer]);
    }
  }
  const std::vector<unsigned char> after[3] = {gridData_->xRefinement(), gridData_->yRefinement(),
                                               gridData_->zRefinement()};
  const int edited = direction == 'X' ? 0 : direction == 'Y' ? 1 : 2;
  AxisMap axes[3];
  for (int axis = 0; axis < 3; ++axis) {
    const auto& spacing = currentSpacing(*gridData_, axis);
    axes[axis] = makeRefinementNodeMap(currentOrigin(*gridData_, axis), axis == edited ? priorSpacing : spacing,
                                       spacing, before[axis], after[axis]);
  }

  remapProperties(*gridData_, axes);
  remapMaterials(*materialData_, axes);
  remapNodes(*stressData_, initialConditionData_, axes);
  // Refinement doesn't change the base dimensions, so random fields stay.

  return rebuildGrid(); // the caller signals: gridChanged first, then the assignments on the new grid
}

void ProjectManager::remapNodeData(const std::vector<unsigned char> from[3], const std::vector<unsigned char> to[3],
                                   const std::vector<double> previousSpacing[3], const NodeSnapshot* restore) {
  AxisMap axes[3];
  AxisMap back[3];
  for (int axis = 0; axis < 3; ++axis) {
    const double origin = currentOrigin(*gridData_, axis);
    const auto& spacing = currentSpacing(*gridData_, axis);
    axes[axis] = makeRefinementNodeMap(origin, previousSpacing[axis], spacing, from[axis], to[axis]);
    back[axis] = makeRefinementNodeMap(origin, spacing, previousSpacing[axis], to[axis], from[axis]);
  }
  remapNodes(*stressData_, initialConditionData_, axes, restore, back);
}

NodeSnapshot ProjectManager::nodeSnapshot() const {
  NodeSnapshot snapshot;
  for (const auto& stress : stressData_->getAllStresses()) {
    snapshot.bc[stress.id] = stress.nodeBCAssignments;
  }
  snapshot.overrides = initialConditionData_.serialize().nodeOverrides;
  return snapshot;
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

  // Validate the prospective axis before touching the live grid or the undo history.
  const int axis = direction == 'X' ? 0 : direction == 'Y' ? 1 : 2;
  std::vector<unsigned char> splits = currentRefinement(*gridData_, axis);
  splits.resize(currentSpacing(*gridData_, axis).size(), 1);
  std::fill(splits.begin() + start, splits.begin() + end + 1, level);
  if (!axisRepresentable(currentOrigin(*gridData_, axis), currentSpacing(*gridData_, axis), splits)) {
    return false;
  }

  auto before = GridState::capture(*this);
  std::vector<unsigned char> layerLevels(currentSpacing(*gridData_, axis).size(), 0);
  std::fill(layerLevels.begin() + start, layerLevels.begin() + end + 1, level);
  if (!applyGridRefinement(direction, layerLevels, currentSpacing(*gridData_, axis))) {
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
  if (std::any_of(spacing.begin(), spacing.end(), [](const double size) { return !validSize(size); }) ||
      !axisRepresentable(currentOrigin(*gridData_, axis), spacing, currentRefinement(*gridData_, axis))) {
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
  emit gridChanged(true);
  emit bcAssignmentsChanged(); // same set as undo/redo: node markers sit at the moved positions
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
  if (std::any_of(spacing.begin(), spacing.end(), [](const double size) { return !validSize(size); }) ||
      std::any_of(levels.begin(), levels.end(),
                  [](const unsigned char level) { return level < 1 || level > kMaxRefinementLevel; })) {
    return false;
  }
  // Layers that keep their current refinement stay split; a level > 1 replaces it.
  std::vector<unsigned char> splits = currentRefinement(*gridData_, axis);
  splits.resize(levels.size(), 1);
  for (size_t layer = 0; layer < levels.size(); ++layer) {
    if (levels[layer] > 1) splits[layer] = levels[layer];
  }
  if (!axisRepresentable(currentOrigin(*gridData_, axis), spacing, splits)) {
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
  // Spacing and refinement are applied together and remapped once, from the original axis to the validated final one.
  // Splitting layers one at a time against an intermediate spacing lets a quarter-point round onto a midpoint.
  // Spacing alone keeps every node id, so it skips the remap.
  const std::vector<double> prior = currentSpacing(*gridData_, axis);
  gridData_->updateSpacing(direction, spacing);
  std::vector<unsigned char> split(levels.size(), 0);
  for (size_t layer = 0; layer < levels.size(); ++layer) {
    if (refine[layer]) split[layer] = levels[layer];
  }
  const bool ok = refines ? applyGridRefinement(direction, split, prior) : rebuildGrid();
  if (!ok) {
    before.restoreTo(*this);
    return false;
  }
  undoStack_->push(new GridEditCommand(QString("Change %1 spacing").arg(direction), std::move(before),
                                       GridState::capture(*this, refines), this));
  emit gridChanged(!refines);
  if (refines) {
    emit materialAssignmentsChanged(); // spacing alone must not: it would reset the custom colour scale
  }
  emit bcAssignmentsChanged();
  return true;
}

} // namespace Module
