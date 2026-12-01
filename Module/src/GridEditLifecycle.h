#pragma once

#include "ProjectManager.h"
#include "UndoCommands.h"
#include "MaterialData.h"
#include <optional>
#include <span>
#include <unordered_map>

namespace Module {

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
  // The generated random fields in this state; not counted by retainedSnapshotBytes (budget policy unchanged).
  std::optional<Model::MaterialData::RandomFieldState> randomFields;

  static GridState capture(const ProjectManager& manager, bool withCells = true);
  void captureCells(const ProjectManager& manager, std::span<const Model::HydroPropertySet> properties,
                    const std::unordered_map<long, int>& assignments, const Model::CellPropertyMasks& masks);
  void restoreProperties(const ProjectManager& manager, const std::unordered_map<long, int>& assignments,
                         std::span<Model::HydroPropertySet> properties, Model::CellPropertyMasks& masks) const;
  // leavingNodes: the live node data; on return, only its entries that have no node in this state.
  void restoreTo(ProjectManager& manager, NodeSnapshot& leavingNodes, const GridState* leaving = nullptr) const;
};

// ProjectUndoStack restores grid commands before asking Qt to advance its index.
class MODULE_API GridEditCommand : public QUndoCommand {
public:
  size_t retainedSnapshotBytes() const;

  GridEditCommand(const QString& text, GridState before, GridState after, ProjectManager* manager,
                  QUndoCommand* parent = nullptr);

private:
  friend class ProjectUndoStack;
  void restore(bool forward);
  GridState before_;
  GridState after_;
  ProjectManager* manager_;
};

} // namespace Module
