#pragma once

#include "ModuleExport.h"
#include "GridData.h"
#include "MaterialData.h"
#include "BoundaryConditionData.h"
#include "TimeStepData.h"
#include "ModelSettings.h"
#include "InitialConditionData.h"
#include "WellData.h"
#include "Stress.h"
#include "StressData.h"
#include "HardData.h"
#include <map>
#include <memory>
#include <functional>
#include <vector>
#include <string>
#include <unordered_map>
#include <QObject>
#include <QUndoStack>
#include <QDataStream>
#include <QStringList>

class TstProjectEdits;

namespace Module {

enum class BCEditResult { Changed, Unchanged, Rejected };

// Why updateStress refused. The message in whyNot is for the user; this is for callers that act on the cause.
enum class StressRefusal { None, Removed, InvalidName, WellRefused };

enum class GridAxisEditStatus {
  Applied,
  Unchanged,
  InvalidSize,
  InvalidSubdivision,
  CannotRemoveRefinement,
  SizeLimitExceeded,
  UnrepresentableCoordinates,
  Failed
};

struct GridAxisEditResult {
  GridAxisEditStatus status = GridAxisEditStatus::Failed;
  int row = -1; // zero-based when the rejection identifies a layer
  bool spacingChanged = false;
  bool refinementChanged = false;

  bool accepted() const { return status == GridAxisEditStatus::Applied || status == GridAxisEditStatus::Unchanged; }
};

// Node-indexed data of a project: BC assignments of every stress (stress id -> node -> bc) and
// initial-condition overrides.
struct NodeSnapshot {
  std::map<int, std::map<long, int>> bc;
  std::unordered_map<long, Model::State> overrides;
};

class GridEditCommand;
class ProjectManager;
struct PreparedGridEdit;
struct ProjectContents;

class MODULE_API ProjectUndoStack : public QUndoStack {
  Q_OBJECT

public slots:
  bool undo();
  bool redo();

private:
  friend class ProjectManager;
  void recordGridEdit(std::unique_ptr<GridEditCommand> command, PreparedGridEdit& edit, size_t byteBudget);
  // Publish Qt's stack notifications after the model and history have both committed. Each one goes through
  // `invoke`, so a caller can isolate a failing listener.
  template <class Invoke>
  void publishState(const bool wasClean, const Invoke& invoke) {
    invoke([&] { emit indexChanged(index()); });
    invoke([&] { emit canUndoChanged(canUndo()); });
    invoke([&] { emit undoTextChanged(undoText()); });
    invoke([&] { emit canRedoChanged(canRedo()); });
    invoke([&] { emit redoTextChanged(redoText()); });
    if (isClean() != wasClean) invoke([&] { emit cleanChanged(isClean()); });
  }
  // A grid step publishes the stack signals, then tells the manager the grid changed.
  void publishGridStep(ProjectManager& manager, bool withCells, bool wasClean);
  bool step(bool forward);
  using QUndoStack::setIndex;
};

/**
 * @brief Central business logic coordinator
 * Manages all domain logic and coordinates between data and presentation
 */
class MODULE_API ProjectManager : public QObject {
  Q_OBJECT

public:
  static ProjectManager& instance();

  // Prevent copying
  ProjectManager(const ProjectManager&) = delete;
  ProjectManager& operator=(const ProjectManager&) = delete;
  bool exportSimulationFiles(const std::string& directory, std::string& errorMessage) const;

  // Data accessors (read-only for presentation layer)
  const Model::GridData& gridData() const { return *gridData_; }
  const Model::MaterialData& materialData() const { return *materialData_; }
  const Model::BoundaryConditionData& bcData() const { return *bcData_; }
  const Model::TimeStepData& timeStepData() const { return *timeStepData_; }

  // Mutable accessors (for direct modification when needed)
  Model::GridData& gridData() { return *gridData_; }
  Model::MaterialData& materialData() { return *materialData_; }
  Model::BoundaryConditionData& bcData() { return *bcData_; }
  Model::TimeStepData& timeStepData() { return *timeStepData_; }

  // ========== Grid Operations ==========
  // The interactive cell limit, and the message that states it. The grid dialog shows the same text.
  static std::int64_t maxGridCells();
  static std::string gridLimitMessage();

  // On refusal returns false and, when `message` is given, the reason to show the user.
  bool createNewGrid(int nx, int ny, int nz, double dx, double dy, double dz, std::string* message = nullptr);

  bool createVariableGrid(const std::vector<double>& xSpacing,
                          const std::vector<double>& ySpacing,
                          const std::vector<double>& zSpacing,
                          double originX = 0.0,
                          double originY = 0.0,
                          double originZ = 0.0,
                          std::string* message = nullptr);

