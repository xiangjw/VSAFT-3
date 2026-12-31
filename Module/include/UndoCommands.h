#pragma once

#include "ModuleExport.h"
#include <QUndoCommand>
#include <QString>
#include <vector>
#include <bitset>
#include <map>
#include <optional>
#include <utility>

#include "BoundaryConditionData.h"
#include "MaterialData.h"
#include "MaterialDefinition.h"
#include "StressData.h"

namespace Model {
class MaterialDefinition;
class BoundaryCondition;
}

namespace Module {

class ProjectManager;

// Which cell properties are preserved independently of their material.
using PropertyMask = std::bitset<Model::HYDRO_PROPERTY_COUNT>;

// An edit that ProjectManager writes before the push: the first redo() (the push itself) does nothing, and each
// later redo() calls reapply(). A subclass whose first redo must apply the edit calls applyOnPush().
class MODULE_API AppliedBeforePushCommand : public QUndoCommand {
public:
  using QUndoCommand::QUndoCommand;
  void redo() final {
    if (!std::exchange(firstRedoSkipped_, false)) reapply();
  }

protected:
  void applyOnPush() { firstRedoSkipped_ = false; }

private:
  virtual void reapply() = 0;
  bool firstRedoSkipped_ = true;
};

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
  std::optional<Model::MaterialData::RandomFieldState> fields_; // the field cache before the removal, for undo
  ProjectManager* manager_;
};

// ============================================================================
// Add Material Command
// ============================================================================
// The material is added before the push (its id is needed by the caller).
class MODULE_API AddMaterialCommand : public AppliedBeforePushCommand {
public:
  AddMaterialCommand(int materialId,
                     const Model::MaterialDefinition& material,
                     ProjectManager* manager,
                     QUndoCommand* parent = nullptr);

  void undo() override;

private:
  void reapply() override;

  int materialId_;
  Model::MaterialDefinition material_; // Stored with its assigned id
  ProjectManager* manager_;
};

// ============================================================================
// Update Material Command
// ============================================================================
// The definition and its cells are written before the push.
class MODULE_API UpdateMaterialCommand : public AppliedBeforePushCommand {
public:
  // The material before or after the edit. fields: the random-field cache then, nullopt when neither is random.
  struct Snapshot {
    Model::MaterialDefinition definition;
    std::optional<Model::MaterialData::RandomFieldState> fields;
  };

  UpdateMaterialCommand(int materialId, Snapshot previous, Snapshot updated, ProjectManager* manager,
                        QUndoCommand* parent = nullptr);

  void undo() override;

private:
  void reapply() override;
  bool write(const Snapshot& snapshot);

  int materialId_;
  Snapshot previous_;
  Snapshot updated_;
  ProjectManager* manager_;
};

// ============================================================================
// Add BC Command
// ============================================================================
// The BC is added before the push (its id is needed by the caller).
class MODULE_API AddBCCommand : public AppliedBeforePushCommand {
public:
  AddBCCommand(const Model::BoundaryCondition& bc, ProjectManager* manager, QUndoCommand* parent = nullptr);

  void undo() override;

private:
  void reapply() override;

  Model::BoundaryCondition bc_; // Stored with its assigned id
  ProjectManager* manager_;
};

// ============================================================================
// Update BC Command
// ============================================================================
// The BC is written before the push.
class MODULE_API UpdateBCCommand : public AppliedBeforePushCommand {
public:
  UpdateBCCommand(const Model::BoundaryCondition& previous, const Model::BoundaryCondition& updated,
                  ProjectManager* manager, QUndoCommand* parent = nullptr);

  void undo() override;

private:
  void reapply() override;

  Model::BoundaryCondition previous_;
  Model::BoundaryCondition updated_;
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
  Model::StressData::BCAssignmentSnapshot nodeAssignments_; // stressId -> nodeId -> bcId (all stresses)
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
