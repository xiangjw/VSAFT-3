#include "ProjectManager.h"
#include "AxisCoordinates.h"
#include "GridBuilder.h"
#include "GridData.h"
#include "MaterialData.h"
#include "CellPropertyRefresh.h"
#include "ModelSettings.h"
#include "StressData.h"
#include "GridEditLifecycle.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <QSignalBlocker>
#include <vtkUnstructuredGrid.h>

using Model::GridData;
using Model::GridBuilder;

namespace Module {

GridState GridState::capture(const ProjectManager& manager, const bool withCells) {
  GridState state;
  state.withCells = withCells;
  const auto& grid = manager.gridData();
  state.spacing[0] = grid.xSpacing();
  state.spacing[1] = grid.ySpacing();
  state.spacing[2] = grid.zSpacing();
  state.refinement[0] = grid.xRefinement();
  state.refinement[1] = grid.yRefinement();
  state.refinement[2] = grid.zRefinement();
  if (withCells) {
    state.nodes = manager.nodeSnapshot();
    state.captureCells(manager, grid.cellProperties(), manager.materialData().getAllCellAssignments(),
                       grid.cellPropertyMasks());
  }
  return state;
}

void GridState::captureCells(const ProjectManager& manager, const std::span<const Model::HydroPropertySet> properties,
                             const std::unordered_map<long, int>& assignments, const Model::CellPropertyMasks& masks) {
  cellCount = static_cast<int>(properties.size());
  const bool inverse = manager.modelSettings().modelType() == Model::ModelSettings::ModelType::Inverse;
  const BaseCellMap baseCellId(refinement);
  const auto& materials = manager.materialData();
  const Model::HydroPropertySet defaults;
  for (int cellId = 0; cellId < cellCount; ++cellId) {
    const auto assigned = assignments.find(cellId);
    const int materialId = assigned == assignments.end() ? 0 : assigned->second;
    if (materialId != 0) {
      if (!materialAssignments.empty() && materialAssignments.back().lastCell == cellId - 1 &&
          materialAssignments.back().materialId == materialId) {
        materialAssignments.back().lastCell = cellId;
      } else {
        materialAssignments.push_back({cellId, cellId, materialId});
      }
    }
    const auto& actual = properties[cellId];
    const auto maskEntry = masks.find(cellId);
    const PropertyMask explicitMask = maskEntry == masks.end() ? PropertyMask{} : maskEntry->second;
    const auto manual = cellPropertiesToRestore(actual, explicitMask, materials, static_cast<int>(baseCellId(cellId)),
                                               materialId, inverse);
    const bool differs = materialId == 0
        ? explicitMask.any() || !std::ranges::equal(actual.properties, defaults.properties, sameProperty)
        : manual.any();
    if (differs) {
      cellOverrides.push_back({cellId, manual, explicitMask, actual});
    }
  }
  for (const auto& [cellId, materialId] : assignments) {
    if (materialId != 0 && (cellId < 0 || cellId >= cellCount)) {
      materialAssignments.push_back({cellId, cellId, materialId});
    }
  }
}

void GridState::restoreProperties(const ProjectManager& manager, const std::unordered_map<long, int>& assignments,
                                  const std::span<Model::HydroPropertySet> properties) const {
  const bool inverse = manager.modelSettings().modelType() == Model::ModelSettings::ModelType::Inverse;
  const BaseCellMap baseCellId(refinement);
  for (int cellId = 0; cellId < cellCount; ++cellId) {
    const auto assigned = assignments.find(cellId);
    if (assigned != assignments.end()) {
      refreshAssignedCellProperties(properties[cellId], manager.materialData(), static_cast<int>(baseCellId(cellId)),
                                    assigned->second, inverse);
    }
  }
  for (const auto& cell : cellOverrides) {
    restoreSavedCellProperties(properties[cell.cellId], cell.values, cell.manual);
  }
}

GridEditCommand::GridEditCommand(const QString& text, GridState before, GridState after, ProjectManager* manager,
                                 QUndoCommand* parent)
  : QUndoCommand(text, parent)
    , before_(std::move(before))
    , after_(std::move(after))
    , manager_(manager) {
}

size_t GridEditCommand::retainedSnapshotBytes() const {
  // Fixed storage and vector payloads, plus node-map entries (rough per-entry cost includes container overhead).
  constexpr size_t kBcEntry = sizeof(std::pair<const long, int>) + 3 * sizeof(void*) + 8;
  constexpr size_t kOverrideEntry = sizeof(std::pair<const long, Model::State>) + 2 * sizeof(void*);
  size_t bytes = sizeof(*this);
  for (const auto* state : {&before_, &after_}) {
    for (const auto& [stressId, nodes] : state->nodes.bc) {
      bytes += nodes.size() * kBcEntry;
    }
    bytes += state->nodes.overrides.size() * kOverrideEntry;
    bytes += state->cellOverrides.capacity() * sizeof(GridState::CellOverride) +
             state->materialAssignments.capacity() * sizeof(GridState::MaterialRun);
    for (int axis = 0; axis < 3; ++axis) {
      bytes += state->spacing[axis].capacity() * sizeof(double) + state->refinement[axis].capacity();
    }
  }
  return bytes;
}

void GridEditCommand::restore(const bool forward) {
  auto& leaving = forward ? before_ : after_;
  const auto& target = forward ? after_ : before_;
  // Off-history node edits can add data that only exists on the side being left.
  auto nodes = leaving.withCells ? manager_->nodeSnapshot() : NodeSnapshot{};
  target.restoreTo(*manager_, nodes, &leaving);
  leaving.nodes.bc.swap(nodes.bc);
  leaving.nodes.overrides.swap(nodes.overrides);
}

bool ProjectUndoStack::undo() {
  return step(false);
}

bool ProjectUndoStack::redo() {
  return step(true);
}

void ProjectUndoStack::publishGridStep(ProjectManager& manager, const bool withCells, const bool wasClean) {
  emit indexChanged(index());
  emit canUndoChanged(canUndo());
  emit undoTextChanged(undoText());
  emit canRedoChanged(canRedo());
  emit redoTextChanged(redoText());
  if (isClean() != wasClean) {
    emit cleanChanged(isClean());
  }
  manager.notifyGridEdit(withCells);
}

bool ProjectUndoStack::step(const bool forward) {
  if (forward ? !canRedo() : !canUndo()) {
    return true;
  }
  const auto* grid = dynamic_cast<const GridEditCommand*>(command(index() - (forward ? 0 : 1)));
  const bool wasClean = isClean();
  // Qt advances even when a command's void undo/redo fails. Prepare and restore the grid before that call.
  try {
    const QSignalBlocker quiet(grid ? this : nullptr);
    if (grid) {
      const_cast<GridEditCommand*>(grid)->restore(forward);
    }
    if (forward) {
      QUndoStack::redo();
    } else {
      QUndoStack::undo();
    }
  } catch (...) {
    return false;
  }
  if (grid) {
    publishGridStep(*grid->manager_, grid->before_.withCells, wasClean);
  }
  return true;
}

namespace {
constexpr std::int64_t kMaxGridCells = 1000000;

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

bool ProjectManager::gridWithinSizeLimit(const qint64 nx, const qint64 ny, const qint64 nz,
                                         const bool checkPoints) {
  if (nx <= 0 || ny <= 0 || nz <= 0 || nx > kMaxGridCells || ny > kMaxGridCells || nz > kMaxGridCells) {
    return false;
  }
  // Bound each factor first so the products fit in 64 bits.
  return nx * ny * nz <= kMaxGridCells &&
         (!checkPoints || (nx + 1) * (ny + 1) * (nz + 1) <= kMaxGridCells);
}

bool ProjectManager::createNewGrid(const int nx, const int ny, const int nz, const double dx, const double dy,
                                   const double dz) {
  // Check reasonable limits (prevent memory issues)
  if (!gridWithinSizeLimit(nx, ny, nz, false)) {
    return false;
  }

  if (!validSize(dx) || !validSize(dy) || !validSize(dz)) {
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
  // The same base-grid limit as createNewGrid and load: a larger grid would save and then fail to reopen
  if (!gridWithinSizeLimit(xSpacing.size(), ySpacing.size(), zSpacing.size(), false) ||
      !axisRepresentable(originX, xSpacing) || !axisRepresentable(originY, ySpacing) ||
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

AxisMap reverseNodeMap(const AxisMap& forward) {
  AxisMap reverse;
  reverse.oldCells = forward.newCells();
  reverse.cell.resize(forward.oldCells);
  reverse.node.assign(static_cast<size_t>(forward.oldCells) + 1, -1);
  for (size_t node = 0; node < forward.node.size(); ++node) {
    if (forward.node[node] >= 0) reverse.node[forward.node[node]] = static_cast<int>(node);
  }
  return reverse;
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

// Cells keep both the assignment and the properties of the old cell they came from.
void remapCells(const ProjectManager& manager, const AxisMap axes[3],
                std::unordered_map<long, int>& assignments, std::vector<Model::HydroPropertySet>& properties,
                Model::CellPropertyMasks& masks) {
  const auto& oldAssignments = manager.materialData().getAllCellAssignments();
  const auto& oldProperties = manager.gridData().cellProperties();
  int newId = 0;
  for (int k = 0; k < axes[2].newCells(); ++k) {
    for (int j = 0; j < axes[1].newCells(); ++j) {
      for (int i = 0; i < axes[0].newCells(); ++i, ++newId) {
        const long oldId = axes[0].cell[i] +
            static_cast<long>(axes[0].oldCells) * (axes[1].cell[j] + static_cast<long>(axes[1].oldCells) * axes[2].cell[k]);
        if (const auto it = oldAssignments.find(oldId); it != oldAssignments.end() && it->second != 0) {
          assignments.emplace(newId, it->second);
        }
        if (oldId < static_cast<long>(oldProperties.size())) {
          properties[newId] = oldProperties[oldId];
        }
        const auto mask = manager.gridData().cellPropertyMask(oldId);
        if (mask.any()) masks.emplace(newId, mask);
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
// `dropped` receives the entries of `current` with no counterpart: all an undo step needs to keep of that side.
NodeSnapshot remappedNodes(const NodeSnapshot& current, const AxisMap axes[3],
                           const NodeSnapshot* restore = nullptr, const AxisMap back[3] = nullptr,
                           NodeSnapshot* dropped = nullptr) {
  const NodeMap newId(axes);
  const std::optional<NodeMap> backId = restore ? std::optional<NodeMap>(NodeMap(back)) : std::nullopt;
  NodeSnapshot next;
  for (const auto& [stressId, nodes] : current.bc) {
    for (const auto& [nodeId, bcId] : nodes) {
      if (const long id = newId(nodeId); id >= 0) {
        next.bc[stressId][id] = bcId;
      } else if (dropped) {
        dropped->bc[stressId][nodeId] = bcId;
      }
    }
  }
  for (const auto& [nodeId, state] : current.overrides) {
    if (const long id = newId(nodeId); id >= 0) {
      next.overrides[id] = state;
    } else if (dropped) {
      dropped->overrides[nodeId] = state;
    }
  }
  if (restore) {
    for (const auto& [stressId, nodes] : restore->bc) {
      for (const auto& [nodeId, bcId] : nodes) {
        if ((*backId)(nodeId) < 0) {
          next.bc[stressId][nodeId] = bcId;
        }
      }
    }
    for (const auto& [nodeId, state] : restore->overrides) {
      if ((*backId)(nodeId) < 0) {
        next.overrides[nodeId] = state;
      }
    }
  }
  return next;
}

double currentOrigin(const Model::GridData& grid, const int axis) {
  return axis == 0 ? grid.originX() : axis == 1 ? grid.originY() : grid.originZ();
}

int gridAxisIndex(const char direction) {
  return direction == 'X' ? 0 : direction == 'Y' ? 1 : direction == 'Z' ? 2 : -1;
}

const std::vector<unsigned char>& currentRefinement(const Model::GridData& grid, const int axis) {
  return axis == 0 ? grid.xRefinement() : axis == 1 ? grid.yRefinement() : grid.zRefinement();
}

const std::vector<double>& currentSpacing(const Model::GridData& grid, const int axis) {
  return axis == 0 ? grid.xSpacing() : axis == 1 ? grid.ySpacing() : grid.zSpacing();
}

void makeEditMaps(const Model::GridData& grid, const GridState& from, const GridState& to, AxisMap axes[3]) {
  for (int axis = 0; axis < 3; ++axis) {
    axes[axis] = makeRefinementNodeMap(currentOrigin(grid, axis), from.spacing[axis], to.spacing[axis],
                                      from.refinement[axis], to.refinement[axis]);
  }
}

} // namespace

struct PreparedGridEdit {
  explicit PreparedGridEdit(const Model::GridData& grid, const GridState& target)
    : spacing{target.spacing[0], target.spacing[1], target.spacing[2]},
      refinement{target.refinement[0], target.refinement[1], target.refinement[2]},
      mesh(GridBuilder::BuildRefinedGrid(spacing[0], spacing[1], spacing[2], refinement[0], refinement[1],
                                        refinement[2], grid.originX(), grid.originY(), grid.originZ())) {
    if (!mesh) {
      throw std::runtime_error("Could not rebuild the grid");
    }
  }

  void prepareRandomFields(ProjectManager& manager, const bool withCells) {
    const auto& grid = manager.gridData();
    if (spacing[0][0] == grid.xSpacing()[0] && spacing[1][0] == grid.ySpacing()[0] &&
        spacing[2][0] == grid.zSpacing()[0]) return;

    auto& materials = manager.materialData();
    Model::MaterialData regenerated;
    regenerated.clearMaterials();
    bool hasFields = false;
    for (const auto& material : materials.getAllMaterials()) {
      regenerated.directAddMaterial(material);
      if (material.isHomogeneous()) continue;
      for (int index = 0; index < Model::HYDRO_PROPERTY_COUNT; ++index) {
        const auto property = static_cast<Model::HydroProperty>(index);
        const auto& value = material.getProperty(property);
        if (!value.isRandom || value.variance <= 0.0 || material.isPropertyEstimated(property)) continue;
        if (!regenerated.generateRandomFieldForSingleProperty(
                material.id(), property, static_cast<int>(spacing[0].size()), static_cast<int>(spacing[1].size()),
                static_cast<int>(spacing[2].size()), spacing[0][0], spacing[1][0], spacing[2][0])) {
          throw std::runtime_error("Could not regenerate random field");
        }
        hasFields = true;
      }
    }
    if (!hasFields) return;

    if (!withCells) properties = grid.cellProperties();
    const auto& currentAssignments = withCells ? assignments : materials.getAllCellAssignments();
    const BaseCellMap baseCellId(refinement);
    const bool inverse = manager.modelSettings().modelType() == Model::ModelSettings::ModelType::Inverse;
    for (size_t cellId = 0; cellId < properties.size(); ++cellId) {
      const auto assignment = currentAssignments.find(static_cast<long>(cellId));
      if (assignment == currentAssignments.end()) continue;
      const int baseId = static_cast<int>(baseCellId(static_cast<long>(cellId)));
      const auto previous = materials.getCellProperties(baseId, assignment->second, inverse);
      const auto next = regenerated.getCellProperties(baseId, assignment->second, inverse);
      const auto manual = withCells
          ? (masks.contains(static_cast<long>(cellId)) ? masks.at(static_cast<long>(cellId)) : PropertyMask{})
          : grid.cellPropertyMask(static_cast<long>(cellId));
      for (int index = 0; index < Model::HYDRO_PROPERTY_COUNT; ++index) {
        auto& actual = properties[cellId].properties[index];
        if (!manual[index] && !actual.isRandom && actual.mean == previous.properties[index].mean &&
            sameProperty(actual, previous.properties[index])) {
          actual = next.properties[index];
        }
      }
    }
    randomFields = regenerated.saveRandomFields();
  }

  void commit(ProjectManager& manager, const bool withCells) noexcept {
    manager.gridData().applyGridGeometry(spacing, refinement, mesh);
    if (randomFields) {
      manager.materialData().restoreRandomFields(std::move(*randomFields));
      if (!withCells) manager.gridData().swapCellProperties(properties);
    }
    if (!withCells) return;
    manager.gridData().swapCellProperties(properties);
    manager.gridData().swapCellPropertyMasks(masks);
    manager.materialData().swapCellAssignments(assignments);
    auto& stresses = manager.stressData();
    for (const auto& stress : stresses.getAllStresses()) {
      auto& live = stresses.getStress(stress.id)->nodeBCAssignments;
      if (const auto it = nodes.bc.find(stress.id); it != nodes.bc.end()) {
        live.swap(it->second);
      } else {
        live.clear();
      }
    }
    manager.initialConditionData().swapNodeOverrides(nodes.overrides);
  }

  std::vector<double> spacing[3];
  std::vector<unsigned char> refinement[3];
  vtkSmartPointer<vtkUnstructuredGrid> mesh;
  std::vector<Model::HydroPropertySet> properties;
  Model::CellPropertyMasks masks;
  std::unordered_map<long, int> assignments;
  NodeSnapshot nodes;
  std::optional<Model::MaterialData::RandomFieldState> randomFields;
};

void ProjectUndoStack::recordGridEdit(std::unique_ptr<GridEditCommand> editCommand, PreparedGridEdit& edit,
                                      const size_t byteBudget) {
  auto& manager = *editCommand->manager_;
  const bool withCells = editCommand->after_.withCells;
  const bool wasClean = isClean();
  auto retained = editCommand->retainedSnapshotBytes();
  // Pushing discards pending redo entries, so count only applied grid commands.
  for (int i = 0; i < index(); ++i) {
    if (const auto* grid = dynamic_cast<const GridEditCommand*>(command(i))) {
      retained += grid->retainedSnapshotBytes();
    }
  }
  {
    const QSignalBlocker quiet(this);
    if (retained > byteBudget) {
      clear();
    }
    push(editCommand.get());
    editCommand.release();
    // The mesh commit cannot fail. Do it after the stack has recorded the command.
    edit.commit(manager, withCells);
  }
  publishGridStep(manager, withCells, wasClean);
}

bool ProjectManager::rebuildGrid() {
  if (!axisRepresentable(gridData_->originX(), gridData_->xSpacing(), gridData_->xRefinement()) ||
      !axisRepresentable(gridData_->originY(), gridData_->ySpacing(), gridData_->yRefinement()) ||
      !axisRepresentable(gridData_->originZ(), gridData_->zSpacing(), gridData_->zRefinement())) {
    return false;
  }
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

void GridState::restoreTo(ProjectManager& manager, NodeSnapshot& leavingNodes, const GridState* leaving) const {
  const auto& grid = manager.gridData();
  PreparedGridEdit edit(grid, *this);
  if (withCells) {
    const auto current = GridState::capture(manager, false);
    if (std::equal(std::begin(current.refinement), std::end(current.refinement), std::begin(refinement))) {
      edit.nodes = std::move(leavingNodes);
      leavingNodes = {}; // every entry carries over: nothing to keep
    } else {
      AxisMap axes[3];
      AxisMap back[3];
      makeEditMaps(grid, current, *this, axes);
      const bool hasRestoredNodes = !nodes.bc.empty() || !nodes.overrides.empty();
      if (hasRestoredNodes) {
        for (int axis = 0; axis < 3; ++axis) back[axis] = reverseNodeMap(axes[axis]);
      }
      NodeSnapshot dropped;
      edit.nodes = remappedNodes(leavingNodes, axes, hasRestoredNodes ? &nodes : nullptr, back, &dropped);
      leavingNodes = std::move(dropped);
    }
    for (const auto& run : materialAssignments) {
      for (long id = run.firstCell;; ++id) {
        edit.assignments.emplace(id, run.materialId);
        if (id == run.lastCell) break;
      }
    }
    edit.properties.resize(cellCount); // default values for cells without a material
    restoreProperties(manager, edit.assignments, edit.properties);
    for (const auto& cell : cellOverrides) {
      if (cell.explicitMask.any()) edit.masks.emplace(cell.cellId, cell.explicitMask);
    }
    if (leaving && leaving->withCells) {
      AxisMap axes[3];
      makeEditMaps(grid, *leaving, *this, axes);
      std::unordered_map<long, int> oldAssignments;
      for (const auto& run : leaving->materialAssignments)
        for (long id = run.firstCell; id <= run.lastCell; ++id) oldAssignments.emplace(id, run.materialId);
      const auto& live = grid.cellProperties();
      const BaseCellMap baseCellId(leaving->refinement);
      const bool inverse = manager.modelSettings().modelType() == Model::ModelSettings::ModelType::Inverse;
      int nextId = 0;
      for (int z = 0; z < axes[2].newCells(); ++z)
        for (int y = 0; y < axes[1].newCells(); ++y)
          for (int x = 0; x < axes[0].newCells(); ++x, ++nextId) {
            const long oldId = axes[0].cell[x] + static_cast<long>(axes[0].oldCells) *
                (axes[1].cell[y] + static_cast<long>(axes[1].oldCells) * axes[2].cell[z]);
            Model::HydroPropertySet previous;
            if (const auto assigned = oldAssignments.find(oldId); assigned != oldAssignments.end())
              refreshAssignedCellProperties(previous, manager.materialData(), static_cast<int>(baseCellId(oldId)),
                                            assigned->second, inverse);
            const auto override = std::lower_bound(leaving->cellOverrides.begin(), leaving->cellOverrides.end(), oldId,
                [](const GridState::CellOverride& entry, long id) { return entry.cellId < id; });
            PropertyMask previousMask;
            if (override != leaving->cellOverrides.end() && override->cellId == oldId)
              for (int property = 0; property < Model::HYDRO_PROPERTY_COUNT; ++property) {
                if (override->manual[property]) previous.properties[property] = override->values.properties[property];
                previousMask[property] = override->explicitMask[property];
              }
            const auto liveMask = grid.cellPropertyMask(oldId);
            auto nextMask = edit.masks.contains(nextId) ? edit.masks.at(nextId) : PropertyMask{};
            for (int property = 0; property < Model::HYDRO_PROPERTY_COUNT; ++property) {
              if (!sameProperty(live[oldId].properties[property], previous.properties[property]) ||
                  liveMask[property] != previousMask[property]) {
                edit.properties[nextId].properties[property] = live[oldId].properties[property];
                nextMask[property] = liveMask[property];
              }
            }
            if (nextMask.any()) edit.masks[nextId] = nextMask;
            else edit.masks.erase(nextId);
          }
    }
  }
  edit.prepareRandomFields(manager, withCells);
  if (manager.gridEditCommitProbe_) manager.gridEditCommitProbe_();
  edit.commit(manager, withCells);
}

NodeSnapshot ProjectManager::nodeSnapshot() const {
  NodeSnapshot snapshot;
  for (const auto& stress : stressData_->getAllStresses()) {
    if (!stress.nodeBCAssignments.empty()) {
      snapshot.bc[stress.id] = stress.nodeBCAssignments;
    }
  }
  snapshot.overrides = initialConditionData_.serialize().nodeOverrides;
  return snapshot;
}

void ProjectManager::notifyGridEdit(const bool withCells) {
  emit gridChanged(!withCells);
  emit gridData_->cellPropertiesChanged();
  if (withCells) {
    emit materialAssignmentsChanged();
  }
  emit bcAssignmentsChanged();
}

bool ProjectManager::refineGridCells(const char direction, const int start, const int end,
                                     const unsigned char level) try {
  const int axis = gridAxisIndex(direction);
  if (!gridData_->isInitialized() || axis < 0 || level < 2 || level > kMaxRefinementLevel) {
    return false;
  }
  const auto& spacing = currentSpacing(*gridData_, axis);
  if (start < 0 || end >= static_cast<int>(spacing.size()) || start > end) {
    return false;
  }
  std::vector<unsigned char> levels(spacing.size(), 1);
  std::fill(levels.begin() + start, levels.begin() + end + 1, level);
  return editGridAxis(direction, spacing, levels, true).accepted();
} catch (...) {
  return false;
}

bool ProjectManager::setGridSpacing(const char direction, const std::vector<double>& spacing) try {
  return applyAxisEdit(direction, spacing, std::vector<unsigned char>(spacing.size(), 1));
} catch (...) {
  return false;
}

bool ProjectManager::applyAxisEdit(const char direction, const std::vector<double>& spacing,
                                   const std::vector<unsigned char>& levels) try {
  return editGridAxis(direction, spacing, levels, false).accepted();
} catch (...) {
  return false;
}

GridAxisEditResult ProjectManager::applyDisplayedAxisEdit(const char direction, const std::vector<double>& spacing,
                                                         const std::vector<int>& subdivisions) try {
  const int axis = gridAxisIndex(direction);
  if (!gridData_->isInitialized() || axis < 0 || subdivisions.size() != spacing.size() ||
      spacing.size() != currentSpacing(*gridData_, axis).size()) {
    return {};
  }
  const auto& splits = currentRefinement(*gridData_, axis);
  std::vector<unsigned char> levels(subdivisions.size(), 1);
  for (size_t layer = 0; layer < subdivisions.size(); ++layer) {
    const int requested = subdivisions[layer];
    const int stored = layer < splits.size() ? std::max<int>(1, splits[layer]) : 1;
    // Loaded projects can have subdivisions above the current editing limit.
    if (requested == stored) continue;
    if (requested == 1) {
      return {GridAxisEditStatus::CannotRemoveRefinement, static_cast<int>(layer)};
    }
    if (requested < 2 || requested > kMaxRefinementLevel) {
      return {GridAxisEditStatus::InvalidSubdivision, static_cast<int>(layer)};
    }
    levels[layer] = static_cast<unsigned char>(requested);
  }
  return editGridAxis(direction, spacing, levels, false);
} catch (...) {
  return {};
}

GridAxisEditResult ProjectManager::editGridAxis(const char direction, const std::vector<double>& spacing,
                                                const std::vector<unsigned char>& levels, const bool refinementOnly) {
  const int axis = gridAxisIndex(direction);
  const auto& grid = *gridData_;
  const int cells[3] = {grid.nx(), grid.ny(), grid.nz()};
  if (!grid.isInitialized() || axis < 0 || spacing.size() != static_cast<size_t>(cells[axis]) ||
      levels.size() != spacing.size()) {
    return {};
  }
  for (size_t layer = 0; layer < spacing.size(); ++layer) {
    if (!validSize(spacing[layer])) {
      return {GridAxisEditStatus::InvalidSize, static_cast<int>(layer)};
    }
    if (levels[layer] < 1 || levels[layer] > kMaxRefinementLevel) {
      return {GridAxisEditStatus::InvalidSubdivision, static_cast<int>(layer)};
    }
  }

  auto after = GridState::capture(*this, false);
  auto& splits = after.refinement[axis];
  for (size_t layer = 0; layer < levels.size(); ++layer) {
    if (levels[layer] > 1) splits[layer] = levels[layer];
  }
  const bool refines = splits != currentRefinement(grid, axis);
  std::int64_t count = 0;
  if (refines) {
    std::int64_t refined[3]{};
    for (int i = 0; i < 3; ++i) {
      const auto& levels = after.refinement[i];
      refined[i] = std::accumulate(levels.begin(), levels.end(), std::int64_t{0},
          [](const std::int64_t sum, const unsigned char level) { return sum + std::max<int>(1, level); });
    }
    if (!gridWithinSizeLimit(refined[0], refined[1], refined[2], true)) {
      return {GridAxisEditStatus::SizeLimitExceeded};
    }
    count = refined[0] * refined[1] * refined[2];
  }
  if (!axisRepresentable(currentOrigin(grid, axis), spacing, splits)) {
    return {GridAxisEditStatus::UnrepresentableCoordinates};
  }
  const bool spacingChanged = spacing != currentSpacing(grid, axis);
  if (!refines && !spacingChanged) {
    return {GridAxisEditStatus::Unchanged};
  }

  auto before = GridState::capture(*this, refines);
  after.spacing[axis] = spacing;
  after.withCells = refines;
  PreparedGridEdit edit(grid, after);
  if (refines) {
    AxisMap axes[3];
    makeEditMaps(grid, before, after, axes);
    if (edit.mesh->GetNumberOfCells() != count) {
      return {};
    }
    edit.properties.resize(static_cast<size_t>(count));
    remapCells(*this, axes, edit.assignments, edit.properties, edit.masks);
    // The command keeps only what this edit drops; after.nodes stays empty until undo fills it with the
    // entries that undo drops (redo can only follow an undo).
    NodeSnapshot dropped;
    edit.nodes = remappedNodes(before.nodes, axes, nullptr, nullptr, &dropped);
    before.nodes = std::move(dropped);
    after.captureCells(*this, edit.properties, edit.assignments, edit.masks);
  }
  edit.prepareRandomFields(*this, refines);

  const auto title = refinementOnly ? QString("Refine %1 layers") : QString("Change %1 spacing");
  auto command = std::make_unique<GridEditCommand>(title.arg(direction), std::move(before), std::move(after), this);
  if (gridEditCommitProbe_) gridEditCommitProbe_();
  undoStack_->recordGridEdit(std::move(command), edit, undoByteBudget_);
  return {GridAxisEditStatus::Applied, -1, spacingChanged, refines};
}

} // namespace Module
