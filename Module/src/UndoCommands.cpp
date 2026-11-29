#include <bit>
#include <cstdint>
#include <algorithm>
#include "CellPropertyRefresh.h"
#include "UndoCommands.h"
#include "ProjectManager.h"
#include "MaterialDefinition.h"
#include "BoundaryConditionData.h"
#include "MaterialData.h"
#include "StressData.h"
#include "Stress.h"
#include "GridData.h"
#include <QSignalBlocker>

namespace Module {

namespace {

// Compare the fields individually so padding and the representation of an empty optional are irrelevant.
bool sameProperty(const Model::RandomValue& a, const Model::RandomValue& b) {
  const auto bits = [](double value) { return std::bit_cast<std::uint64_t>(value); };
  return a.isRandom == b.isRandom && bits(a.mean) == bits(b.mean) && bits(a.variance) == bits(b.variance) &&
         a.seed == b.seed && a.covarianceType == b.covarianceType && a.property == b.property &&
         bits(a.correlationScaleX) == bits(b.correlationScaleX) &&
         bits(a.correlationScaleY) == bits(b.correlationScaleY) &&
         bits(a.correlationScaleZ) == bits(b.correlationScaleZ);
}

// Undo restores what a command changed, not later material-definition edits. A cell's properties come back
// as: the current material definition, except the properties set by hand on that cell (saved value differed
// from the material's value when the snapshot was taken), which come back as saved. A cell with no material
// has no definition to follow, so it keeps everything saved.
PropertyMask manualMask(const Model::HydroPropertySet& saved, const Model::MaterialData& materials,
                        const bool inverse, const long cellId, const int materialId) {
  PropertyMask mask;
  if (materialId == 0) {
    return mask.set();
  }
  const auto derived = materials.getCellProperties(static_cast<int>(cellId), materialId, inverse);
  for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
    const auto& actual = saved.properties[i];
    const auto& expected = derived.properties[i];
    mask[i] = actual.mean != expected.mean || !sameProperty(actual, expected);
  }
  return mask;
}

Model::HydroPropertySet restoredProperties(const Model::HydroPropertySet& saved, const PropertyMask& mask,
                                           const Model::MaterialData& materials, const bool inverse,
                                           const long cellId, const int materialId) {
  if (materialId == 0) {
    return saved;
  }
  auto props = materials.getCellProperties(static_cast<int>(cellId), materialId, inverse);
  for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
    if (mask[i]) {
      props.properties[i] = saved.properties[i];
    }
  }
  return props;
}

// A refined child inherits its parent's sample, and random fields are generated on the base grid, so the
// material-derived value of a child is its base cell's. The manual-override mask and the restore must both use
// the base cell id: comparing against the child's own numeric id reads another cell's field value and would
// make the inherited sample look hand-set, so redo would restore it even after the material changed.
//
// Known limitation (accepted): the manual-override mask is a snapshot-time heuristic. A grid redo can restore an
// obsolete manual per-cell value if the material was edited after the snapshot.
//
// Built once per capture/restore: the per-axis refined-index -> base-layer tables make each lookup O(1).
class BaseCellMap {
public:
  explicit BaseCellMap(const std::vector<unsigned char> refinement[3]) {
    for (int axis = 0; axis < 3; ++axis) {
      if (refinement[axis].empty()) {
        return; // identity
      }
    }
    for (int axis = 0; axis < 3; ++axis) {
      for (size_t layer = 0; layer < refinement[axis].size(); ++layer) {
        const int level = std::max<int>(1, refinement[axis][layer]);
        identity_ = identity_ && level == 1;
        base_[axis].insert(base_[axis].end(), level, static_cast<long>(layer));
      }
      baseCount_[axis] = static_cast<long>(refinement[axis].size());
    }
  }

  long operator()(const long cellId) const {
    if (identity_) {
      return cellId;
    }
    const long nx = static_cast<long>(base_[0].size());
    const long ny = static_cast<long>(base_[1].size());
    return base_[0][cellId % nx] +
           baseCount_[0] * (base_[1][cellId / nx % ny] + baseCount_[1] * base_[2][cellId / nx / ny]);
  }

private:
  bool identity_{true};
  std::vector<long> base_[3]; // refined index along the axis -> base layer index
  long baseCount_[3]{};
};

bool isInverse(const ProjectManager& manager) {
  return manager.modelSettings().modelType() == Model::ModelSettings::ModelType::Inverse;
}

} // namespace

// ============================================================================
// AssignMaterialCommand
// ============================================================================

AssignMaterialCommand::AssignMaterialCommand(const std::vector<long>& cellIds,
                                             const int newMaterialId,
                                             ProjectManager* manager,
                                             QUndoCommand* parent)
  : QUndoCommand(parent)
    , cellIds_(cellIds)
    , newMaterialId_(newMaterialId)
    , manager_(manager) {

  setText(QString("Assign Material to %1 cells").arg(cellIds_.size()));
}

