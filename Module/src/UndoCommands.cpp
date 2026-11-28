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

  // Store old assignments
  auto& materialData = manager_->materialData();
  const auto& allAssignments = materialData.getAllCellAssignments();

  for (long cellId : cellIds_) {
    oldProperties_[cellId] = manager_->getCellProperties(cellId);
    auto it = allAssignments.find(cellId);
    if (it != allAssignments.end()) {
      oldMaterialIds_[cellId] = it->second;
    } else {
      oldMaterialIds_[cellId] = 0; // Not_Used
    }
  }

  setText(QString("Assign Material to %1 cells").arg(cellIds_.size()));
}

void AssignMaterialCommand::undo() {
  // Restore old assignments; the per-cell call does not signal, one signal is emitted below
  auto& materials = manager_->materialData();
  const bool inverse = manager_->modelSettings().modelType() == Model::ModelSettings::ModelType::Inverse;
  for (const auto& [cellId, oldMatId] : oldMaterialIds_) {
    materials.assignMaterialToCell(cellId, oldMatId);
    // A material's properties come from its current definition (edited since the assign, perhaps);
    // the saved values only restore cells that had no material.
    manager_->gridData().setCellProperties(
        static_cast<int>(cellId),
        oldMatId != 0 ? materials.getCellProperties(static_cast<int>(cellId), oldMatId, inverse)
                      : oldProperties_.at(cellId));
  }
  emit manager_->materialAssignmentsChanged();
}

void AssignMaterialCommand::redo() {
  manager_->materialData().assignMaterialToCells(cellIds_, newMaterialId_);
  const bool inverse = manager_->modelSettings().modelType() == Model::ModelSettings::ModelType::Inverse;
  for (long cellId : cellIds_) {
    manager_->gridData().setCellProperties(
        static_cast<int>(cellId),
        manager_->materialData().getCellProperties(static_cast<int>(cellId), newMaterialId_, inverse));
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
  bc_ = *manager_->bcData().getBC(bcId);

  for (const auto& stress : manager_->stressData().getAllStresses()) {
    for (const auto& [nodeId, assignedBCId] : stress.nodeBCAssignments) {
      if (assignedBCId == bcId) {
        nodeAssignments_[stress.id][nodeId] = bcId;
      }
    }
  }

  setText(QString("Remove BC: %1").arg(QString::fromStdString(bc_.getName())));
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
  for (int cellId = 0; cellId < grid.cellPropertyCount(); ++cellId) {
    state.cellProperties.push_back(grid.getCellProperties(cellId));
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
  for (int cellId = 0; cellId < static_cast<int>(cellProperties.size()); ++cellId) {
    grid.setCellProperties(cellId, cellProperties[cellId]);
  }
  // Material-derived values follow the current definitions, not the snapshot (a material may have been
  // edited since); the saved values only survive on cells with no material.
  manager.updateCellPropertiesFromMaterials();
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