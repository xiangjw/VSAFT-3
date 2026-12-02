#include "ProjectManager.h"
#include "AxisCoordinates.h"
#include "GridBuilder.h"
#include "GridCounts.h"
#include "GridData.h"
#include "MaterialData.h"
#include "BaseCellMap.h"
#include "CellProvenance.h"
#include "ModelSettings.h"
#include "StressData.h"
#include "GridEditLifecycle.h"
#include "ReplaceableState.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <QSignalBlocker>
#include <vtkUnstructuredGrid.h>

using Model::GridData;
using Model::GridBuilder;

namespace Module {

template <typename Visit>
static void forEachMaterialAssignment(const std::vector<GridState::MaterialRun>& runs, Visit visit) {
  for (const auto& run : runs) {
    for (long id = run.firstCell;; ++id) {
      visit(id, run.materialId);
      if (id == run.lastCell) break;
    }
  }
}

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
  state.randomFields = manager.materialData().saveRandomFields();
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
  const bool inverse = isInverseModel(manager.modelSettings());
  const Model::BaseCellMap baseCellId(refinement);
  const auto& materials = manager.materialData();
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
    const auto manual = overriddenProperties(actual, explicitMask, materials, static_cast<int>(baseCellId(cellId)),
                                             materialId, inverse);
    const bool differs = materialId == 0
        ? explicitMask.any() || !sameProperties(actual, Model::HydroPropertySet{})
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

static PropertyMask reconstructSavedCell(Model::HydroPropertySet& values, const Model::MaterialData& materials,
                                         int baseCellId, int materialId, bool inverse,
                                         const GridState::CellOverride* saved) {
  applyBaseProperties(values, materials, baseCellId, materialId, inverse);
  if (!saved) return {};
  restoreOverrides(values, saved->values, saved->manual);
  return saved->explicitMask;
}

void GridState::restoreProperties(const ProjectManager& manager, const std::unordered_map<long, int>& assignments,
                                  const std::span<Model::HydroPropertySet> properties,
                                  Model::CellPropertyMasks& masks) const {
  const bool inverse = isInverseModel(manager.modelSettings());
  const Model::BaseCellMap baseCellId(refinement);
  auto saved = cellOverrides.begin();
  for (int cellId = 0; cellId < cellCount; ++cellId) {
    const auto assigned = assignments.find(cellId);
    const int materialId = assigned == assignments.end() ? 0 : assigned->second;
    const auto* override = saved != cellOverrides.end() && saved->cellId == cellId ? &*saved++ : nullptr;
    if (materialId == 0 && !override) continue;
    const auto mask = reconstructSavedCell(properties[cellId], manager.materialData(),
                                           materialId == 0 ? 0 : static_cast<int>(baseCellId(cellId)),
                                           materialId, inverse, override);
    if (mask.any()) masks.emplace(cellId, mask);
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
    if (state->randomFields) bytes += state->randomFields->retainedBytes();
  }
  return bytes;
}

void GridEditCommand::restore(const bool forward) {
  auto& leaving = forward ? before_ : after_;
  const auto& target = forward ? after_ : before_;
  // Off-history node edits can add data that only exists on the side being left.
  leaving.randomFields = manager_->materialData().saveRandomFields(); // the edit's own fields, not the pre-edit ones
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
// A cell size must be finite and positive: inf or NaN would build infinite coordinates.
bool validSize(const double size) { return std::isfinite(size) && size > 0.0; }
} // namespace

// ========== Grid Operations ==========

bool ProjectManager::createNewGrid(const int nx, const int ny, const int nz, const double dx, const double dy,
                                   const double dz) try {
  // Check the dimensions before allocating spacing vectors.
  if (!checkedGridProduct({nx, ny, nz}, kInteractiveGridSizeLimit)) {
    return false;
  }
  return createVariableGrid(std::vector<double>(nx, dx), std::vector<double>(ny, dy), std::vector<double>(nz, dz));
} catch (const std::bad_alloc&) {
  return false;
}

bool ProjectManager::createVariableGrid(const std::vector<double>& xSpacing, const std::vector<double>& ySpacing,
                                        const std::vector<double>& zSpacing, const double originX,
                                        const double originY, const double originZ) try {
  // Match the load limit so a newly created grid can be reopened.
  if (!checkedGridProduct({std::ssize(xSpacing), std::ssize(ySpacing), std::ssize(zSpacing)}, kInteractiveGridSizeLimit) ||
      !std::ranges::all_of(xSpacing, validSize) || !std::ranges::all_of(ySpacing, validSize) ||
      !std::ranges::all_of(zSpacing, validSize)) {
    return false;
  }
  const auto x = Model::axisCoordinates(originX, xSpacing);
  const auto y = Model::axisCoordinates(originY, ySpacing);
  const auto z = Model::axisCoordinates(originZ, zSpacing);
  if (!Model::axisRepresentable(x) || !Model::axisRepresentable(y) || !Model::axisRepresentable(z)) {
    return false;
  }
  auto grid = GridBuilder::BuildHexGridFromCoordinates(x, y, z);
  if (!grid) {
    return false;
  }
  replaceGrid(grid, xSpacing, ySpacing, zSpacing, originX, originY, originZ);
  return true;
} catch (const std::bad_alloc&) {
  return false;
}

namespace {

// What a replacement grid starts with: every cell on the default Material at its means, no overrides, no BC
// assignments, no random fields.
ReplaceableState prepareReplacementState(const int totalCells, const Model::MaterialData& materials,
                                         const bool inverse) {
  ReplaceableState state;
  state.randomFields.emplace(); // the old fields describe a different mesh
  state.properties.assign(totalCells, {}); // default values for cells without a material
  const auto* material = materials.getMaterial(Model::MaterialData::kDefaultMaterialId);
  if (!material) return state;

  Model::MaterialData freshMaterials;
  freshMaterials.directAddMaterial(*material);
  const auto properties = freshMaterials.getCellProperties(0, material->id(), inverse);
  state.properties.assign(totalCells, properties);
  state.assignments.reserve(totalCells);
  for (int cellId = 0; cellId < totalCells; ++cellId) state.assignments.emplace(cellId, material->id());
  return state;
}

} // namespace

void ProjectManager::replaceGrid(const vtkSmartPointer<vtkUnstructuredGrid>& grid,
                                 const std::vector<double>& xSpacing, const std::vector<double>& ySpacing,
                                 const std::vector<double>& zSpacing, const double originX, const double originY,
                                 const double originZ) {
  GridData replacement;
  replacement.initialize(static_cast<int>(xSpacing.size()), static_cast<int>(ySpacing.size()),
                         static_cast<int>(zSpacing.size()), xSpacing, ySpacing, zSpacing);
  replacement.setOrigin(originX, originY, originZ);
  replacement.setGrid(grid);
  auto state = prepareReplacementState(replacement.totalCells(), *materialData_, isInverseModel(modelSettings_));
  if (gridEditCommitProbe_) gridEditCommitProbe_();

  // Publish the history reset only after the entire project describes the replacement.
  const DirtyBatch batch(*this);
  gridData_->swapData(replacement);
  applyReplaceableState(*this, state, true);
  markDirty();
  undoStack_->clear();

  if (!state.nodes.overrides.empty()) emit initialConditionData_.initialConditionsChanged();
  emit materialAssignmentsChanged();
  emit bcAssignmentsChanged();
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
  std::vector<int> cell; // target cell -> source cell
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
AxisMap makeRefinementNodeMap(const std::vector<double>& oldCoords, const std::vector<double>& newCoords,
                              const std::vector<unsigned char>& from,
                              const std::vector<unsigned char>& to) {
  const auto oldCounts = layerCounts(from);
  const auto newCounts = layerCounts(to);
  AxisMap map = makeAxisMap(oldCounts, newCounts);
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

// Visit target cells in X-fastest order, using the directional maps to find their sources.
template <typename Visit>
void forEachMappedCell(const AxisMap (&axes)[3], Visit visit) {
  const long sourceNx = axes[0].oldCells;
  const long sourceNy = axes[1].oldCells;
  long targetId = 0;
  for (int z = 0; z < axes[2].newCells(); ++z) {
    for (int y = 0; y < axes[1].newCells(); ++y) {
      for (int x = 0; x < axes[0].newCells(); ++x, ++targetId) {
        const long sourceId = axes[0].cell[x] + sourceNx * (axes[1].cell[y] + sourceNy * axes[2].cell[z]);
        visit(targetId, sourceId);
      }
    }
  }
}

// Cells keep both the assignment and the properties of the old cell they came from.
void remapCells(const ProjectManager& manager, const AxisMap (&axes)[3],
                std::unordered_map<long, int>& assignments, std::vector<Model::HydroPropertySet>& properties,
                Model::CellPropertyMasks& masks) {
  const auto& oldAssignments = manager.materialData().getAllCellAssignments();
  const auto& oldProperties = manager.gridData().cellProperties();
  forEachMappedCell(axes, [&](long targetId, long sourceId) {
    if (const auto it = oldAssignments.find(sourceId); it != oldAssignments.end() && it->second != 0) {
      assignments.emplace(targetId, it->second);
    }
    if (sourceId < static_cast<long>(oldProperties.size())) {
      properties[targetId] = oldProperties[sourceId];
    }
    const auto mask = manager.gridData().cellPropertyMask(sourceId);
    if (mask.any()) masks.emplace(targetId, mask);
  });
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

NodeSnapshot transferNodeHistory(NodeSnapshot& current, const NodeSnapshot& restore, const AxisMap axes[3]) {
  const NodeMap newId(axes);
  NodeSnapshot next;
  NodeSnapshot dropped;
  for (const auto& [stressId, nodes] : current.bc) {
    for (const auto& [nodeId, bcId] : nodes) {
      if (const long id = newId(nodeId); id >= 0) {
        next.bc[stressId][id] = bcId;
      } else {
        dropped.bc[stressId][nodeId] = bcId;
      }
    }
  }
  for (const auto& [nodeId, state] : current.overrides) {
    if (const long id = newId(nodeId); id >= 0) {
      next.overrides[id] = state;
    } else {
      dropped.overrides[nodeId] = state;
    }
  }
  if (!restore.bc.empty() || !restore.overrides.empty()) {
    AxisMap back[3];
    for (int axis = 0; axis < 3; ++axis) back[axis] = reverseNodeMap(axes[axis]);
    const NodeMap backId(back);
    for (const auto& [stressId, nodes] : restore.bc) {
      for (const auto& [nodeId, bcId] : nodes) {
        if (backId(nodeId) < 0) {
          next.bc[stressId][nodeId] = bcId;
        }
      }
    }
    for (const auto& [nodeId, state] : restore.overrides) {
      if (backId(nodeId) < 0) {
        next.overrides[nodeId] = state;
      }
    }
  }
  current = std::move(dropped);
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

using GridCoordinates = std::array<std::vector<double>, 3>;

std::vector<double> coordinatesForAxis(const Model::GridData& grid, const GridState& state, const int axis) {
  return Model::axisCoordinates(currentOrigin(grid, axis), state.spacing[axis], state.refinement[axis]);
}

void makeEditMaps(const Model::GridData& grid, const GridState& from, const GridState& to,
                  const GridCoordinates& targetCoords, AxisMap axes[3]) {
  for (int axis = 0; axis < 3; ++axis) {
    axes[axis] = makeRefinementNodeMap(coordinatesForAxis(grid, from, axis), targetCoords[axis],
                                      from.refinement[axis], to.refinement[axis]);
  }
}

} // namespace

void applyReplaceableState(ProjectManager& manager, ReplaceableState& state, const bool withCells) noexcept {
  const bool hasFields = state.randomFields.has_value();
  if (hasFields) manager.materialData().restoreRandomFields(std::move(*state.randomFields));
  if (!withCells) {
    if (hasFields) manager.gridData().swapCellProperties(state.properties); // regenerated by the fields
    return;
  }
  manager.gridData().swapCellProperties(state.properties);
  manager.gridData().swapCellPropertyMasks(state.masks);
  manager.materialData().swapCellAssignments(state.assignments);
  auto& stresses = manager.stressData();
  for (const auto& stress : stresses.getAllStresses()) {
    auto& live = stresses.getStress(stress.id)->nodeBCAssignments;
    if (const auto it = state.nodes.bc.find(stress.id); it != state.nodes.bc.end()) {
      live.swap(it->second);
    } else {
      live.clear();
    }
  }
  manager.initialConditionData().swapNodeOverrides(state.nodes.overrides);
}

struct PreparedGridEdit : ReplaceableState {
  PreparedGridEdit(const GridState& target, const GridCoordinates& coords)
    : spacing{target.spacing[0], target.spacing[1], target.spacing[2]},
      refinement{target.refinement[0], target.refinement[1], target.refinement[2]},
      mesh(GridBuilder::BuildHexGridFromCoordinates(coords[0], coords[1], coords[2])) {
    if (!mesh) {
      throw std::runtime_error("Could not rebuild the grid");
    }
  }

  // saved: the fields the target state had (undo/redo); they replace regeneration from seeds, which cannot
  // reproduce imported or edited fields.
  void prepareRandomFields(ProjectManager& manager, const bool withCells,
                           const Model::MaterialData::RandomFieldState* saved = nullptr) {
    const auto& grid = manager.gridData();
    if (spacing[0][0] == grid.xSpacing()[0] && spacing[1][0] == grid.ySpacing()[0] &&
        spacing[2][0] == grid.zSpacing()[0]) return;

    auto& materials = manager.materialData();
    Model::MaterialData regenerated;
    regenerated.clearMaterials();
    bool hasFields = false;
    if (saved) {
      regenerated.restoreRandomFields(*saved);
      hasFields = true;
    }
    for (const auto& material : materials.getAllMaterials()) {
      regenerated.directAddMaterial(material);
      if (saved || material.isHomogeneous()) continue;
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
    const Model::BaseCellMap baseCellId(refinement);
    const bool inverse = isInverseModel(manager.modelSettings());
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
        if (!manual[index] && !actual.isRandom && sameProperty(actual, previous.properties[index])) {
          actual = next.properties[index];
        }
      }
    }
    randomFields = regenerated.saveRandomFields();
  }

  void commit(ProjectManager& manager, const bool withCells) noexcept {
    manager.gridData().applyGridGeometry(spacing, refinement, mesh);
    applyReplaceableState(manager, *this, withCells);
  }

  std::vector<double> spacing[3];
  std::vector<unsigned char> refinement[3];
  vtkSmartPointer<vtkUnstructuredGrid> mesh;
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

vtkUnstructuredGrid* ProjectManager::meshForDisplay() {
  if (!gridData_->isValid()) return nullptr;
  auto* mesh = gridData_->grid();
  if (mesh && mesh->GetNumberOfCells() == gridData_->getTotalCellsWithRefinement()) return mesh;
  return rebuildGrid() ? gridData_->grid() : nullptr;
}

bool ProjectManager::rebuildGrid() {
  const auto x = Model::axisCoordinates(gridData_->originX(), gridData_->xSpacing(), gridData_->xRefinement());
  const auto y = Model::axisCoordinates(gridData_->originY(), gridData_->ySpacing(), gridData_->yRefinement());
  const auto z = Model::axisCoordinates(gridData_->originZ(), gridData_->zSpacing(), gridData_->zRefinement());
  if (!Model::axisRepresentable(x) || !Model::axisRepresentable(y) || !Model::axisRepresentable(z)) {
    return false;
  }
  auto grid = GridBuilder::BuildHexGridFromCoordinates(x, y, z);
  if (!grid) {
    return false;
  }
  gridData_->setGrid(grid);
  return true;
}

void GridState::restoreTo(ProjectManager& manager, NodeSnapshot& leavingNodes, const GridState* leaving) const {
  const auto& grid = manager.gridData();
  const GridCoordinates targetCoords{coordinatesForAxis(grid, *this, 0), coordinatesForAxis(grid, *this, 1),
                                     coordinatesForAxis(grid, *this, 2)};
  PreparedGridEdit edit(*this, targetCoords);
  if (withCells) {
    const auto current = GridState::capture(manager, false);
    if (std::equal(std::begin(current.refinement), std::end(current.refinement), std::begin(refinement))) {
      edit.nodes = std::move(leavingNodes);
      leavingNodes = {}; // every entry carries over: nothing to keep
    } else {
      AxisMap axes[3];
      makeEditMaps(grid, current, *this, targetCoords, axes);
      edit.nodes = transferNodeHistory(leavingNodes, nodes, axes);
    }
    forEachMaterialAssignment(materialAssignments, [&](long id, int materialId) {
      edit.assignments.emplace(id, materialId);
    });
    edit.properties.resize(cellCount); // default values for cells without a material
    restoreProperties(manager, edit.assignments, edit.properties, edit.masks);
    if (leaving && leaving->withCells) {
      AxisMap axes[3];
      makeEditMaps(grid, *leaving, *this, targetCoords, axes);
      std::unordered_map<long, int> oldAssignments;
      forEachMaterialAssignment(leaving->materialAssignments, [&](long id, int materialId) {
        oldAssignments.emplace(id, materialId);
      });
      const auto& live = grid.cellProperties();
      const Model::BaseCellMap baseCellId(leaving->refinement);
      const bool inverse = isInverseModel(manager.modelSettings());
      forEachMappedCell(axes, [&](long targetId, long sourceId) {
        Model::HydroPropertySet previous;
        const auto assigned = oldAssignments.find(sourceId);
        const int materialId = assigned == oldAssignments.end() ? 0 : assigned->second;
        const auto override = std::lower_bound(leaving->cellOverrides.begin(), leaving->cellOverrides.end(), sourceId,
            [](const GridState::CellOverride& entry, long id) { return entry.cellId < id; });
        const auto previousMask = reconstructSavedCell(
            previous, manager.materialData(), materialId == 0 ? 0 : static_cast<int>(baseCellId(sourceId)),
            materialId, inverse,
            override != leaving->cellOverrides.end() && override->cellId == sourceId ? &*override : nullptr);
        const auto liveMask = grid.cellPropertyMask(sourceId);
        const auto targetOverride = edit.masks.find(targetId);
        auto nextMask = targetOverride == edit.masks.end() ? PropertyMask{} : targetOverride->second;
        for (int property = 0; property < Model::HYDRO_PROPERTY_COUNT; ++property) {
          if (!sameProperty(live[sourceId].properties[property], previous.properties[property]) ||
              liveMask[property] != previousMask[property]) {
            edit.properties[targetId].properties[property] = live[sourceId].properties[property];
            nextMask[property] = liveMask[property];
          }
        }
        if (nextMask.any()) edit.masks[targetId] = nextMask;
        else edit.masks.erase(targetId);
      });
    }
  }
  edit.prepareRandomFields(manager, withCells, randomFields ? &*randomFields : nullptr);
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
  std::vector<int> levels(spacing.size(), 1);
  std::fill(levels.begin() + start, levels.begin() + end + 1, level);
  return editGridAxis(direction, spacing, levels, AxisEditRequest::RefinementOnly).accepted();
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
  return editGridAxis(direction, spacing, {levels.begin(), levels.end()}, AxisEditRequest::Direct).accepted();
} catch (...) {
  return false;
}

GridAxisEditResult ProjectManager::applyDisplayedAxisEdit(const char direction, const std::vector<double>& spacing,
                                                         const std::vector<int>& subdivisions) try {
  return editGridAxis(direction, spacing, subdivisions, AxisEditRequest::Displayed);
} catch (...) {
  return {};
}

GridAxisEditResult ProjectManager::editGridAxis(const char direction, const std::vector<double>& spacing,
                                                const std::vector<int>& subdivisions, const AxisEditRequest request) {
  const int axis = gridAxisIndex(direction);
  const auto& grid = *gridData_;
  const std::array<int, 3> cells{grid.nx(), grid.ny(), grid.nz()};
  if (!grid.isInitialized() || axis < 0 || spacing.size() != static_cast<size_t>(cells[axis]) ||
      subdivisions.size() != spacing.size()) {
    return {};
  }
  const bool displayed = request == AxisEditRequest::Displayed;
  const auto& storedSplits = currentRefinement(grid, axis);
  auto targetSplits = storedSplits;
  for (size_t layer = 0; layer < spacing.size(); ++layer) {
    if (!displayed && !validSize(spacing[layer])) {
      return {GridAxisEditStatus::InvalidSize, static_cast<int>(layer)};
    }
    const int requested = subdivisions[layer];
    if (displayed) {
      // An unchanged loaded count may exceed the interactive editing limit.
      if (requested == std::max<int>(1, storedSplits[layer])) continue;
      if (requested == 1) {
        return {GridAxisEditStatus::CannotRemoveRefinement, static_cast<int>(layer)};
      }
    } else if (requested == 1) {
      continue;
    }
    if (requested < 2 || requested > kMaxRefinementLevel) {
      return {GridAxisEditStatus::InvalidSubdivision, static_cast<int>(layer)};
    }
    targetSplits[layer] = static_cast<unsigned char>(requested);
  }
  if (displayed) {
    // The editor reports subdivision errors before checking any spacing.
    for (size_t layer = 0; layer < spacing.size(); ++layer) {
      if (!validSize(spacing[layer])) {
        return {GridAxisEditStatus::InvalidSize, static_cast<int>(layer)};
      }
    }
  }

  auto after = GridState::capture(*this, false);
  const bool refines = targetSplits != storedSplits;
  after.refinement[axis] = std::move(targetSplits);
  std::int64_t count = 0;
  if (refines) {
    const auto counts = checkedRefinedGridCounts(
        cells, {after.refinement[0], after.refinement[1], after.refinement[2]}, kInteractiveGridSizeLimit);
    if (!counts) {
      return {GridAxisEditStatus::SizeLimitExceeded};
    }
    count = counts->cells;
  }
  GridCoordinates targetCoords;
  targetCoords[axis] = Model::axisCoordinates(currentOrigin(grid, axis), spacing, after.refinement[axis]);
  if (!Model::axisRepresentable(targetCoords[axis])) {
    return {GridAxisEditStatus::UnrepresentableCoordinates};
  }
  const bool spacingChanged = spacing != currentSpacing(grid, axis);
  if (!refines && !spacingChanged) {
    return {GridAxisEditStatus::Unchanged};
  }

  auto before = GridState::capture(*this, refines);
  after.spacing[axis] = spacing;
  after.withCells = refines;
  for (int other = 0; other < 3; ++other) {
    if (other != axis) targetCoords[other] = coordinatesForAxis(grid, after, other);
  }
  PreparedGridEdit edit(after, targetCoords);
  if (refines) {
    AxisMap axes[3];
    makeEditMaps(grid, before, after, targetCoords, axes);
    if (edit.mesh->GetNumberOfCells() != count) {
      return {};
    }
    edit.properties.resize(static_cast<size_t>(count));
    remapCells(*this, axes, edit.assignments, edit.properties, edit.masks);
    // The command keeps only what this edit drops; after.nodes stays empty until undo fills it with the
    // entries that undo drops (redo can only follow an undo).
    edit.nodes = transferNodeHistory(before.nodes, after.nodes, axes);
    after.captureCells(*this, edit.properties, edit.assignments, edit.masks);
  }
  edit.prepareRandomFields(*this, refines);

  const auto title = request == AxisEditRequest::RefinementOnly ? QString("Refine %1 layers") : QString("Change %1 spacing");
  auto command = std::make_unique<GridEditCommand>(title.arg(direction), std::move(before), std::move(after), this);
  if (gridEditCommitProbe_) gridEditCommitProbe_();
  undoStack_->recordGridEdit(std::move(command), edit, undoByteBudget_);
  return {GridAxisEditStatus::Applied, -1, spacingChanged, refines};
}

} // namespace Module
