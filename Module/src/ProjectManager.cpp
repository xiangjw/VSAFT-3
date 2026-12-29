#include "ProjectManager.h"
#include "SimulationEligibility.h"
#include "ProjectFile.h"
#include "ReplaceableState.h"
#include "ProjectCodec.h"
#include "BaseCellMap.h"
#include "CellProvenance.h"
#include "GridBuilder.h"
#include "GridData.h"
#include "SimulationMesh.h"
#include "SimulationInput.h"
#include "MaterialData.h"
#include "BoundaryConditionData.h"
#include "TimeStepData.h"
#include "WellData.h"
#include "Stress.h"
#include "HardData.h"
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QSaveFile>
#include <QTemporaryDir>
#include "UndoCommands.h"
#include <QUndoStack>
#include <QScopedValueRollback>
#include <QSignalBlocker>
#include <numeric>
#include <ranges>
#include <algorithm>
#include <cmath>
#include <map>
#include <limits>
#include <new>
#include <optional>
#include <set>
#include <unordered_set>
#include <utility>
#include <vtkUnstructuredGrid.h>
using Model::GridData;
using Model::MaterialData;
using Model::MaterialDefinition;
using Model::BoundaryConditionData;
using Model::BoundaryCondition;
using Model::TimeStepData;
using Model::GridBuilder;

namespace Module {

namespace {
bool sameMaterialDefinition(const MaterialDefinition& current, const MaterialDefinition& updated) {
  return current.name() == updated.name() && current.color() == updated.color() &&
         current.isHomogeneous() == updated.isHomogeneous() &&
         current.constitutiveModel() == updated.constitutiveModel() &&
         current.getEstimationFlags() == updated.getEstimationFlags() &&
         std::ranges::equal(current.properties(), updated.properties(), [](const auto& left, const auto& right) {
           return left.first == right.first && sameProperty(left.second, right.second);
         });
}

// Runs `write` only if `candidate` differs from `stored`; otherwise returns true without writing, so the project
// stays clean. `write` returns whether the write succeeded. Used by updateBC, updateHardDataPoint and updateWell;
// updateTimeStepSettings and updateModelSettings keep their own guards.
template <typename T, typename Write>
bool writeIfChanged(const T& stored, const T& candidate, Write&& write) {
  if (stored == candidate) return true;
  return write();
}

class EditStressCommand final : public QUndoCommand {
public:
  EditStressCommand(Model::StressData& data, int id, const Model::Stress& before, const Model::Stress& after)
      : data_(data), id_(id), before_(before), after_(after) {
    setText("Edit stress");
  }

  void undo() override { apply(before_); }
  void redo() override { apply(after_); }

private:
  void apply(const Model::Stress& state) {
    if (const auto* current = data_.getStress(id_)) {
      auto updated = state;
      updated.nodeBCAssignments = current->nodeBCAssignments;
      data_.updateStress(id_, updated);
    }
  }
  Model::StressData& data_;
  int id_;
  Model::Stress before_;
  Model::Stress after_;
};

class EditInitialConditionsCommand final : public QUndoCommand {
public:
  using Changes = std::map<long, std::optional<Model::State>>;
  using Apply = std::function<void(const Changes&)>;

  EditInitialConditionsCommand(Changes before, Changes after, Apply apply)
      : before_(std::move(before)), after_(std::move(after)), apply_(std::move(apply)) {
    setText("Edit initial conditions");
  }

  void undo() override { apply_(before_); }
  void redo() override { apply_(after_); }

private:
  Changes before_;
  Changes after_;
  Apply apply_;
};

// Swaps a whole value: redo applies `after`, undo applies `before`. When the push applies the edit (`OnPush`), `apply`
// must be idempotent (moveStress, the uniform initial conditions, hard data and wells use it this way:
// moveStress_undoRedoRestoresTheOrderAndTracksDirty, applyUniformInitialConditionsCanBeUndone). With `BeforePush` the
// edit is already in place when pushed and the first redo does nothing (time stepping, model settings).
// Every call site passes one explicitly: pushTimeStepEdit and updateModelSettings write first (BeforePush); the uniform
// initial conditions, moveStress, pushHardDataEdit and pushWellEdit let the push apply it (OnPush). pushWellEdit runs
// the edit with signals blocked, so wellsChanged fires once, on the push.
enum class EditApplied { OnPush, BeforePush };

template <typename T>
class EditValueCommand final : public AppliedBeforePushCommand {
public:
  EditValueCommand(const QString& text, T before, T after, std::function<void(const T&)> apply,
                   const EditApplied applied)
      : before_(std::move(before)), after_(std::move(after)), apply_(std::move(apply)) {
    setText(text);
    if (applied == EditApplied::OnPush) applyOnPush();
  }
  void undo() override { apply_(before_); }

private:
  void reapply() override { apply_(after_); }

