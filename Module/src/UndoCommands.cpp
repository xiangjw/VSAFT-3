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
long baseCellId(const long cellId, const std::vector<unsigned char> refinement[3]) {
  int refined[3]; // cells per axis in the refined grid
  for (int axis = 0; axis < 3; ++axis) {
    if (refinement[axis].empty()) {
      return cellId;
    }
    refined[axis] = 0;
    for (const unsigned char level : refinement[axis]) {
      refined[axis] += level == 0 ? 1 : level;
    }
  }
  const long index[3] = {cellId % refined[0], cellId / refined[0] % refined[1], cellId / refined[0] / refined[1]};
  long base[3];
  for (int axis = 0; axis < 3; ++axis) {
    long layer = 0;
    long end = refinement[axis][0] == 0 ? 1 : refinement[axis][0];
    while (index[axis] >= end && layer + 1 < static_cast<long>(refinement[axis].size())) {
      ++layer;
      end += refinement[axis][layer] == 0 ? 1 : refinement[axis][layer];
    }
    base[axis] = layer;
  }
  const long baseCount[3] = {static_cast<long>(refinement[0].size()), static_cast<long>(refinement[1].size())};
  return base[0] + baseCount[0] * (base[1] + baseCount[1] * base[2]);
}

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

GridState GridState::capture(const ProjectManager& manager) {
  GridState state;
  const auto& grid = manager.gridData();
  state.spacing[0] = grid.xSpacing();
  state.spacing[1] = grid.ySpacing();
  state.spacing[2] = grid.zSpacing();
  state.refinement[0] = grid.xRefinement();
  state.refinement[1] = grid.yRefinement();
  state.refinement[2] = grid.zRefinement();
  state.materialAssignments = manager.materialData().getAllCellAssignments();
  const bool inverse = isInverse(manager);
  for (int cellId = 0; cellId < grid.cellPropertyCount(); ++cellId) {
    state.cellProperties.push_back(grid.getCellProperties(cellId));
    state.manualProperties.push_back(manualMask(state.cellProperties.back(), manager.materialData(), inverse,
                                                baseCellId(cellId, state.refinement),
                                                manager.materialData().getCellMaterialId(cellId)));
  }
  for (const auto& stress : manager.stressData().getAllStresses()) {
    state.nodeBCAssignments[stress.id] = stress.nodeBCAssignments;
  }
  return state;
}

void GridState::restoreTo(ProjectManager& manager) const {
  auto& grid = manager.gridData();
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

  auto& materials = manager.materialData();
  materials.clearCellAssignments();
  for (const auto& [cellId, materialId] : materialAssignments) {
    materials.assignMaterialToCell(cellId, materialId);
  }
  grid.resizeCellProperties(static_cast<int>(cellProperties.size()));
  const bool inverse = isInverse(manager);
  for (int cellId = 0; cellId < static_cast<int>(cellProperties.size()); ++cellId) {
    grid.setCellProperties(cellId, restoredProperties(cellProperties[cellId], manualProperties[cellId], materials,
                                                      inverse, baseCellId(cellId, refinement),
                                                      materials.getCellMaterialId(cellId)));
  }
  for (const auto& [stressId, assignments] : nodeBCAssignments) {
    if (auto* stress = manager.stressData().getStress(stressId)) {
      stress->nodeBCAssignments = assignments;
    }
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

void GridEditCommand::undo() {
  before_.restoreTo(*manager_);
}

void GridEditCommand::redo() {
  if (applied_) {
    applied_ = false;
    return;
  }
  after_.restoreTo(*manager_);
}

} // namespace Module