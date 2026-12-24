#include <algorithm>
#include "BaseCellMap.h"
#include "CellProvenance.h"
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

// One cell's material id and grid state, written as a pair: the id to the material store, then the properties
// and mask to the grid.
void writeCell(ProjectManager& manager, const long cellId, const int materialId,
               const Model::HydroPropertySet& properties, const Model::CellPropertyMask& mask) {
  manager.materialData().assignMaterialToCell(cellId, materialId);
  manager.gridData().setCell(static_cast<int>(cellId), properties, mask);
}

// Re-insert a material under its own id, at its original position (ids ascend in insertion order).
// Refuses an id that is already present, so a stale command cannot duplicate it.
bool reinsertMaterial(Model::MaterialData& data, const Model::MaterialDefinition& material) {
  if (data.getMaterial(material.id())) return false;
  data.directAddMaterial(material);
  std::ranges::sort(data.getAllMaterials(), {}, &Model::MaterialDefinition::id);
  emit data.materialsChanged();
  return true;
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
  const auto base = CellBase::live(manager_->gridData(), materials, manager_->modelSettings());
  for (const auto& [cellId, oldMatId] : oldMaterialIds_) {
    writeCell(*manager_, cellId, oldMatId,
              base.inheritMaterial({}, oldProperties_.at(cellId), oldManual_.at(cellId), cellId, oldMatId),
              oldExplicit_.at(cellId));
  }
  emit manager_->materialAssignmentsChanged();
}

void AssignMaterialCommand::redo() {
  // Captured here, not at construction: cell properties can be edited by hand between an undo and this redo,
  // and the next undo must restore what this redo actually overwrites.
  auto& materials = manager_->materialData();
  const auto& grid = manager_->gridData();
  const auto base = CellBase::live(grid, materials, manager_->modelSettings());
  const auto& allAssignments = materials.getAllCellAssignments();
  oldMaterialIds_.clear();
  oldProperties_.clear();
  oldManual_.clear();
  oldExplicit_.clear();
  for (const long cellId : cellIds_) {
    const auto it = allAssignments.find(cellId);
    const int oldMatId = it != allAssignments.end() ? it->second : 0; // 0 = Not_Used
    oldMaterialIds_[cellId] = oldMatId;
    oldProperties_[cellId] = manager_->getCellProperties(cellId);
    oldExplicit_[cellId] = grid.cellPropertyMask(cellId);
    oldManual_[cellId] = base.overridden(oldProperties_[cellId], oldExplicit_[cellId], cellId, oldMatId);
  }

  materials.assignMaterialToCells(cellIds_, newMaterialId_);
  for (const long cellId : cellIds_) {
    const auto cell = base.resetToMaterial(cellId, newMaterialId_);
    manager_->gridData().setCell(static_cast<int>(cellId), cell.properties, cell.mask);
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
  if (!reinsertMaterial(manager_->materialData(), material_)) {
    qWarning("RemoveMaterialCommand::undo: material %d is already present", materialId_);
    setObsolete(true); // QUndoStack drops it, so the stack never claims a state the data did not reach
  }
}

void RemoveMaterialCommand::redo() {
  // No recapture of the definition: every material edit is on the stack (#283), so an edit after undo drops
  // this redo, and the definition here is always material_.
  if (!manager_->materialData().removeMaterial(materialId_)) {
    qWarning("RemoveMaterialCommand::redo: material %d could not be removed", materialId_);
    setObsolete(true);
  }
}

// ============================================================================
// AddMaterialCommand
// ============================================================================

AddMaterialCommand::AddMaterialCommand(const int materialId,
                                       const Model::MaterialDefinition& material,
                                       ProjectManager* manager,
                                       QUndoCommand* parent)
  : QUndoCommand(parent)
    , materialId_(materialId)
    , material_(material)
    , manager_(manager) {
  setText(QString("Add Material: %1").arg(QString::fromStdString(material.name())));
}

void AddMaterialCommand::undo() {
  if (!manager_->materialData().removeMaterial(materialId_)) {
    qWarning("AddMaterialCommand::undo: material %d could not be removed", materialId_);
    setObsolete(true); // QUndoStack drops it, so the stack never claims a state the data did not reach
  }
}

void AddMaterialCommand::redo() {
  if (firstRedo_) {
    firstRedo_ = false; // already added by ProjectManager::addMaterial
    return;
  }
  if (!reinsertMaterial(manager_->materialData(), material_)) {
    qWarning("AddMaterialCommand::redo: material %d is already present", materialId_);
    setObsolete(true);
  }
}

// ============================================================================
// UpdateMaterialCommand
// ============================================================================

UpdateMaterialCommand::UpdateMaterialCommand(const int materialId,
                                             const Model::MaterialDefinition& previous,
                                             const Model::MaterialDefinition& updated,
                                             ProjectManager* manager,
                                             QUndoCommand* parent)
  : QUndoCommand(parent)
    , materialId_(materialId)
    , previous_(previous)
    , updated_(updated)
    , manager_(manager) {
  setText(QString("Edit Material: %1").arg(QString::fromStdString(updated.name())));
}

void UpdateMaterialCommand::undo() {
  if (!manager_->writeMaterial(materialId_, previous_)) {
    qWarning("UpdateMaterialCommand::undo: material %d could not be restored", materialId_);
    setObsolete(true); // QUndoStack drops it, so the stack never claims a state the data did not reach
  }
}

void UpdateMaterialCommand::redo() {
  if (firstRedo_) {
    firstRedo_ = false; // already written by ProjectManager::updateMaterial
    return;
  }
  if (!manager_->writeMaterial(materialId_, updated_)) {
    qWarning("UpdateMaterialCommand::redo: material %d could not be rewritten", materialId_);
    setObsolete(true);
  }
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

} // namespace Module
