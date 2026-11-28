#pragma once

#include "ModuleExport.h"
#include <QUndoCommand>
#include <QString>
#include <vector>
#include <map>
#include <unordered_map>

#include "BoundaryConditionData.h"
#include "MaterialDefinition.h"
#include "WellDefinition.h"
#include "WellStressAssignment.h"

namespace Model {
class MaterialDefinition;
class BoundaryCondition;
class WellDefinition;
class WellStressAssignment;
}

namespace Module {

class ProjectManager;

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
  std::map<long, Model::HydroPropertySet> oldProperties_; // Properties written by redo()
  ProjectManager* manager_;
};

// ============================================================================
// Add Material Command
// ============================================================================
class MODULE_API AddMaterialCommand : public QUndoCommand {
public:
  AddMaterialCommand(const Model::MaterialDefinition& material,
                     ProjectManager* manager,
                     QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;
  int getMaterialId() const { return materialId_; }

private:
  Model::MaterialDefinition material_;
  int materialId_; // ID assigned when added
  ProjectManager* manager_;
};

// ============================================================================
// Update Material Command
// ============================================================================
class MODULE_API UpdateMaterialCommand : public QUndoCommand {
public:
  UpdateMaterialCommand(int materialId,
                        const Model::MaterialDefinition& oldMaterial,
                        const Model::MaterialDefinition& newMaterial,
                        ProjectManager* manager,
                        QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  int materialId_;
  Model::MaterialDefinition oldMaterial_;
  Model::MaterialDefinition newMaterial_;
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
// BC Assignment Command
// ============================================================================
class MODULE_API AssignBCCommand : public QUndoCommand {
public:
  AssignBCCommand(int bcId,
                  const std::vector<long>& nodeIds,
                  ProjectManager* manager,
                  QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  int bcId_;
  std::vector<long> nodeIds_;
  std::map<long, int> oldBCAssignments_; // Store previous BC assignments
  ProjectManager* manager_;
};

// ============================================================================
// Remove BC Assignment Command
// ============================================================================
class MODULE_API RemoveBCAssignmentCommand : public QUndoCommand {
public:
  RemoveBCAssignmentCommand(const std::vector<long>& nodeIds,
                            ProjectManager* manager,
                            QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  std::vector<long> nodeIds_;
  std::map<long, int> oldBCAssignments_; // Store removed BC assignments
  ProjectManager* manager_;
};

// ============================================================================
// Add BC Command
// ============================================================================
class MODULE_API AddBCCommand : public QUndoCommand {
public:
  AddBCCommand(const Model::BoundaryCondition& bc,
               ProjectManager* manager,
               QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;
  int getBCId() const { return bcId_; }

private:
  Model::BoundaryCondition bc_;
  int bcId_; // ID assigned when added
  ProjectManager* manager_;
};

// ============================================================================
// Update BC Command
// ============================================================================
class MODULE_API UpdateBCCommand : public QUndoCommand {
public:
  UpdateBCCommand(int bcId,
                  const Model::BoundaryCondition& oldBC,
                  const Model::BoundaryCondition& newBC,
                  ProjectManager* manager,
                  QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  int bcId_;
  Model::BoundaryCondition oldBC_;
  Model::BoundaryCondition newBC_;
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
// Add Well Command
// ============================================================================
class MODULE_API AddWellCommand : public QUndoCommand {
public:
  AddWellCommand(const Model::WellDefinition& well,
                 ProjectManager* manager,
                 QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;
  int getWellId() const { return wellId_; }

private:
  Model::WellDefinition well_;
  int wellId_; // ID assigned when added
  ProjectManager* manager_;
};

// ============================================================================
// Update Well Command
// ============================================================================
class MODULE_API UpdateWellCommand : public QUndoCommand {
public:
  UpdateWellCommand(int wellId,
                    const Model::WellDefinition& oldWell,
                    const Model::WellDefinition& newWell,
                    ProjectManager* manager,
                    QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  int wellId_;
  Model::WellDefinition oldWell_;
  Model::WellDefinition newWell_;
  ProjectManager* manager_;
};

// ============================================================================
// Remove Well Command
// ============================================================================
class MODULE_API RemoveWellCommand : public QUndoCommand {
public:
  RemoveWellCommand(int wellId,
                    const Model::WellDefinition& well,
                    ProjectManager* manager,
                    QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  int wellId_;
  Model::WellDefinition well_;
  ProjectManager* manager_;
};

// ============================================================================
// Assign Well to Stress Command
// ============================================================================
class MODULE_API AssignWellToStressCommand : public QUndoCommand {
public:
  AssignWellToStressCommand(int stressId,
                            int wellId,
                            const Model::WellStressAssignment& assignment,
                            ProjectManager* manager,
                            QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  int stressId_;
  int wellId_;
  Model::WellStressAssignment assignment_;
  bool hadPreviousAssignment_;
  Model::WellStressAssignment oldAssignment_;
  ProjectManager* manager_;
};

// ============================================================================
// Remove Well from Stress Command
// ============================================================================
class MODULE_API RemoveWellFromStressCommand : public QUndoCommand {
public:
  RemoveWellFromStressCommand(int stressId,
                              int wellId,
                              const Model::WellStressAssignment& assignment,
                              ProjectManager* manager,
                              QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  int stressId_;
  int wellId_;
  Model::WellStressAssignment assignment_;
  ProjectManager* manager_;
};

// ============================================================================
// Grid Edit Command (spacing, refinement)
// ============================================================================
// Everything a grid edit can change: spacing, refinement levels, material assignments,
// cell properties and the BC node assignments of every stress.
struct MODULE_API GridState {
  std::vector<double> spacing[3];
  std::vector<unsigned char> refinement[3];
  std::unordered_map<long, int> materialAssignments;
  std::vector<Model::HydroPropertySet> cellProperties;
  std::map<int, std::map<long, int>> nodeBCAssignments; // stress id -> node id -> BC id

  static GridState capture(const ProjectManager& manager);
  void restoreTo(ProjectManager& manager) const;
};

// The edit is already applied when the command is pushed; the first redo() is skipped.
class MODULE_API GridEditCommand : public QUndoCommand {
public:
  GridEditCommand(const QString& text,
                  GridState before,
                  GridState after,
                  ProjectManager* manager,
                  QUndoCommand* parent = nullptr);

  void undo() override;
  void redo() override;

private:
  GridState before_;
  GridState after_;
  ProjectManager* manager_;
  bool applied_{true};
};

} // namespace Module