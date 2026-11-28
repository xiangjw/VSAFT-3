#include "UndoCommands.h"
#include "ProjectManager.h"
#include "MaterialDefinition.h"
#include "BoundaryConditionData.h"
#include "WellDefinition.h"
#include "WellStressAssignment.h"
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
  // Restore old assignments
  for (const auto& [cellId, oldMatId] : oldMaterialIds_) {
    manager_->materialData().assignMaterialToCells({cellId}, oldMatId);
    manager_->gridData().setCellProperties(static_cast<int>(cellId), oldProperties_.at(cellId));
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
// AddMaterialCommand
// ============================================================================

AddMaterialCommand::AddMaterialCommand(const Model::MaterialDefinition& material,
                                       ProjectManager* manager,
                                       QUndoCommand* parent)
  : QUndoCommand(parent)
    , material_(material)
    , materialId_(-1)
    , manager_(manager) {
  setText(QString("Add Material: %1").arg(QString::fromStdString(material.name())));
}

void AddMaterialCommand::undo() {
  // Remove the material
  if (materialId_ >= 0) {
    manager_->materialData().removeMaterial(materialId_);
  }
}

void AddMaterialCommand::redo() {
  // Add the material
  materialId_ = manager_->materialData().addMaterial(material_);
}

// ============================================================================
// UpdateMaterialCommand
// ============================================================================

UpdateMaterialCommand::UpdateMaterialCommand(const int materialId,
                                             const Model::MaterialDefinition& oldMaterial,
                                             const Model::MaterialDefinition& newMaterial,
                                             ProjectManager* manager,
                                             QUndoCommand* parent)
  : QUndoCommand(parent)
    , materialId_(materialId)
    , oldMaterial_(oldMaterial)
    , newMaterial_(newMaterial)
    , manager_(manager) {
  setText(QString("Update Material: %1").arg(QString::fromStdString(newMaterial.name())));
}

void UpdateMaterialCommand::undo() {
  manager_->materialData().updateMaterial(materialId_, oldMaterial_);
}

void UpdateMaterialCommand::redo() {
  manager_->materialData().updateMaterial(materialId_, newMaterial_);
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

  // Store all cells assigned to this material
  auto& materialData = manager_->materialData();
  const auto& allAssignments = materialData.getAllCellAssignments();

  for (const auto& [cellId, matId] : allAssignments) {
    if (matId == materialId) {
      cellAssignments_[cellId] = materialId;
    }
  }

  setText(QString("Remove Material: %1").arg(QString::fromStdString(material.name())));
}

void RemoveMaterialCommand::undo() {
  // Re-add the material
  int newId = manager_->materialData().addMaterial(material_);

  // Restore cell assignments if the ID matches
  if (newId == materialId_) {
    for (const auto& [cellId, matId] : cellAssignments_) {
      manager_->materialData().assignMaterialToCells({cellId}, matId);
    }
    emit manager_->materialAssignmentsChanged();
  }
}

void RemoveMaterialCommand::redo() {
  manager_->materialData().removeMaterial(materialId_);
  emit manager_->materialAssignmentsChanged();
}

// ============================================================================
// AssignBCCommand
// ============================================================================

AssignBCCommand::AssignBCCommand(const int bcId,
                                 const std::vector<long>& nodeIds,
                                 ProjectManager* manager,
                                 QUndoCommand* parent)
  : QUndoCommand(parent)
    , bcId_(bcId)
    , nodeIds_(nodeIds)
    , manager_(manager) {

  // Store old BC assignments from current stress
  auto& stressData = manager_->stressData();

  if (const Model::Stress* currentStress = stressData.getCurrentStress()) {
    for (long nodeId : nodeIds_) {
      auto it = currentStress->nodeBCAssignments.find(nodeId);
      if (it != currentStress->nodeBCAssignments.end()) {
        oldBCAssignments_[nodeId] = it->second;
      } else {
        oldBCAssignments_[nodeId] = -1; // No BC
      }
    }
  }

  setText(QString("Assign BC to %1 nodes").arg(nodeIds_.size()));
}

void AssignBCCommand::undo() {
  // Restore old BC assignments
  auto& stressData = manager_->stressData();

  if (auto currentStress = stressData.getCurrentStress()) {
    for (const auto& [nodeId, oldBCId] : oldBCAssignments_) {
      if (oldBCId == -1) {
        currentStress->nodeBCAssignments.erase(nodeId);
      } else {
        currentStress->nodeBCAssignments[nodeId] = oldBCId;
      }
    }
    emit manager_->bcAssignmentsChanged();
  }
}

void AssignBCCommand::redo() {
  auto& stressData = manager_->stressData();

  if (auto currentStress = stressData.getCurrentStress()) {
    for (long nodeId : nodeIds_) {
      currentStress->nodeBCAssignments[nodeId] = bcId_;
    }
    emit manager_->bcAssignmentsChanged();
  }
}

// ============================================================================
// RemoveBCAssignmentCommand
// ============================================================================

RemoveBCAssignmentCommand::RemoveBCAssignmentCommand(const std::vector<long>& nodeIds,
                                                     ProjectManager* manager,
                                                     QUndoCommand* parent)
  : QUndoCommand(parent)
    , nodeIds_(nodeIds)
    , manager_(manager) {

  // Store old BC assignments
  auto& stressData = manager_->stressData();

  if (const Model::Stress* currentStress = stressData.getCurrentStress()) {
    for (long nodeId : nodeIds_) {
      auto it = currentStress->nodeBCAssignments.find(nodeId);
      if (it != currentStress->nodeBCAssignments.end()) {
        oldBCAssignments_[nodeId] = it->second;
      }
    }
  }

  setText(QString("Remove BC from %1 nodes").arg(nodeIds_.size()));
}

void RemoveBCAssignmentCommand::undo() {
  auto& stressData = manager_->stressData();

  if (auto currentStress = stressData.getCurrentStress()) {
    for (const auto& [nodeId, bcId] : oldBCAssignments_) {
      currentStress->nodeBCAssignments[nodeId] = bcId;
    }
    emit manager_->bcAssignmentsChanged();
  }
}

void RemoveBCAssignmentCommand::redo() {
  auto& stressData = manager_->stressData();

  if (auto currentStress = stressData.getCurrentStress()) {
    for (long nodeId : nodeIds_) {
      currentStress->nodeBCAssignments.erase(nodeId);
    }
    emit manager_->bcAssignmentsChanged();
  }
}

// ============================================================================
// AddBCCommand
// ============================================================================

AddBCCommand::AddBCCommand(const Model::BoundaryCondition& bc,
                           ProjectManager* manager,
                           QUndoCommand* parent)
  : QUndoCommand(parent)
    , bc_(bc)
    , bcId_(-1)
    , manager_(manager) {
  setText(QString("Add BC: %1").arg(QString::fromStdString(bc.getName())));
}

void AddBCCommand::undo() {
  if (bcId_ >= 0) {
    manager_->bcData().removeBC(bcId_);
  }
}

void AddBCCommand::redo() {
  bcId_ = manager_->bcData().addBC(bc_);
}

// ============================================================================
// UpdateBCCommand
// ============================================================================

UpdateBCCommand::UpdateBCCommand(const int bcId,
                                 const Model::BoundaryCondition& oldBC,
                                 const Model::BoundaryCondition& newBC,
                                 ProjectManager* manager,
                                 QUndoCommand* parent)
  : QUndoCommand(parent)
    , bcId_(bcId)
    , oldBC_(oldBC)
    , newBC_(newBC)
    , manager_(manager) {
  setText(QString("Update BC: %1").arg(QString::fromStdString(newBC.getName())));
}

void UpdateBCCommand::undo() {
  manager_->bcData().updateBC(bcId_, oldBC_);
}

void UpdateBCCommand::redo() {
  manager_->bcData().updateBC(bcId_, newBC_);
}

// ============================================================================
// RemoveBCCommand
// ============================================================================

RemoveBCCommand::RemoveBCCommand(const int bcId,
                                 const Model::BoundaryCondition& bc,
                                 ProjectManager* manager,
                                 QUndoCommand* parent)
  : QUndoCommand(parent)
    , bcId_(bcId)
    , bc_(bc)
    , manager_(manager) {

  // Store all nodes assigned to this BC in current stress
  auto& stressData = manager_->stressData();

  if (const Model::Stress* currentStress = stressData.getCurrentStress()) {
    for (const auto& [nodeId, assignedBCId] : currentStress->nodeBCAssignments) {
      if (assignedBCId == bcId) {
        nodeAssignments_[nodeId] = bcId;
      }
    }
  }

  setText(QString("Remove BC: %1").arg(QString::fromStdString(bc.getName())));
}

void RemoveBCCommand::undo() {
  // Re-add the BC
  int newId = manager_->bcData().addBC(bc_);

  // Restore node assignments if ID matches
  if (newId == bcId_) {
    auto& stressData = manager_->stressData();

    if (auto currentStress = stressData.getCurrentStress()) {
      for (const auto& [nodeId, bcId] : nodeAssignments_) {
        currentStress->nodeBCAssignments[nodeId] = bcId;
      }
      emit manager_->bcAssignmentsChanged();
    }
  }
}

void RemoveBCCommand::redo() {
  manager_->bcData().removeBC(bcId_);

  // Remove assignments from current stress
  auto& stressData = manager_->stressData();

  if (auto currentStress = stressData.getCurrentStress()) {
    for (const auto& [nodeId, bcId] : nodeAssignments_) {
      currentStress->nodeBCAssignments.erase(nodeId);
    }
    emit manager_->bcAssignmentsChanged();
  }
}

// ============================================================================
// AddWellCommand
// ============================================================================

AddWellCommand::AddWellCommand(const Model::WellDefinition& well,
                               ProjectManager* manager,
                               QUndoCommand* parent)
  : QUndoCommand(parent)
    , well_(well)
    , wellId_(-1)
    , manager_(manager) {
  setText(QString("Add Well: %1").arg(QString::fromStdString(well.name())));
}

void AddWellCommand::undo() {
  if (wellId_ >= 0) {
    manager_->wellData().removeWell(wellId_);
  }
}

void AddWellCommand::redo() {
  wellId_ = manager_->wellData().addWell(well_);
}

// ============================================================================
// UpdateWellCommand
// ============================================================================

UpdateWellCommand::UpdateWellCommand(const int wellId,
                                     const Model::WellDefinition& oldWell,
                                     const Model::WellDefinition& newWell,
                                     ProjectManager* manager,
                                     QUndoCommand* parent)
  : QUndoCommand(parent)
    , wellId_(wellId)
    , oldWell_(oldWell)
    , newWell_(newWell)
    , manager_(manager) {
  setText(QString("Update Well: %1").arg(QString::fromStdString(newWell.name())));
}

void UpdateWellCommand::undo() {
  manager_->wellData().updateWell(wellId_, oldWell_);
}

void UpdateWellCommand::redo() {
  manager_->wellData().updateWell(wellId_, newWell_);
}

// ============================================================================
// RemoveWellCommand
// ============================================================================

RemoveWellCommand::RemoveWellCommand(const int wellId,
                                     const Model::WellDefinition& well,
                                     ProjectManager* manager,
                                     QUndoCommand* parent)
  : QUndoCommand(parent)
    , wellId_(wellId)
    , well_(well)
    , manager_(manager) {
  setText(QString("Remove Well: %1").arg(QString::fromStdString(well.name())));
}

void RemoveWellCommand::undo() {
  // int newId = manager_->wellData().addWell(well_);
  // Note: Well assignments to stresses are not restored automatically
  // User would need to re-assign wells to stresses manually
}

void RemoveWellCommand::redo() {
  manager_->wellData().removeWell(wellId_);
}

// ============================================================================
// AssignWellToStressCommand
// ============================================================================

AssignWellToStressCommand::AssignWellToStressCommand(const int stressId,
                                                     const int wellId,
                                                     const Model::WellStressAssignment& assignment,
                                                     ProjectManager* manager,
                                                     QUndoCommand* parent)
  : QUndoCommand(parent)
    , stressId_(stressId)
    , wellId_(wellId)
    , assignment_(assignment)
    , hadPreviousAssignment_(false)
    , manager_(manager) {

  // Check if there was a previous assignment
  if (auto* stress = manager_->stressData().getStress(stressId)) {
    if (auto* existingAssignment = stress->getWellAssignment(wellId)) {
      hadPreviousAssignment_ = true;
      oldAssignment_ = *existingAssignment;
    }
  }

  setText(QString("Assign Well to Stress"));
}

void AssignWellToStressCommand::undo() {
  if (auto* stress = manager_->stressData().getStress(stressId_)) {
    if (hadPreviousAssignment_) {
      stress->assignWell(wellId_, oldAssignment_);
    } else {
      stress->removeWellAssignment(wellId_);
    }
  }
}

void AssignWellToStressCommand::redo() {
  if (auto* stress = manager_->stressData().getStress(stressId_)) {
    stress->assignWell(wellId_, assignment_);
  }
}

// ============================================================================
// RemoveWellFromStressCommand
// ============================================================================

RemoveWellFromStressCommand::RemoveWellFromStressCommand(const int stressId,
                                                         const int wellId,
                                                         const Model::WellStressAssignment& assignment,
                                                         ProjectManager* manager,
                                                         QUndoCommand* parent)
  : QUndoCommand(parent)
    , stressId_(stressId)
    , wellId_(wellId)
    , assignment_(assignment)
    , manager_(manager) {
  setText(QString("Remove Well from Stress"));
}

void RemoveWellFromStressCommand::undo() {
  if (auto* stress = manager_->stressData().getStress(stressId_)) {
    stress->assignWell(wellId_, assignment_);
  }
}

void RemoveWellFromStressCommand::redo() {
  if (auto* stress = manager_->stressData().getStress(stressId_)) {
    stress->removeWellAssignment(wellId_);
  }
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
  for (int cellId = 0; cellId < grid.totalCells(); ++cellId) {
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
  for (int cellId = 0; cellId < static_cast<int>(cellProperties.size()); ++cellId) {
    grid.setCellProperties(cellId, cellProperties[cellId]);
  }
  for (const auto& [stressId, assignments] : nodeBCAssignments) {
    if (auto* stress = manager.stressData().getStress(stressId)) {
      stress->nodeBCAssignments = assignments;
    }
  }
  emit manager.materialAssignmentsChanged();
  emit manager.bcAssignmentsChanged();
  emit manager.gridChanged();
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