void AssignMaterialCommand::undo() {
  // Restore old assignments; the per-cell call does not signal, one signal is emitted below
  auto& materials = manager_->materialData();
  const bool inverse = isInverse(*manager_);
  const auto& grid = manager_->gridData();
  const std::vector<unsigned char> refinement[3]{grid.xRefinement(), grid.yRefinement(), grid.zRefinement()};
  const BaseCellMap baseCellId(refinement);
  for (const auto& [cellId, oldMatId] : oldMaterialIds_) {
    materials.assignMaterialToCell(cellId, oldMatId);
    manager_->gridData().setCellProperties(
        static_cast<int>(cellId),
        restoredProperties(oldProperties_.at(cellId), oldManual_.at(cellId), materials, inverse, baseCellId(cellId), oldMatId));
  }
  emit manager_->materialAssignmentsChanged();
}

void AssignMaterialCommand::redo() {
  // Captured here, not at construction: cell properties can be edited by hand between an undo and this redo,
  // and the next undo must restore what this redo actually overwrites.
  auto& materials = manager_->materialData();
  const bool inverse = isInverse(*manager_);
  const auto& grid = manager_->gridData();
  const std::vector<unsigned char> refinement[3]{grid.xRefinement(), grid.yRefinement(), grid.zRefinement()};
  const BaseCellMap baseCellId(refinement);
  const auto& allAssignments = materials.getAllCellAssignments();
  oldMaterialIds_.clear();
  oldProperties_.clear();
  oldManual_.clear();
  for (const long cellId : cellIds_) {
    const auto it = allAssignments.find(cellId);
    const int oldMatId = it != allAssignments.end() ? it->second : 0; // 0 = Not_Used
    oldMaterialIds_[cellId] = oldMatId;
    oldProperties_[cellId] = manager_->getCellProperties(cellId);
    oldManual_[cellId] = manualMask(oldProperties_[cellId], materials, inverse, baseCellId(cellId), oldMatId);
  }

  materials.assignMaterialToCells(cellIds_, newMaterialId_);
  for (const long cellId : cellIds_) {
    manager_->gridData().setCellProperties(
        static_cast<int>(cellId), materials.getCellProperties(static_cast<int>(cellId), newMaterialId_, inverse));
  }
  emit manager_->materialAssignmentsChanged();
}

// ============================================================================
// RemoveMaterialCommand
// ============================================================================

RemoveMaterialCommand::RemoveMaterialCommand(const int materialId,
                                             const Model::MaterialDefinition& material,
                                             ProjectManager* manager,
                                             QUndoCommand* parent)
  : QUndoCommand(parent)
    , materialId_(materialId)
    , material_(material)
    , manager_(manager) {
  setText(QString("Remove Material: %1").arg(QString::fromStdString(material.name())));
}

void RemoveMaterialCommand::undo() {
  // Re-insert with the original id, at its original position (ids ascend in insertion order)
  auto& data = manager_->materialData();
  data.directAddMaterial(material_);
  std::ranges::sort(data.getAllMaterials(), {}, &Model::MaterialDefinition::id);
  emit data.materialsChanged();
}

void RemoveMaterialCommand::redo() {
  // The definition may have been edited since the last undo: the next undo restores what is removed now.
  material_ = *manager_->materialData().getMaterial(materialId_);
  manager_->materialData().removeMaterial(materialId_);
}

// ============================================================================
// RemoveBCCommand
// ============================================================================

RemoveBCCommand::RemoveBCCommand(const int bcId,
                                 ProjectManager* manager,
                                 QUndoCommand* parent)
  : QUndoCommand(parent)
    , bcId_(bcId)
    , manager_(manager) {
  setText(QString("Remove BC: %1").arg(QString::fromStdString(manager_->bcData().getBC(bcId)->getName())));
}

void RemoveBCCommand::undo() {
  // Original id and original list position (ids ascend in insertion order, like materials)
  auto& data = manager_->bcData();
  data.directAddBC(bc_);
  std::ranges::sort(data.getAllBCs(), {}, &Model::BoundaryCondition::getId);

  for (const auto& [stressId, nodes] : nodeAssignments_) {
    if (auto* stress = manager_->stressData().getStress(stressId)) {
      for (const auto& [nodeId, bcId] : nodes) {
        stress->nodeBCAssignments[nodeId] = bcId;
      }
    }
  }
  // Signal only once the state is whole: a view refreshing on either signal sees the assignments.
  emit data.bcsChanged();
  emit manager_->bcAssignmentsChanged();
}

void RemoveBCCommand::redo() {
  // Snapshot what is removed now, not what existed at construction (the definition may have been edited
  // since the last undo).
  bc_ = *manager_->bcData().getBC(bcId_);
  nodeAssignments_.clear();
  for (const auto& stress : manager_->stressData().getAllStresses()) {
    for (const auto& [nodeId, assignedBCId] : stress.nodeBCAssignments) {
      if (assignedBCId == bcId_) {
        nodeAssignments_[stress.id][nodeId] = bcId_;
      }
    }
  }
  manager_->stressData().removeBCFromAllStresses(bcId_); // before removeBC, which signals
  manager_->bcData().removeBC(bcId_);
  emit manager_->bcAssignmentsChanged();
}

