#pragma once

#include "ModuleExport.h"
#include <QUndoCommand>
#include <QString>
#include <vector>
#include <bitset>
#include <map>

#include "BoundaryConditionData.h"
#include "MaterialDefinition.h"

namespace Model {
class MaterialDefinition;
class BoundaryCondition;
}

namespace Module {

class ProjectManager;

// Which cell properties are preserved independently of their material.
using PropertyMask = std::bitset<Model::HYDRO_PROPERTY_COUNT>;

// ============================================================================
// Material Assignment Command
// ============================================================================
class MODULE_API AssignMaterialCommand : public QUndoCommand {
public:
  AssignMaterialCommand(const std::vector<long>& cellIds,
                        int newMaterialId,
                        ProjectManager* manager,
                        QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  std::vector<long> cellIds_;
  int newMaterialId_;
  std::map<long, int> oldMaterialIds_; // Store previous assignments
  std::map<long, Model::HydroPropertySet> oldProperties_; // Captured by each redo(), before it writes
  std::map<long, PropertyMask> oldManual_;
  std::map<long, PropertyMask> oldExplicit_;
  ProjectManager* manager_;
};

// ============================================================================
// Remove Material Command
// ============================================================================
class MODULE_API RemoveMaterialCommand : public QUndoCommand {
public:
  RemoveMaterialCommand(int materialId,
                        const Model::MaterialDefinition& material,
                        ProjectManager* manager,
                        QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  int materialId_;
  Model::MaterialDefinition material_; // Only unused materials are removed, so no cell assignments to restore
  ProjectManager* manager_;
};

// ============================================================================
// Remove BC Command
// ============================================================================
class MODULE_API RemoveBCCommand : public QUndoCommand {
public:
  // Snapshots the BC and its assignments in every stress; the BC must exist.
  RemoveBCCommand(int bcId,
                  ProjectManager* manager,
                  QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  int bcId_;
  Model::BoundaryCondition bc_;
  std::map<int, std::map<long, int>> nodeAssignments_; // stressId -> nodeId -> bcId (all stresses)
  ProjectManager* manager_;
};

// ============================================================================
// Node BC Command (assign a BC to nodes, or clear nodes when bcId < 0)
// ============================================================================
// Keeps node assignments inside the undo history, so grid and BC-delete snapshots never
// overwrite a later assignment. Applied by redo() on push.
class MODULE_API NodeBCEditCommand : public QUndoCommand {
public:
  NodeBCEditCommand(int stressId, const std::vector<long>& nodeIds, int bcId,
                    ProjectManager* manager, QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  int stressId_;
  int bcId_; // < 0: clear the nodes
  std::vector<long> nodeIds_;
  std::map<long, int> oldAssignments_; // nodes that had a BC before: node -> bc
  ProjectManager* manager_;
};

} // namespace Module