  // Largest subdivision count one layer accepts.
  static constexpr int kMaxRefinementLevel = 10;
  static constexpr int kUndoLimit = 50;
  // Grid commands keep the node data a refinement discards, which can reach tens of MB per step on a dense
  // grid. When the history would pass this budget the older history is dropped (the new edit stays undoable).
  static constexpr size_t kUndoByteBudget = size_t(512) << 20;
  void setUndoByteBudget(size_t bytes) { undoByteBudget_ = bytes; }
  // The one grid-axis edit: one axis spacing plus the displayed subdivision count per layer (1 = unrefined).
  // Undoable: validates, applies, and pushes one command restoring grid, materials and node assignments, so one
  // Apply can never push more than one command toward kUndoLimit. Emits gridChanged once.
  GridAxisEditResult applyDisplayedAxisEdit(char direction, const std::vector<double>& spacing,
                                           const std::vector<int>& subdivisions);
  // Rebuilds the VTK grid from the spacing and refinement held in GridData.
  bool rebuildGrid();
  vtkUnstructuredGrid* meshForDisplay();
  NodeSnapshot nodeSnapshot() const;

  // ========== Material Operations ==========
  bool assignMaterialToCells(const std::vector<long>& cellIds, int materialId, int* changedCount = nullptr);
  int addMaterial(const Model::MaterialDefinition& material);
  bool updateMaterial(int materialId, const Model::MaterialDefinition& material);
  // Cells currently assigned to the material (the in-use rule's usage)
  int materialCellCount(int materialId) const;
  // Undoable. Returns false (nothing changes) for ID 0, unknown ids, and materials with cellCount > 0.
  bool removeMaterial(int materialId);

  /**
   * @brief Get cell property value
   */
  double getCellProperty(long cellId, Model::HydroProperty property) const;

  /**
   * @brief Get all properties for a cell
   */
  Model::HydroPropertySet getCellProperties(long cellId) const;

  // ========== Boundary Condition Operations ==========
  // BC management
  int addBC(const Model::BoundaryCondition& bc);
  bool updateBC(int bcId, const Model::BoundaryCondition& bc);
  // Undoable: removes the BC and its assignments in every stress as one operation.
  bool removeBC(int bcId);
  // Distinct nodes assigned to the BC across all stresses (what removeBC would unassign).
  int bcAssignedNodeCount(int bcId) const;
  BCEditResult assignBCToNodes(int bcId, const std::vector<long>& nodeIds, int* changedCount = nullptr);
  BCEditResult removeNodeAssignments(const std::vector<long>& nodeIds, int* changedCount = nullptr);

  // ========== Time Step Operations ==========
  /// Commit the five values if TimeStepData accepts them; otherwise change nothing and put the reason in `message`.
  bool updateTimeStepSettings(double initialDt, double maxDt, double multiplier,
                              double totalTime, int reductionFactor, std::string* message = nullptr);
  bool addOutputTime(double time);
  bool removeOutputTime(size_t index);
  /// Replace the whole list, or change nothing and report the first time out of range in `rejected`.
  bool replaceOutputTimes(const std::vector<double>& times, double* rejected = nullptr);
  /// Choose which times the solver writes; otherwise change nothing and put the reason in `message`.
  bool setOutputControl(Model::TimeStepData::OutputMode mode, double interval, std::string* message = nullptr);

  // ========== Project Operations ==========
  void newProject();

  // Swaps decoded project contents (see ProjectCodec.h) in as the Project, clears the undo stack and emits
  // projectReplaced once. `contents` is left holding the previous members.
  void replaceContents(ProjectContents& contents);

  // Edit methods here fall into two groups: undoable (push an undo command, e.g. updateStress, updateModelSettings)
  // and history-clearing (commitHistoryClearingEdit, e.g. removeStress) (#283). tests/tst_edit_kinds.cpp pins each
  // edit's side by name; add a row there for every new edit method (a missing row is still a review item).
  // markDirty below also covers what the stack cannot track: a history-clearing edit, a failed undo or redo, and a
  // hard-data or initial-condition change made outside an undo command.
  // Most undoable edits have a test in tests/tst_project_edits.cpp that checks the edit restores the data and tracks
  // Dirty (grep the edit's name, or "_undoRedo").
  // See GLOSSARY.md: Dirty, History-clearing edit.

  // Dirty = the undo stack is off its clean (saved) state, or a non-undoable change happened since.
  bool isDirty() const { return nonUndoableDirty_ || !undoStack_->isClean(); }
  // Records a change the undo stack cannot track: a history-clearing edit, an undo or redo step that could not be
  // applied (dropUnless), or a hard-data or initial-condition change made outside an undo command.
  void markDirty();
  // The project was just saved: the current undo state becomes the clean one.
  void markClean();

  // Add settings access
  const Model::ModelSettings& modelSettings() const { return modelSettings_; }

