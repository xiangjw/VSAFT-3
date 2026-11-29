#pragma once

#include "ModuleExport.h"
#include <QUndoCommand>
#include <QString>
#include <vector>
#include <bitset>
#include <map>
#include <unordered_map>
#include <span>

#include "BoundaryConditionData.h"
#include "MaterialDefinition.h"
#include "ProjectManager.h" // NodeSnapshot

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

// ============================================================================
// Grid Edit Command (spacing, refinement)
// ============================================================================
// Everything a grid edit can change: spacing, refinement levels, material assignments,
// cell properties. Node-indexed data (BC, initial conditions) is remapped by position; the snapshot is used only
// to give back the entries a remap discards (nodes that a refinement change removes).
// GridEditCommand refreshes the leaving side's snapshot from the live project on every undo/redo, so edits made
// outside the history (overrides, direct assignments) survive the round trip.
// A spacing edit changes none of the per-cell data (cell count, assignments and properties stay), so its
// snapshot keeps only spacing and refinement.
struct MODULE_API GridState {
  struct MaterialRun {
    long firstCell;
    long lastCell;
    int materialId;
  };
  struct CellOverride {
    int cellId;
    PropertyMask manual;
    PropertyMask explicitMask;
    Model::HydroPropertySet values;
  };

  bool withCells{true}; // false: the per-cell members below are empty and restoreTo leaves them alone
  std::vector<double> spacing[3];
  std::vector<unsigned char> refinement[3];
  int cellCount{0};
  std::vector<MaterialRun> materialAssignments;
  std::vector<CellOverride> cellOverrides;
  // Node-indexed data in this state's numbering that has no node in the other state of its command (what a remap
  // to the other side drops). Empty unless withCells (spacing keeps node ids).
  NodeSnapshot nodes;

  static GridState capture(const ProjectManager& manager, bool withCells = true);
  void captureCells(const ProjectManager& manager, std::span<const Model::HydroPropertySet> properties,
                    const std::unordered_map<long, int>& assignments, const Model::CellPropertyMasks& masks);
  void restoreProperties(const ProjectManager& manager, const std::unordered_map<long, int>& assignments,
                         std::span<Model::HydroPropertySet> properties) const;
  // leavingNodes: the live node data; on return, only its entries that have no node in this state.
  void restoreTo(ProjectManager& manager, NodeSnapshot& leavingNodes, const GridState* leaving = nullptr) const;
};

// ProjectUndoStack restores grid commands before asking Qt to advance its index.
class MODULE_API GridEditCommand : public QUndoCommand {
public:
  size_t retainedSnapshotBytes() const;
  // Drops the stored initial-condition overrides of nodes the other side lacks. A bulk replacement of the
  // overrides (Apply to All Nodes) makes them stale: undo would bring back values the user just replaced.
  // Returns true if it dropped any: redo/undo then restores different data than a save made at that index held.
  bool forgetNodeOverrides() {
    const bool had = !before_.nodes.overrides.empty() || !after_.nodes.overrides.empty();
    before_.nodes.overrides.clear();
    after_.nodes.overrides.clear();
    return had;
  }

  GridEditCommand(const QString& text,
                  GridState before,
                  GridState after,
                  ProjectManager* manager,
                  QUndoCommand* parent = nullptr);

private:
  friend class ProjectUndoStack;
  void restore(bool forward);
  GridState before_;
  GridState after_;
  ProjectManager* manager_;
};

} // namespace Module
