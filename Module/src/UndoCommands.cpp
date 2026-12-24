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

// Re-insert a BC under its own id, at its original position (ids ascend in insertion order).
// Refuses an id that is already present, so a stale command cannot duplicate it.
bool reinsertBC(Model::BoundaryConditionData& data, const Model::BoundaryCondition& bc) {
  if (data.getBC(bc.getId())) return false;
  data.directAddBC(bc);
  std::ranges::sort(data.getAllBCs(), {}, &Model::BoundaryCondition::getId);
  emit data.bcsChanged();
  return true;
}

// Drops a command whose undo or redo did not apply: QUndoStack deletes an obsolete command, so the stack never
// claims a state the data did not reach. A dropped undo still moves the index, possibly onto the saved point, so
// the project is marked Dirty until the next save (materialCommand_failedUndoKeepsProjectDirty,
// bcCommand_failedUndoKeepsProjectDirty). `id` is the material or BC id, for the log.
void dropUnless(const bool applied, QUndoCommand& command, ProjectManager& manager, const char* step, const int id) {
  if (applied) return;
  qWarning("%s: id %d could not be applied", step, id);
  command.setObsolete(true);
  manager.markDirty();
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
  const bool applied = reinsertMaterial(manager_->materialData(), material_);
  // The removal dropped the material's fields, so put back the cache it left
  // (removeMaterial_randomFieldIsDroppedAndRestoredByUndo).
  if (applied && fields_) manager_->materialData().restoreRandomFields(*fields_);
  dropUnless(applied, *this, *manager_, "RemoveMaterialCommand::undo", materialId_);
}

void RemoveMaterialCommand::redo() {
  // No recapture of the definition: every definition edit goes through ProjectManager::updateMaterial, which
  // pushes a command and so drops this redo after an undo (removeMaterial_editAfterUndoDropsTheRedoBranch). A new
  // writer that bypasses that push would leave material_ stale.
  fields_ = manager_->materialData().saveRandomFields(); // a failed removal leaves the cache as it was
  dropUnless(manager_->materialData().removeMaterial(materialId_), *this, *manager_, "RemoveMaterialCommand::redo",
             materialId_);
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
  dropUnless(manager_->materialData().removeMaterial(materialId_), *this, *manager_, "AddMaterialCommand::undo",
             materialId_);
}

void AddMaterialCommand::redo() {
  if (firstRedo_) {
    firstRedo_ = false; // already added by ProjectManager::addMaterial
    return;
  }
  dropUnless(reinsertMaterial(manager_->materialData(), material_), *this, *manager_, "AddMaterialCommand::redo", materialId_);
}

// ============================================================================
// UpdateMaterialCommand
// ============================================================================

UpdateMaterialCommand::UpdateMaterialCommand(const int materialId, Snapshot previous, Snapshot updated,
                                             ProjectManager* manager, QUndoCommand* parent)
  : QUndoCommand(parent)
    , materialId_(materialId)
    , previous_(std::move(previous))
    , updated_(std::move(updated))
    , manager_(manager) {
  setText(QString("Edit Material: %1").arg(QString::fromStdString(updated_.definition.name())));
}

bool UpdateMaterialCommand::write(const Snapshot& snapshot) {
  return manager_->writeMaterial(materialId_, snapshot.definition, snapshot.fields ? &*snapshot.fields : nullptr);
}

void UpdateMaterialCommand::undo() {
  dropUnless(write(previous_), *this, *manager_, "UpdateMaterialCommand::undo", materialId_);
}

void UpdateMaterialCommand::redo() {
  if (firstRedo_) {
    firstRedo_ = false; // already written by ProjectManager::updateMaterial
    return;
  }
  dropUnless(write(updated_), *this, *manager_, "UpdateMaterialCommand::redo", materialId_);
}

// ============================================================================
// AddBCCommand
// ============================================================================

AddBCCommand::AddBCCommand(const Model::BoundaryCondition& bc, ProjectManager* manager, QUndoCommand* parent)
  : QUndoCommand(parent)
    , bc_(bc)
    , manager_(manager) {
  setText(QString("Add BC: %1").arg(QString::fromStdString(bc.getName())));
}

void AddBCCommand::undo() {
  // Removing the BC signals bcsChanged itself. Nodes assigned later were cleared by their own commands, which
  // are undone first, so no assignment refers to it.
  // Test: removeBC_assignNewerThenUndoBoth.
  dropUnless(manager_->bcData().removeBC(bc_.getId()), *this, *manager_, "AddBCCommand::undo", bc_.getId());
}

void AddBCCommand::redo() {
  if (firstRedo_) {
    firstRedo_ = false; // already added by ProjectManager::addBC
    return;
  }
  dropUnless(reinsertBC(manager_->bcData(), bc_), *this, *manager_, "AddBCCommand::redo", bc_.getId());
}

// ============================================================================
// UpdateBCCommand
// ============================================================================

UpdateBCCommand::UpdateBCCommand(const Model::BoundaryCondition& previous, const Model::BoundaryCondition& updated,
                                 ProjectManager* manager, QUndoCommand* parent)
  : QUndoCommand(parent)
    , previous_(previous)
    , updated_(updated)
    , manager_(manager) {
  setText(QString("Edit BC: %1").arg(QString::fromStdString(updated.getName())));
}

void UpdateBCCommand::undo() {
  dropUnless(manager_->bcData().updateBC(previous_.getId(), previous_), *this, *manager_, "UpdateBCCommand::undo",
             previous_.getId());
}

void UpdateBCCommand::redo() {
  if (firstRedo_) {
    firstRedo_ = false; // already written by ProjectManager::updateBC
    return;
  }
  dropUnless(manager_->bcData().updateBC(updated_.getId(), updated_), *this, *manager_, "UpdateBCCommand::redo",
             updated_.getId());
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