  // Update model settings and mark project dirty
  bool updateModelSettings(const Model::ModelSettings& settings); // false, and nothing stored, if a value is out of range

  // Add initial condition access
  Model::InitialConditionData& initialConditionData() {
    return initialConditionData_;
  }

  const Model::InitialConditionData& initialConditionData() const {
    return initialConditionData_;
  }

  bool setUniformInitialHead(double head);
  bool setUniformInitialConcentration(double concentration);

  // Sets one node's initial-condition override. Returns false and changes nothing when the state is invalid or the
  // id is not a node of the current grid (the same rule the .vsp reader and writer apply).
  bool setNodeInitialState(long nodeId, const Model::State& state);
  bool replaceNodeInitialStates(const std::vector<std::pair<long, Model::State>>& states);

  // Initial-condition file (see GLOSSARY). Import stores every valid row as one undoable edit and merges: nodes
  // absent from the file keep their overrides. A Skipped row is counted in `report`, not stored. False, nothing
  // changed, with `error` set when there is no grid or the file cannot be read.
  bool importInitialConditionsFromFile(const std::string& filename, Model::InitialConditionFileReport& report,
                                       std::string& error);
  bool exportInitialConditionsToFile(const std::string& filename, std::string& error) const;

  // Apply flux: every node of the grid gets the stored uniform head and concentration with these fluxes, replacing
  // all overrides (one signal). False, nothing changed, for a non-finite flux or no grid.
  bool applyUniformToAllNodes(double flux, double soluteFlux);

  // Node editor commit: each entry carries only the fields the user changed. They are written over the node's
  // existing override (a node without one gains an override of just those fields). Atomic: one bad entry (invalid
  // value, id outside the grid) refuses the whole batch; one signal, only when something changed.
  bool applyNodeInitialEdits(const std::vector<std::pair<long, Model::State>>& edits);

  // Well operations
  Model::WellData& wellData() { return *wellData_; }
  const Model::WellData& wellData() const { return *wellData_; }
  int addWell(const Model::WellDefinition& well);
  bool updateWell(int wellId, const Model::WellDefinition& well);
  bool removeWell(int wellId);

  bool importWellsFromCSV(const std::string& filename, std::string& errorMessage);
  bool exportWellsToCSV(const std::string& filename, std::string& errorMessage) const;

  // Stress scenario operations
  Model::StressData& stressData() { return *stressData_; }
  const Model::StressData& stressData() const { return *stressData_; }

  int addStress(const Model::Stress& stress);
  int duplicateStress(int stressId);
  // Undoable edit of name and well assignments; nodeBCAssignments in `stress` are ignored.
  // Well assignments with no pumping and no monitoring are dropped first. Returns false, and changes nothing,
  // when the stress is unknown or invalid after that.
  // On refusal, *whyNot (if given) gets a message for the user, and *kind (if given) gets the cause.
  bool updateStress(int stressId, const Model::Stress& stress, std::string* whyNot = nullptr,
                    StressRefusal* kind = nullptr);
  bool removeStress(int stressId); // addStress/removeStress clear the undo history (see .cpp)
  bool moveStress(int stressId, int newPosition);

  // Hard data operations
  Model::HardData& hardData() { return *hardData_; }
  const Model::HardData& hardData() const { return *hardData_; }

  int addHardDataPoint(const Model::HardDataPoint& point);
  bool updateHardDataPoint(int index, const Model::HardDataPoint& point);
  bool removeHardDataPoint(int index);

  bool importHardDataFromCSV(const std::string& filename, std::string& errorMsg);
  bool exportHardDataToCSV(const std::string& filename, std::string& errorMsg) const;

  // Well assignments in stress
  // On refusal, *whyNot (if given) gets a message for the user, as for updateStress.
  bool assignWellToStress(int stressId, int wellId, const Model::WellStressAssignment& assignment,
                          std::string* whyNot = nullptr);
  bool removeWellFromStress(int stressId, int wellId, std::string* whyNot = nullptr);

  const Model::WellStressAssignment* getWellAssignment(int stressId, int wellId) const;

  // ========== Undo/Redo Support ==========
  ProjectUndoStack* undoStack() { return undoStack_.get(); }
  const ProjectUndoStack* undoStack() const { return undoStack_.get(); }

signals:
  void materialAssignmentsChanged();
  void bcAssignmentsChanged();
  // Spacing or refinement changed (also on undo/redo): views rebuild from GridData.
  void gridChanged(bool spacingOnly = false);
  // isDirty() changed (edit, undo/redo, save, load, new project).
  void dirtyChanged(bool dirty);
  // The whole Project was replaced (successful load, new Project, grid replacement). Emitted once, after state and
  // Dirty status are final; a failed open emits nothing.
  void projectReplaced();
  // Undo or redo changed the model settings, time stepping or output control. The edit itself does not emit it:
  // its caller refreshes its own view.
  void settingsRestoredByHistory();

private:
  ProjectManager();
  // Why a candidate stress cannot be saved. Names the failing well, not its internal id.
  // Commits initial-condition overrides as one undoable edit; see the .cpp for the rules.
  bool commitInitialConditions(const std::map<long, std::optional<Model::State>>& desired);

