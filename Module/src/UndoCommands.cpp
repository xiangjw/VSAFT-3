#include <algorithm>
#include "UndoCommands.h"
#include "ProjectManager.h"
#include "MaterialDefinition.h"
#include "BoundaryConditionData.h"
#include "MaterialData.h"
#include "StressData.h"
#include "Stress.h"
#include "GridData.h"

namespace Module {

namespace {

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
    mask[i] = saved.properties[i].getValue() != derived.properties[i].getValue();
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
// obsolete manual per-cell value if the material was edited after the snapshot, and AssignMaterialCommand::undo
// compares against the cell's own id, not its base cell's, for an inherited random-field sample.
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
  for (const auto& [cellId, oldMatId] : oldMaterialIds_) {
    materials.assignMaterialToCell(cellId, oldMatId);
    manager_->gridData().setCellProperties(
        static_cast<int>(cellId),
        restoredProperties(oldProperties_.at(cellId), oldManual_.at(cellId), materials, inverse, cellId, oldMatId));
  }
  emit manager_->materialAssignmentsChanged();
}

void AssignMaterialCommand::redo() {
  // Captured here, not at construction: cell properties can be edited by hand between an undo and this redo,
  // and the next undo must restore what this redo actually overwrites.
  auto& materials = manager_->materialData();
  const bool inverse = isInverse(*manager_);
  const auto& allAssignments = materials.getAllCellAssignments();
  oldMaterialIds_.clear();
  oldProperties_.clear();
  oldManual_.clear();
  for (const long cellId : cellIds_) {
    const auto it = allAssignments.find(cellId);
    const int oldMatId = it != allAssignments.end() ? it->second : 0; // 0 = Not_Used
    oldMaterialIds_[cellId] = oldMatId;
    oldProperties_[cellId] = manager_->getCellProperties(cellId);
    oldManual_[cellId] = manualMask(oldProperties_[cellId], materials, inverse, cellId, oldMatId);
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
  if (!withCells) return state; // spacing only: node ids do not move, so no node snapshot either
  state.nodes = manager.nodeSnapshot();
  state.materialAssignments = manager.materialData().getAllCellAssignments();
  const bool inverse = isInverse(manager);
  const BaseCellMap baseCellId(state.refinement);
  for (int cellId = 0; cellId < grid.cellPropertyCount(); ++cellId) {
    state.cellProperties.push_back(grid.getCellProperties(cellId));
    state.manualProperties.push_back(manualMask(state.cellProperties.back(), manager.materialData(), inverse,
                                                baseCellId(cellId),
                                                manager.materialData().getCellMaterialId(cellId)));
  }
  return state;
}

void GridState::restoreTo(ProjectManager& manager) const {
  auto& grid = manager.gridData();
  const std::vector<unsigned char> current[3] = {grid.xRefinement(), grid.yRefinement(), grid.zRefinement()};
  const bool sameBase[3] = {grid.xSpacing() == spacing[0], grid.ySpacing() == spacing[1], grid.zSpacing() == spacing[2]};
  grid.setXSpacing(spacing[0]);
  grid.setYSpacing(spacing[1]);
  grid.setZSpacing(spacing[2]);
  constexpr char directions[3] = {'X', 'Y', 'Z'};
  for (int axis = 0; axis < 3; ++axis) {
    for (int layer = 0; layer < static_cast<int>(refinement[axis].size()); ++layer) {
      grid.refineCellsInDirection(directions[axis], layer, layer, refinement[axis][layer]);
    }
  }
  manager.rebuildGrid();
  // BC assignments and initial-condition overrides follow their nodes to the target numbering, by the same
  // map refine uses; the entries that remap drops (nodes the other state lacks) come back from the snapshot.
  // Same refinement = same numbering: nothing to remap.
  if (!std::equal(std::begin(current), std::end(current), std::begin(refinement))) {
    manager.remapNodeData(current, refinement, sameBase, &nodes);
  }
  if (!withCells) {
    // Spacing only: assignments and property values are untouched, so no materialAssignmentsChanged (it would
    // reset the custom colour scale). bcAssignmentsChanged stays: node markers sit at the moved positions.
    emit manager.gridChanged();
    emit manager.bcAssignmentsChanged();
    return;
  }

  auto& materials = manager.materialData();
  materials.clearCellAssignments();
  for (const auto& [cellId, materialId] : materialAssignments) {
    materials.assignMaterialToCell(cellId, materialId);
  }
  grid.resizeCellProperties(static_cast<int>(cellProperties.size()));
  const bool inverse = isInverse(manager);
  const BaseCellMap baseCellId(refinement);
  for (int cellId = 0; cellId < static_cast<int>(cellProperties.size()); ++cellId) {
    grid.setCellProperties(cellId, restoredProperties(cellProperties[cellId], manualProperties[cellId], materials,
                                                      inverse, baseCellId(cellId),
                                                      materials.getCellMaterialId(cellId)));
  }
  // The view rebuilds its grid on gridChanged; assignment signals follow so they refresh the new grid.
  emit manager.gridChanged();
  emit manager.materialAssignmentsChanged();
  emit manager.bcAssignmentsChanged();
}

GridEditCommand::GridEditCommand(const QString& text,
                                 GridState before,
                                 GridState after,
                                 ProjectManager* manager,
                                 QUndoCommand* parent)
  : QUndoCommand(text, parent)
    , before_(std::move(before))
    , after_(std::move(after))
    , manager_(manager) {
}

// Node data is edited outside the history (overrides, direct assignments), and a restore drops the entries of nodes
// the target state lacks. Taking the leaving side's node data from the live project now means the opposite
// restore gives those entries back, whatever happened since the snapshot was taken.
void GridEditCommand::undo() {
  if (after_.withCells) after_.nodes = manager_->nodeSnapshot();
  before_.restoreTo(*manager_);
}

void GridEditCommand::redo() {
  if (applied_) {
    applied_ = false;
    return;
  }
  if (before_.withCells) before_.nodes = manager_->nodeSnapshot();
  after_.restoreTo(*manager_);
}

} // namespace Module