  T before_;
  T after_;
  std::function<void(const T&)> apply_;
};
}

// ========== Singleton Instance ==========

ProjectManager& ProjectManager::instance() {
  static ProjectManager instance;
  return instance;
}

ProjectManager::ProjectManager()
  : gridData_(std::make_unique<GridData>()),
    materialData_(std::make_unique<MaterialData>()),
    bcData_(std::make_unique<BoundaryConditionData>()),
    timeStepData_(std::make_unique<TimeStepData>()),
    wellData_(std::make_unique<Model::WellData>()),
    stressData_(std::make_unique<Model::StressData>()),
    hardData_(std::make_unique<Model::HardData>()),
    undoStack_(std::make_unique<ProjectUndoStack>()) {
  connect(undoStack_.get(), &QUndoStack::cleanChanged, this, &ProjectManager::emitIfDirtyChanged);
  // Initial-condition edits are undoable: the uniform setters and commitInitialConditions push undo commands, and
  // their apply step runs under replacingData_, so the stack tracks them. This connection is the backstop for a
  // change made outside an undo command (a direct write to the data): it still dirties the project. The data emits
  // only for an actual change (a renumbering by a grid edit blocks it); load and newProject end clean themselves
  // (the whole-data replacement they do is not an edit, so it is not tracked while it runs).
  connect(&initialConditionData_, &Model::InitialConditionData::initialConditionsChanged, this, [this] {
    if (!replacingData_) markDirty();
  });
  // Hard-data edits are undoable too (pushHardDataEdit applies under replacingData_); like the initial conditions,
  // a change made outside an undo command still dirties the project.
  connect(hardData_.get(), &Model::HardData::hardDataChanged, this, [this] {
    if (!replacingData_) markDirty();
  });
  // Qt marks the stack never-clean when the saved state is dropped, so isDirty() stays true then.
  undoStack_->setUndoLimit(kUndoLimit);

  // Initialize with default materials immediately (before any grid exists)
  materialData_->initializeWithDefaultMaterial(0); // 0 cells initially

  // Note: NO default BCs are created (per requirements)
}

// ========== Grid Operations ==========
// NOTE: Grid operations are implemented in GridManager.cpp

// ========== Material Operations ==========

bool ProjectManager::assignMaterialToCells(const std::vector<long>& cellIds, const int materialId, int* changedCount) {
  if (changedCount) *changedCount = 0;
  // Validate material exists (0 is valid for "Not Used")
  if (materialId != 0 && !materialData_->getMaterial(materialId)) {
    return false;
  }
  // No target is not an edit: pushing would drop the redo history and mark the project dirty.
  if (cellIds.empty()) {
    return false;
  }

  // Validate cell IDs are within grid bounds
  int totalCells = gridData_->getTotalCellsWithRefinement();
  for (long cellId : cellIds) {
    if (cellId < 0 || cellId >= totalCells) {
      return false;
    }
  }

  const auto base = CellBase::live(*gridData_, *materialData_, modelSettings_);
  const auto cellChanges = [&](const long cellId) {
    // An override counts even when it equals the Material value: assignment clears it (resetToMaterial).
    if (materialData_->getCellMaterialId(cellId) != materialId) return true;
    if (gridData_->cellPropertyMask(cellId).any()) return true;
    return !sameProperties(gridData_->getCellProperties(static_cast<int>(cellId)),
                           base.baseProperties(cellId, materialId));
  };
  std::unordered_set<long> seen;
  std::vector<long> changedCells;
  for (const long cellId : cellIds) {
    if (seen.insert(cellId).second && cellChanges(cellId)) changedCells.push_back(cellId);
  }
  if (changedCells.empty()) return true;

  // The command applies ids and hydraulic properties (push runs redo()); undo/redo restore both.
  undoStack_->push(new AssignMaterialCommand(changedCells, materialId, this));
  if (changedCount) *changedCount = static_cast<int>(changedCells.size());

  return true;
}

int ProjectManager::addMaterial(const MaterialDefinition& material) {
  if (!material.isValid()) {
    return -1;
  }

  const int newId = materialData_->addMaterial(material);
  // The stored copy carries the assigned id, so undo and redo re-add it under the same id. The push marks the
  // project Dirty (materialEdits_undoRedoTrackDirtyAndSignals, tst_materials_panel
  // addSelectsMaterialAndDirtiesProject); the invalid-material return changes nothing.
  undoStack_->push(new AddMaterialCommand(newId, *materialData_->getMaterial(newId), this));
  return newId;
}

bool ProjectManager::updateMaterial(const int materialId, const MaterialDefinition& material) {
  const auto* current = materialData_->getMaterial(materialId);
  if (!current || !material.isValid()) {
    return false;
  }
  const MaterialDefinition previous = *current;

  bool gridExists = gridData_->isInitialized();

  // Check every cell has a property slot before touching the material: a write failing after the
  // definition changed would leave the update half applied.
  std::vector<long> affectedCells;
  if (gridExists) {
    affectedCells = materialData_->getCellsWithMaterial(materialId);
    const long slotCount = gridData_->cellPropertyCount(); // not "slots": Qt macro
    if (std::ranges::any_of(affectedCells, [slotCount](const long id) { return id < 0 || id >= slotCount; })) {
      return false;
    }
  }

  const auto base = CellBase::live(*gridData_, *materialData_, modelSettings_);
  const auto assignedProperties = [&](const long cellId) { return base.baseProperties(cellId, materialId); };
  if (sameMaterialDefinition(previous, material) && std::ranges::all_of(affectedCells, [&](const long cellId) {
        const auto mask = gridData_->cellPropertyMask(cellId);
        return overriddenProperties(gridData_->cellProperties()[cellId], mask, assignedProperties(cellId)) == mask;
      })) {
    return true;
  }

  // A homogeneous material has no fields, so an edit that stays homogeneous keeps no copy of the cache.
  // ponytail: copies the whole field cache twice per random-material edit; keep only this material's fields if
  // undo memory matters.
  const bool hasFields = !previous.isHomogeneous() || !material.isHomogeneous();
  std::optional<Model::MaterialData::RandomFieldState> fieldsBefore;
  if (hasFields) fieldsBefore = materialData_->saveRandomFields();
  if (!writeMaterial(materialId, material)) {
    return false;
  }
  std::optional<Model::MaterialData::RandomFieldState> fieldsAfter;
  if (hasFields) fieldsAfter = materialData_->saveRandomFields();
  // The push marks the project Dirty: the command's first redo is a no-op (AppliedBeforePushCommand), so push moves the
  // stack index, which isDirty() follows (materialEdits_undoRedoTrackDirtyAndSignals,
  // materialEditsTrackDirtyStateAcrossSaveAndNoOps). The early returns above change nothing. Keep the stored copy,
  // as AddMaterialCommand does: redo writes what the model holds.
  undoStack_->push(new UpdateMaterialCommand(materialId, {previous, std::move(fieldsBefore)},
                                             {*materialData_->getMaterial(materialId), std::move(fieldsAfter)}, this));
  return true;
}

bool ProjectManager::writeMaterial(const int materialId, const MaterialDefinition& material,
                                   const Model::MaterialData::RandomFieldState* fields) {
  // Marks nothing Dirty: the stack index move from the command push that follows each write is what marks the
  // project Dirty (see updateMaterial).
  const bool gridExists = gridData_->isInitialized();
  std::vector<long> affectedCells;
  if (gridExists) affectedCells = materialData_->getCellsWithMaterial(materialId);

  // Base grid (ignoring refinement) as the random fields see it
  // No grid when restoring: an imported field is not regenerable from its seed, so undo and redo put back the saved one.
  std::optional<Model::MaterialData::FieldGrid> field;
  if (gridExists && !fields) field = gridData_->fieldGrid();

  // MaterialData handles all the update logic internally with uniform spacing
  const bool success = materialData_->updateMaterial(materialId, material, field);
  if (success && fields) materialData_->restoreRandomFields(*fields);

  if (success && gridExists) {
    inheritCellsFromMaterial(*gridData_, *materialData_, modelSettings_, affectedCells);
    emit gridData_->cellPropertiesChanged();
  }
  return success;
}

int ProjectManager::materialCellCount(const int materialId) const {
  return materialData_->countCellsWithMaterial(materialId);
}

bool ProjectManager::removeMaterial(const int materialId) {
  // Don't allow removing "Not Used" (ID 0), unknown materials, or materials still assigned to cells
  if (materialId <= 0 || !materialData_->getMaterial(materialId) || materialCellCount(materialId) > 0) {
    return false;
  }

  undoStack_->push(new RemoveMaterialCommand(materialId, *materialData_->getMaterial(materialId), this));
  return true;
}

// ========== Boundary Condition Operations ==========

int ProjectManager::addBC(const BoundaryCondition& bc) {
  if (!bc.isValid()) {
    return -1;
  }
  BoundaryCondition stored = bc;
  stored.setId(bcData_->addBC(bc));
  // `stored` is the added BC with its assigned id, so undo and redo re-add it under the same id. The push marks the
  // project Dirty (addBC_undoRedoRestoresTheBCAndTracksDirty).
  undoStack_->push(new AddBCCommand(stored, this));
  return stored.getId();
}

bool ProjectManager::removeBC(const int bcId) {
  if (bcId <= 0 || !bcData_->getBC(bcId)) {
    return false;
  }

  undoStack_->push(new RemoveBCCommand(bcId, this));
  return true;
}

int ProjectManager::bcAssignedNodeCount(const int bcId) const {
  std::set<long> nodes;
  for (const auto& stress : stressData_->getAllStresses()) {
    for (const auto& [nodeId, assignedBCId] : stress.nodeBCAssignments) {
      if (assignedBCId == bcId) {
        nodes.insert(nodeId);
      }
    }
  }
  return static_cast<int>(nodes.size());
}

bool ProjectManager::updateBC(const int bcId, const BoundaryCondition& bc) {
  const auto* current = bcData_->getBC(bcId);
  if (!current || !bc.isValid()) {
    return false;
  }
  auto normalized = bc;
  normalized.setId(bcId); // the stored id is kept, so an unset id in the argument is not a change
  return writeIfChanged(*current, normalized, [&] {
    const BoundaryCondition previous = *current;
    if (!bcData_->updateBC(bcId, normalized)) return false; // bcData_ emits bcsChanged()
    // The push marks the project Dirty (updateBC_undoRedoRestoresTheDefinitionAndTracksDirty).
    undoStack_->push(new UpdateBCCommand(previous, *bcData_->getBC(bcId), this));
    return true;
  });
}


BCEditResult ProjectManager::assignBCToNodes(const int bcId, const std::vector<long>& nodeIds, int* changedCount) {
  if (changedCount) *changedCount = 0;
  // Check if BC exists
  if (!bcData_->getBC(bcId)) {
    return BCEditResult::Rejected;
  }

  // Get current stress
  auto* currentStress = stressData_->getCurrentStress();
  if (!currentStress) {
    return BCEditResult::Rejected;
  }

  // Validate node IDs
  int totalNodes = gridData_->totalRefinedNodes();
  for (long nodeId : nodeIds) {
    if (nodeId < 0 || nodeId >= totalNodes) {
      return BCEditResult::Rejected;
    }
  }

  // Only nodes that change count: an assignment that is already in place is not an edit (no undo step, no dirty,
  // no redo history dropped).
  std::vector<long> changing;
  for (const long nodeId : nodeIds) {
    const auto it = currentStress->nodeBCAssignments.find(nodeId);
    if (it == currentStress->nodeBCAssignments.end() || it->second != bcId) {
      changing.push_back(nodeId);
    }
  }
  if (changing.empty()) {
    return BCEditResult::Unchanged;
  }

  // Undoable: grid-edit and BC-delete snapshots rely on every node assignment being in the history.
  undoStack_->push(new NodeBCEditCommand(currentStress->id, changing, bcId, this));
  if (changedCount) *changedCount = static_cast<int>(changing.size());
  return BCEditResult::Changed;
}

BCEditResult ProjectManager::removeNodeAssignments(const std::vector<long>& nodeIds, int* changedCount) {
  if (changedCount) *changedCount = 0;
  // Get current stress
  const auto* currentStress = stressData_->getCurrentStress();
  if (!currentStress) {
    return BCEditResult::Rejected;
  }

  std::vector<long> assigned; // clearing a node with no BC changes nothing: no undo step, no redo dropped
  for (const long nodeId : nodeIds) {
    if (currentStress->nodeBCAssignments.contains(nodeId)) {
      assigned.push_back(nodeId);
    }
  }
  if (assigned.empty()) return BCEditResult::Unchanged;

  undoStack_->push(new NodeBCEditCommand(currentStress->id, assigned, -1, this));
  if (changedCount) *changedCount = static_cast<int>(assigned.size());
  return BCEditResult::Changed;
}

// ========== Time Step Operations ==========

bool ProjectManager::updateTimeStepSettings(const double initialDt, const double doubleMaxDt, const double multiplier,
                                            const double totalTime,
                                            const int reductionFactor, std::string* message) {
  // The rule is TimeStepData's own, the one eligibility applies at Run: validate a copy, commit only if it passes.
  TimeStepData candidate = *timeStepData_;
  candidate.setInitialTimeStep(initialDt);
  candidate.setMaximumTimeStep(doubleMaxDt);
  candidate.setTimeStepMultiplier(multiplier);
  candidate.setTotalSimulationTime(totalTime);
  candidate.setReductionFactor(reductionFactor);
  if (message) *message = candidate.baseTimeSteppingMessage();
  if (!candidate.baseTimeSteppingMessage().empty()) return false;
  if (candidate == *timeStepData_) return true; // writing back the stored values changes nothing

  pushTimeStepEdit("Edit time stepping", candidate);
  return true;
}

// Time stepping and output control are one small value, so each edit stores it whole before and after.
void ProjectManager::pushTimeStepEdit(const QString& text, const TimeStepData& after) {
  TimeStepData before = *timeStepData_;
  *timeStepData_ = after;
  undoStack_->push(new EditValueCommand<TimeStepData>(
      text, std::move(before), after,
      [this](const TimeStepData& value) {
        *timeStepData_ = value;
        emit settingsRestoredByHistory();
      },
      EditApplied::BeforePush));
}

// Edits a copy of the time stepping and pushes it when the output times change (a duplicate changes nothing).
void ProjectManager::editOutputTimes(const QString& text, const std::function<void(TimeStepData&)>& change) {
  TimeStepData candidate = *timeStepData_;
  change(candidate);
  if (candidate.outputTimes() != timeStepData_->outputTimes()) pushTimeStepEdit(text, candidate);
}

bool ProjectManager::addOutputTime(const double time, std::string* const message) {
  if (message) message->clear();
  // The solver's check_input rejects a forward-run output time below dt or beyond tmax.
  if (!timeStepData_->isOutputTimeInRange(time)) {
    if (message) *message = "Output times must be between the initial time step and the total simulation time";
    return false;
  }
  editOutputTimes("Add output time", [time](TimeStepData& candidate) { candidate.addOutputTime(time); });
  return true;
}

bool ProjectManager::replaceOutputTimes(const std::vector<double>& times, std::string* const message) {
  if (message) message->clear();
  for (const double time : times) {
    if (!timeStepData_->isOutputTimeInRange(time)) {
      if (message) {
        *message = QString("Output time %1 is outside [%2, %3].")
                       .arg(time).arg(timeStepData_->initialTimeStep()).arg(timeStepData_->totalSimulationTime())
                       .toStdString();
      }
      return false;
    }
  }
  editOutputTimes("Import output times", [&times](TimeStepData& candidate) {
    candidate.clearOutputTimes();
    for (const double time : times) candidate.addOutputTime(time); // sorted, duplicates merged
  });
  return true;
}

bool ProjectManager::removeOutputTime(const size_t index) {
  if (index >= timeStepData_->outputTimes().size()) return false;
  editOutputTimes("Remove output time", [index](TimeStepData& candidate) { candidate.removeOutputTime(index); });
  return true;
}

bool ProjectManager::setOutputControl(const TimeStepData::OutputMode mode, const double interval,
                                      std::string* message) {
  TimeStepData candidate = *timeStepData_;
  candidate.setOutputMode(mode);
  candidate.setOutputInterval(interval);
  // Only the interval is checked here: user-specified times are guarded as they are added.
  const auto reason = mode == TimeStepData::OutputMode::Interval ? candidate.outputControlMessage() : std::string();
  if (message) *message = reason;
  if (!reason.empty()) return false;
  if (candidate.outputMode() == timeStepData_->outputMode() && interval == timeStepData_->outputInterval()
      && timeStepData_->hasChosenOutputMode()) {
    return true;
  }
  pushTimeStepEdit("Edit output control", candidate);
  return true;
}

// ========== Project Operations ==========

void ProjectManager::newProject() {
  // A new Project is a default-built ProjectContents swapped in like a loaded one, so nothing of the old Project survives.
  ProjectContents defaults;
  replaceContents(defaults);
}

void ProjectManager::replaceContents(ProjectContents& c) {
  const bool wasClean = undoStack_->isClean();
  const bool wasHoldingDirtySignal = holdDirtySignal_;
  holdDirtySignal_ = true;
  replacingData_ = true;
  gridData_->swapData(*c.gridData);
  materialData_->swapData(*c.materialData);
  bcData_->swapData(*c.bcData);
  wellData_->swapData(*c.wellData);
  stressData_->swapData(*c.stressData);
  hardData_->swapData(*c.hardData);
  initialConditionData_.swapData(c.initialConditionData);
  std::swap(*timeStepData_, *c.timeStepData);
  std::swap(modelSettings_, c.modelSettings);
  {
    const QSignalBlocker blocker(undoStack_.get());
    undoStack_->clear();
  }
  // Repairs leave the opened project different from its file on disk.
  nonUndoableDirty_ = !c.repairs.empty();
  replacingData_ = false;
  undoStack_->publishState(wasClean, &ProjectManager::notifyReplacement);
  holdDirtySignal_ = wasHoldingDirtySignal;
  notifyReplacement([&] { emitIfDirtyChanged(); });
  // One notification, after state and Dirty status are final; listeners refresh from it instead of per-member replays.
  notifyReplacement([&] { emit projectReplaced(); });
}

void ProjectManager::notifyReplacement(const std::function<void()>& callback) {
  try {
    callback();
  } catch (...) {
    qWarning("Project changed, but a notification handler failed");
  }
}

bool ProjectManager::updateModelSettings(const Model::ModelSettings& settings) {
  if (!settings.isValid()) {
    return false;
  }
  if (settings == modelSettings_) {
    return true; // writing back the stored value changes nothing, so the project stays clean
  }
  Model::ModelSettings before = modelSettings_;
  applyModelSettings(settings);
  undoStack_->push(new EditValueCommand<Model::ModelSettings>(
      "Edit settings", std::move(before), settings,
      [this](const Model::ModelSettings& value) {
        applyModelSettings(value);
        emit settingsRestoredByHistory();
      },
      EditApplied::BeforePush));
  return true;
}

void ProjectManager::applyModelSettings(const Model::ModelSettings& settings) {
  const bool inverseChanged = settings.isInverse() != modelSettings_.isInverse();
  modelSettings_ = settings;
  if (inverseChanged && gridData_->isInitialized()) {
    // An estimated property reads its mean in an inverse run and its random field otherwise: inherited Cell
    // values follow the model type, explicit overrides stay.
    inheritCellsFromMaterial(*gridData_, *materialData_, modelSettings_,
                             std::views::iota(0L, gridData_->cellPropertyCount()));
    emit gridData_->cellPropertiesChanged();
  }
}

long ProjectManager::initialConditionNodeCount() const {
  return gridData_->isInitialized() ? gridData_->totalRefinedNodes() : 0;
}

void ProjectManager::pushUniformInitialEdit(const double before, const double after,
                                            bool (Model::InitialConditionData::*set)(double)) {
  if (after == before) return;
  auto apply = [this, set](const double& value) {
    applyTrackedByStack([&] { (initialConditionData_.*set)(value); });
  };
  undoStack_->push(new EditValueCommand<double>("Edit uniform initial condition", before, after, std::move(apply),
                                                EditApplied::OnPush));
}

bool ProjectManager::setUniformInitialHead(double head) {
  if (!Model::InitialConditionData::isValidUniform(head, initialConditionData_.uniformConcentration())) return false;
  pushUniformInitialEdit(initialConditionData_.uniformHead(), head, &Model::InitialConditionData::setUniformHead);
  return true;
}

bool ProjectManager::setUniformInitialConcentration(double concentration) {
  if (!Model::InitialConditionData::isValidUniform(initialConditionData_.uniformHead(), concentration)) return false;
  pushUniformInitialEdit(initialConditionData_.uniformConcentration(), concentration,
                         &Model::InitialConditionData::setUniformConcentration);
  return true;
}

bool ProjectManager::setNodeInitialState(const long nodeId, const Model::State& state) {
  return replaceNodeInitialStates({{nodeId, state}});
}

// Each node in `desired` gets that override (none clears it). Nodes already holding that value are dropped, so an
// edit that changes nothing pushes nothing.
bool ProjectManager::commitInitialConditions(const std::map<long, std::optional<Model::State>>& desired) {
  const auto before = initialConditionData_.serialize();
  EditInitialConditionsCommand::Changes oldValues;
  EditInitialConditionsCommand::Changes newValues;
  for (const auto& [nodeId, value] : desired) {
    const auto oldEntry = before.nodeOverrides.find(nodeId);
    const std::optional<Model::State> oldValue =
        oldEntry == before.nodeOverrides.end() ? std::nullopt : std::optional(oldEntry->second);
    if (oldValue != value) {
      oldValues[nodeId] = oldValue;
      newValues[nodeId] = value;
    }
  }
  if (newValues.empty()) return true;
  auto apply = [this](const EditInitialConditionsCommand::Changes& changes) {
    auto values = initialConditionData_.serialize();
    for (const auto& [nodeId, value] : changes) {
      if (value) values.nodeOverrides[nodeId] = *value;
      else values.nodeOverrides.erase(nodeId);
    }
    applyTrackedByStack([&] { initialConditionData_.deserialize(values); });
  };
  undoStack_->push(new EditInitialConditionsCommand(std::move(oldValues), std::move(newValues), std::move(apply)));
  return true;
}

bool ProjectManager::replaceNodeInitialStates(const std::vector<std::pair<long, Model::State>>& states) {
  std::map<long, std::optional<Model::State>> desired;
  for (const auto& [nodeId, state] : states) {
    if (!Model::InitialConditionData::isValidEntry(nodeId, state, initialConditionNodeCount())) return false;
    desired[nodeId] = state;
  }
  return commitInitialConditions(desired);
}

bool ProjectManager::importInitialConditionsFromFile(const std::string& filename,
                                                     Model::InitialConditionFileReport& report, std::string& error) {
  std::vector<std::pair<long, Model::State>> states;
  if (!Model::InitialConditionData::readFile(filename, initialConditionNodeCount(), states, report, error)) return false;
  if (!replaceNodeInitialStates(states)) {
    error = "The initial conditions could not be stored.";
    return false;
  }
  return true;
}

bool ProjectManager::exportInitialConditionsToFile(const std::string& filename, std::string& error) const {
  if (initialConditionNodeCount() == 0) {
    error = "No grid: create a grid first.";
    return false;
  }
  return initialConditionData_.writeFile(filename, error);
}

bool ProjectManager::applyUniformToAllNodes(const double flux, const double soluteFlux) {
  const long count = initialConditionNodeCount();
  Model::State state;
  state.setHead(initialConditionData_.uniformHead());
  state.setFlux(flux);
  state.setConcentration(initialConditionData_.uniformConcentration());
  state.setSoluteFlux(soluteFlux);
  if (count == 0 || !Model::InitialConditionData::isValidEntry(0, state, count)) {
    return false;
  }
  // Every node gets the uniform state; overrides on nodes outside the grid are cleared.
  const auto before = initialConditionData_.serialize();
  std::map<long, std::optional<Model::State>> desired;
  for (const auto& [nodeId, previous] : before.nodeOverrides) {
    desired[nodeId] = std::nullopt;
  }
  for (long nodeId = 0; nodeId < count; ++nodeId) {
    desired[nodeId] = state;
  }
  return commitInitialConditions(desired);
}

bool ProjectManager::applyNodeInitialEdits(const std::vector<std::pair<long, Model::State>>& edits) {
  const long count = initialConditionNodeCount();
  for (const auto& [nodeId, state] : edits) {
    if (!Model::InitialConditionData::isValidEntry(nodeId, state, count)) return false;
  }
  const auto before = initialConditionData_.serialize();
  Model::InitialConditionData scratch;
  scratch.deserialize(before);
  if (!scratch.mergeNodeStates(edits)) return false;
  const auto after = scratch.serialize();
  std::map<long, std::optional<Model::State>> desired;
  for (const auto& [nodeId, state] : edits) {
    const auto newEntry = after.nodeOverrides.find(nodeId);
    desired[nodeId] = newEntry == after.nodeOverrides.end() ? std::nullopt : std::optional(newEntry->second);
  }
  return commitInitialConditions(desired);
}

// ========== Dirty State ==========

// An edit that cannot be undone (adding or removing a stress, removing a well, importing wells from CSV, replacing the
// grid) clears the history, so the stack cannot track it: markDirty keeps the project Dirty until the next save.
void ProjectManager::commitHistoryClearingEdit(const std::function<void()>& change) {
  const DirtyBatch batch(*this); // clearing history alone would publish a false clean before markDirty
  change();
  markDirty();
  const bool wasClean = undoStack_->isClean();
  {
    const QSignalBlocker quiet(undoStack_.get());
    undoStack_->clear();
  }
  undoStack_->publishState(wasClean, &ProjectManager::notifyReplacement); // the edit is committed: isolate listeners
}

void ProjectManager::markDirty() {
  nonUndoableDirty_ = true;
  emitIfDirtyChanged();
}

void ProjectManager::markClean() {
  undoStack_->setClean();
  nonUndoableDirty_ = false;
  emitIfDirtyChanged();
}

void ProjectManager::emitIfDirtyChanged() {
  if (holdDirtySignal_) return;
  const bool dirty = isDirty();
  if (dirty != lastDirty_) {
    lastDirty_ = dirty;
    emit dirtyChanged(dirty);
  }
}

// ========== Stress Operations ==========

int ProjectManager::addStress(const Model::Stress& stress) {
  if (!stress.isValid()) {
    return -1;
  }

  return insertStress(stress.preparedForSave());
}

int ProjectManager::duplicateStress(const int stressId) {
  const auto* source = stressData_->getStress(stressId);
  if (!source) return -1;

  // Legacy repairs can leave valid measurements on a well without a pumping or monitoring role.
  // Copy the source's assignments as they are, without assigning a role to those wells.
  for (const auto& [wellId, assignment] : source->wellAssignments) {
    if (wellId < 0 || !assignment.seriesProblem().empty()) return -1;
  }
  Model::Stress copy = *source;
  copy.name += " (Copy)";
  return insertStress(copy.preparedForSave());
}

int ProjectManager::insertStress(const Model::Stress& prepared) {
  // Grid-edit snapshots store node IDs for the stresses that existed at the time of the edit.
  int id = -1;
  commitHistoryClearingEdit([&] { id = stressData_->addStress(prepared); });
  return id;
}

bool ProjectManager::updateStress(const int stressId, const Model::Stress& stress, std::string* whyNot,
                                  StressRefusal* kind) {
  if (kind) *kind = StressRefusal::None;
  const auto* current = stressData_->getStress(stressId);
  if (!current) {
    if (whyNot) *whyNot = "The stress was removed.";
    if (kind) *kind = StressRefusal::Removed;
    return false;
  }

  // The stress dialog copies an empty entry (no pumping, no monitoring) for every well not yet in the stress.
  const Model::Stress candidate = stress.preparedForSave();
  const auto refusal = candidate.refusalOver(*current, [this](const int wellId) {
    const auto* well = wellData_->getWell(wellId);
    return well ? well->name() : std::to_string(wellId);
  });
  if (!refusal.empty()) {
    if (whyNot) *whyNot = refusal;
    if (kind) *kind = candidate.hasValidName() ? StressRefusal::WellRefused : StressRefusal::InvalidName;
    return false;
  }

  // Node BCs have their own undoable commands; this edits name and wells only.
  if (current->name == candidate.name && current->wellAssignments == candidate.wellAssignments) {
    return true;
  }
  undoStack_->push(new EditStressCommand(*stressData_, stressId, *current, candidate));
  return true;
}

bool ProjectManager::removeStress(const int stressId) {
  if (!stressData_->removeStress(stressId)) {
    return false;
  }
  commitHistoryClearingEdit([] {}); // snapshots must not outlive a structural stress edit
  return true;
}

bool ProjectManager::moveStress(const int stressId, const int newPosition) {
  if (!stressData_->getStress(stressId)) {
    return false;
  }
  const int from = stressData_->indexOf(stressId);
  if (!stressData_->moveStress(stressId, newPosition)) return true; // a move to the same place changes nothing
  // Undo and redo move it back to a stored position. moveStress returns false only for "already there", which is
  // what makes the first redo a no-op (moveStress_undoRedoRestoresTheOrderAndTracksDirty).
  undoStack_->push(new EditValueCommand<int>(
      "Move stress", from, stressData_->indexOf(stressId),
      [this, stressId](const int& position) { stressData_->moveStress(stressId, position); }, EditApplied::OnPush));
  return true;
}


// ========== Hard Data Operations ==========

// Hard data is a short list addressed by index, so each edit stores the whole list before and after it.
void ProjectManager::pushHardDataEdit(const QString& text, std::vector<Model::HardDataPoint> after) {
  auto before = hardData_->getAllDataPoints();
  if (before == after) return; // nothing changes, so no undo step and no Dirty (importIdenticalHardDataIsNoOp)
  auto apply = [this](const std::vector<Model::HardDataPoint>& points) {
    applyTrackedByStack([&] { hardData_->setDataPoints(points); }); // the stack, not markDirty, tracks this edit
  };
  undoStack_->push(new EditValueCommand<std::vector<Model::HardDataPoint>>(
      text, std::move(before), std::move(after), std::move(apply), EditApplied::OnPush));
}

int ProjectManager::addHardDataPoint(const Model::HardDataPoint& point) {
  if (!point.entryMessage().empty()) { // new input: also the table range check
    return -1;
  }
  auto points = hardData_->getAllDataPoints();
  points.push_back(point);
  pushHardDataEdit("Add hard data point", std::move(points));
  return hardData_->count() - 1;
}

bool ProjectManager::updateHardDataPoint(const int index, const Model::HardDataPoint& point) {
  const auto* current = hardData_->getDataPoint(index);
  if (!point.entryMessage().empty() || !current) {
    return false;
  }
  return writeIfChanged(*current, point, [&] {
    auto points = hardData_->getAllDataPoints();
    points[static_cast<size_t>(index)] = point;
    pushHardDataEdit("Edit hard data point", std::move(points));
    return true;
  });
}

bool ProjectManager::removeHardDataPoint(const int index) {
  if (!hardData_->getDataPoint(index)) {
    return false;
  }
  auto points = hardData_->getAllDataPoints();
  points.erase(points.begin() + index);
  pushHardDataEdit("Remove hard data point", std::move(points));
  return true;
}

bool ProjectManager::importHardDataFromCSV(const std::string& filename, std::string& errorMessage) {
  // Tests: hardDataEdits_undoRedoRestoreThePointsAndTrackDirty (success), failedHardDataImportLeavesProjectCleanAndDataIntact
  // (failure).
  Model::HardData imported; // a bad file changes nothing
  if (!imported.importFromCSV(filename, errorMessage)) return false;
  pushHardDataEdit("Import hard data", imported.getAllDataPoints());
  return true;
}

bool ProjectManager::exportHardDataToCSV(const std::string& filename, std::string& errorMessage) const {
  return hardData_->exportToCSV(filename, errorMessage);
}

int ProjectManager::addWell(const Model::WellDefinition& well) {
  if (!well.isValid()) {
    return -1;
  }

  // removeWell and importWellsFromCSV clear the history, so the snapshots in the stack never name a removed well.
  // Tests: removeWell_clearsHistoryAndStaysDirty, importWells_goodFileReplacesWellsAndClearsAssignmentsAndHistory.
  int newId = -1;
  pushWellEdit("Add well", [&] { newId = wellData_->addWell(well); });
  return newId;
}

// Runs `change` without dirty-marking: the undo stack tracks the edit, so the data's change signals must not mark it.
void ProjectManager::applyTrackedByStack(const std::function<void()>& change) {
  const QScopedValueRollback guard(replacingData_, true);
  change();
}

// Runs `edit` silently, then pushes the step; the push's first redo applies the result and emits wellsChanged once.
void ProjectManager::pushWellEdit(const QString& text, const std::function<void()>& edit) {
  auto before = wellData_->getAllWells();
  {
    const QSignalBlocker silent(wellData_.get());
    edit();
  }
  auto apply = [this](const std::vector<Model::WellDefinition>& wells) { wellData_->setWells(wells); };
  undoStack_->push(new EditValueCommand<std::vector<Model::WellDefinition>>(
      text, std::move(before), wellData_->getAllWells(), std::move(apply), EditApplied::OnPush));
}

bool ProjectManager::updateWell(const int wellId, const Model::WellDefinition& well) {
  const auto* current = wellData_->getWell(wellId);
  if (!current || !well.isValid()) {
    return false;
  }
  auto normalized = well;
  normalized.setId(wellId); // the stored id is kept, so an unset id in the argument is not a change
  return writeIfChanged(*current, normalized, [&] {
    pushWellEdit("Edit well", [&] { wellData_->updateWell(wellId, normalized); });
    return true;
  });
}

bool ProjectManager::removeWell(const int wellId) {
  if (!wellData_->getWell(wellId)) {
    return false;
  }
  commitHistoryClearingEdit([&] {
    stressData_->removeWellFromAllStresses(wellId);
    wellData_->removeWell(wellId);
  });
  return true;
}

bool ProjectManager::importWellsFromCSV(const std::string& filename, std::string& errorMessage) {
  Model::WellData imported; // a bad file changes nothing
  if (!imported.importFromCSV(filename, errorMessage)) {
    return false;
  }
  // New ids start from 1, so the old well assignments would point at other wells (or none).
  commitHistoryClearingEdit([&] {
    wellData_->takeWellsFrom(imported);
    stressData_->clearAllWellAssignments(); // stressesChanged last, so the table sees the new wells
  });
  return true;
}

bool ProjectManager::exportWellsToCSV(const std::string& filename, std::string& errorMessage) const {
  return wellData_->exportToCSV(filename, errorMessage);
}

// Single-assignment edits, one undo step each. Tested directly and used to build test fixtures;
// the GUI's stress dialog saves a whole stress through updateStress instead.
bool ProjectManager::assignWellToStress(const int stressId, const int wellId,
                                        const Model::WellStressAssignment& assignment, std::string* whyNot) {
  auto* stress = stressData_->getStress(stressId);
  if (!stress || !assignment.isValid()) {
    if (whyNot) *whyNot = !stress ? "The stress was removed." : assignment.validationMessage();
    return false;
  }

  auto updated = *stress;
  updated.assignWell(wellId, assignment);
  return updateStress(stressId, updated, whyNot);
}

bool ProjectManager::removeWellFromStress(const int stressId, const int wellId, std::string* whyNot) {
  auto* stress = stressData_->getStress(stressId);
  if (!stress) {
    if (whyNot) *whyNot = "The stress was removed.";
    return false;
  }

  auto updated = *stress;
  updated.removeWellAssignment(wellId);
  return updateStress(stressId, updated, whyNot);
}

const Model::WellStressAssignment* ProjectManager::getWellAssignment(const int stressId, const int wellId) const {
  auto* stress = stressData_->getStress(stressId);
  if (!stress)
    return nullptr;

  return stress->getWellAssignment(wellId);
}

bool ProjectManager::exportSimulationFiles(const std::string& destination, std::string& errorMessage) const {
  // Build the mesh once, only when the Grid and Materials allow one; the eligibility check reuses it.
  if (!gridData_->isValid() || materialData_->materialCount() <= 0) {
    errorMessage = assessSimulationInput(*this).blocking.join(QLatin1Char('\n')).toStdString();
    return false;
  }
  auto* grid = gridData_->grid();
  const Model::SimulationMesh mesh(grid, *materialData_);
  if (const auto eligibility = assessSimulationInput(*this, &mesh); !eligibility.canRun()) {
    errorMessage = eligibility.blocking.join(QLatin1Char('\n')).toStdString();
    return false;
  }
  return publishSimulationInput(*this, mesh, destination, errorMessage);
}

// ========== Cell Property Operations ==========

double ProjectManager::getCellProperty(const long cellId, const Model::HydroProperty property) const {
  return gridData_->getCellProperty(static_cast<int>(cellId), property);
}

Model::HydroPropertySet ProjectManager::getCellProperties(const long cellId) const {
  return gridData_->getCellProperties(static_cast<int>(cellId));
}

} // namespace Module