  // Data storage
  std::unique_ptr<Model::GridData> gridData_;
  std::unique_ptr<Model::MaterialData> materialData_;
  std::unique_ptr<Model::BoundaryConditionData> bcData_;
  std::unique_ptr<Model::TimeStepData> timeStepData_;
  std::unique_ptr<Model::WellData> wellData_;
  std::unique_ptr<Model::StressData> stressData_;
  std::unique_ptr<Model::HardData> hardData_;

  // Undo/Redo support
  std::unique_ptr<ProjectUndoStack> undoStack_;

  // Project state
  bool nonUndoableDirty_{false};
  bool lastDirty_{false};
  size_t undoByteBudget_{kUndoByteBudget};
  bool replacingData_{false}; // newProject/load rebuild the data: initial-condition signals are not edits
  bool holdDirtySignal_{false}; // a multi-step change (grid replacement) publishes only its final dirty state
  void emitIfDirtyChanged();
  // Pushes an undoable replacement of every hard-data point with `after`.
  void pushHardDataEdit(const QString& text, std::vector<Model::HardDataPoint> after);
  // Runs `edit` on the wells and pushes it as one undoable step.
  void pushWellEdit(const QString& text, const std::function<void()>& edit);
  // Applies `after` and pushes it as one undoable step; undo and redo emit settingsRestoredByHistory.
  void pushTimeStepEdit(const QString& text, const Model::TimeStepData& after);
  // Pushes an undoable uniform initial-condition change from `before` to `after` through `set`; no-op if equal.
  void pushUniformInitialEdit(double before, double after, bool (Model::InitialConditionData::*set)(double));
  // Edits a copy of the output times and pushes it only if the output times changed.
  void editOutputTimes(const QString& text, const std::function<void(Model::TimeStepData&)>& change);
  // Runs `change` with replacingData_ set, so the stack-tracked data it writes is not marked dirty.
  void applyTrackedByStack(const std::function<void()>& change);
  // Sets the model settings and re-derives the cell values that follow the model type.
  void applyModelSettings(const Model::ModelSettings& settings);
  // A history-clearing edit (GLOSSARY): runs `change`, drops the undo history and leaves the Project
  // Dirty, publishing only the final dirty state.
  int insertStress(const Model::Stress& prepared);
  void commitHistoryClearingEdit(const std::function<void()>& change);
  // Runs one notification after a replacement or history-clearing edit commits; a throwing listener is logged, not
  // propagated.
  static void notifyReplacement(const std::function<void()>& callback);

  // Holds dirtyChanged while alive, then publishes the final state once (nothing if it did not change).
  class DirtyBatch {
  public:
    explicit DirtyBatch(ProjectManager& pm) : pm_(pm) { pm_.holdDirtySignal_ = true; }
    ~DirtyBatch() {
      pm_.holdDirtySignal_ = false;
      // A destructor must not throw: a failing listener is reported, not propagated.
      notifyReplacement([this] { pm_.emitIfDirtyChanged(); });
    }
    DirtyBatch(const DirtyBatch&) = delete;
    DirtyBatch& operator=(const DirtyBatch&) = delete;

  private:
    ProjectManager& pm_;
  };

  // Nodes of the current grid in the refined numbering (0 without a grid): the valid override id range.
  long initialConditionNodeCount() const;

  void replaceGrid(const vtkSmartPointer<vtkUnstructuredGrid>& grid,
                   const std::vector<double>& xSpacing, const std::vector<double>& ySpacing,
                   const std::vector<double>& zSpacing, double originX, double originY, double originZ);
  void notifyGridEdit(bool withCells);
  // Test seam at the commit boundary, after preparation and before publishing anything.
  void (*gridEditCommitProbe_)() = nullptr;
  friend class ::TstProjectEdits;
  friend struct GridState;
  friend class ProjectUndoStack;
  friend class UpdateMaterialCommand;
  // Writes a material definition and its cells without marking Dirty or pushing undo: the caller owns both.
  // fields: random fields to restore in place of generating them (undo and redo); nullptr generates.
  bool writeMaterial(int materialId, const Model::MaterialDefinition& material,
                     const Model::MaterialData::RandomFieldState* fields = nullptr);

  Model::ModelSettings modelSettings_;
  Model::InitialConditionData initialConditionData_;
};

} // namespace Module
