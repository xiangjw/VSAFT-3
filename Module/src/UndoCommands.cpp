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

namespace Module {

namespace {

// Undo restores what a command changed, not later material-definition edits. A cell's properties come back
// as: the current material definition, except the explicitly set or differing properties, which come back
// as saved. A cell with no material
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
    manager_->gridData().setCellPropertyMask(cellId, oldExplicit_.at(cellId));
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
  oldExplicit_.clear();
  for (const long cellId : cellIds_) {
    const auto it = allAssignments.find(cellId);
    const int oldMatId = it != allAssignments.end() ? it->second : 0; // 0 = Not_Used
    oldMaterialIds_[cellId] = oldMatId;
    oldProperties_[cellId] = manager_->getCellProperties(cellId);
    oldExplicit_[cellId] = grid.cellPropertyMask(cellId);
    oldManual_[cellId] = manualMask(oldProperties_[cellId], materials, inverse, baseCellId(cellId), oldMatId)
        | oldExplicit_[cellId];
  }

  materials.assignMaterialToCells(cellIds_, newMaterialId_);
  for (const long cellId : cellIds_) {
    manager_->gridData().setCellProperties(
        static_cast<int>(cellId), materials.getCellProperties(static_cast<int>(baseCellId(cellId)), newMaterialId_, inverse));
    manager_->gridData().setCellPropertyMask(cellId, {});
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

} // namespace Module