// ============================================================================
// NodeBCEditCommand
// ============================================================================

NodeBCEditCommand::NodeBCEditCommand(const int stressId, const std::vector<long>& nodeIds, const int bcId,
                                     ProjectManager* manager, QUndoCommand* parent)
  : QUndoCommand(bcId < 0 ? QString("Clear BC from %1 nodes").arg(nodeIds.size())
                          : QString("Assign BC to %1 nodes").arg(nodeIds.size()), parent)
    , stressId_(stressId)
    , bcId_(bcId)
    , nodeIds_(nodeIds)
    , manager_(manager) {
  if (const auto* stress = manager_->stressData().getStress(stressId_)) {
    for (const long nodeId : nodeIds_) {
      if (const auto it = stress->nodeBCAssignments.find(nodeId); it != stress->nodeBCAssignments.end()) {
        oldAssignments_[nodeId] = it->second;
      }
    }
  }
}

void NodeBCEditCommand::undo() {
  if (auto* stress = manager_->stressData().getStress(stressId_)) {
    for (const long nodeId : nodeIds_) {
      if (const auto it = oldAssignments_.find(nodeId); it != oldAssignments_.end()) {
        stress->nodeBCAssignments[nodeId] = it->second;
      } else {
        stress->nodeBCAssignments.erase(nodeId);
      }
    }
  }
  emit manager_->bcAssignmentsChanged();
}

void NodeBCEditCommand::redo() {
  if (auto* stress = manager_->stressData().getStress(stressId_)) {
    for (const long nodeId : nodeIds_) {
      if (bcId_ < 0) {
        stress->removeBCFromNode(nodeId);
      } else {
        stress->assignBCToNode(nodeId, bcId_);
      }
    }
  }
  emit manager_->bcAssignmentsChanged();
}

// ============================================================================
// GridEditCommand
// ============================================================================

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
    state.captureCells(manager, grid.cellProperties(), manager.materialData().getAllCellAssignments());
  }
  return state;
}

void GridState::captureCells(const ProjectManager& manager, const std::span<const Model::HydroPropertySet> properties,
                             const std::unordered_map<long, int>& assignments) {
  cellCount = static_cast<int>(properties.size());
  const bool inverse = isInverse(manager);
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

    auto baseline = defaults;
    refreshAssignedCellProperties(baseline, materials, static_cast<int>(baseCellId(cellId)), materialId, inverse);
    const auto& actual = properties[cellId];
    PropertyMask manual;
    bool differs = false;
    for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
      const auto& saved = actual.properties[i];
      const auto& expected = baseline.properties[i];
      // Any difference from what the material gives is a hand setting, including a random override that keeps the
      // material's mean (only variance, seed or correlation differ): restoring only the mean would drop it.
      manual[i] = materialId == 0 || saved.mean != expected.mean || !sameProperty(saved, expected);
      // The legacy mask treats even a bit-identical NaN as manual across later material edits.
      differs |= !sameProperty(saved, expected) || (materialId != 0 && manual[i]);
    }
    if (differs) {
      cellOverrides.push_back({cellId, manual, actual});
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
  const bool inverse = isInverse(manager);
  const BaseCellMap baseCellId(refinement);
  for (int cellId = 0; cellId < cellCount; ++cellId) {
    const auto assigned = assignments.find(cellId);
    if (assigned != assignments.end()) {
      refreshAssignedCellProperties(properties[cellId], manager.materialData(), static_cast<int>(baseCellId(cellId)),
                                    assigned->second, inverse);
    }
  }
  for (const auto& cell : cellOverrides) {
    for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
      if (cell.manual[i]) {
        properties[cell.cellId].properties[i] = cell.values.properties[i];
      }
    }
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
  target.restoreTo(*manager_, nodes);
  leaving.nodes.bc.swap(nodes.bc);
  leaving.nodes.overrides.swap(nodes.overrides);
}

bool ProjectUndoStack::undo() {
  return step(false);
}

bool ProjectUndoStack::redo() {
  return step(true);
}

void ProjectUndoStack::publishGridStep(const bool wasClean) {
  emit indexChanged(index());
  emit canUndoChanged(canUndo());
  emit undoTextChanged(undoText());
  emit canRedoChanged(canRedo());
  emit redoTextChanged(redoText());
  if (isClean() != wasClean) {
    emit cleanChanged(isClean());
  }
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
    auto* manager = grid->manager_;
    const bool withCells = grid->before_.withCells;
    publishGridStep(wasClean);
    manager->notifyGridEdit(withCells);
  }
  return true;
}

} // namespace Module
