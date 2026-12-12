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

class EditUniformInitialCommand final : public QUndoCommand {
public:
  EditUniformInitialCommand(double before, double after, std::function<void(double)> apply)
      : before_(before), after_(after), apply_(std::move(apply)) {
    setText("Edit uniform initial condition");
  }
  void undo() override { apply_(before_); }
  void redo() override { apply_(after_); }
private:
  double before_;
  double after_;
  std::function<void(double)> apply_;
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
  // Initial-condition edits are not undoable. The data emits only for an actual change (a renumbering by a grid
  // edit blocks it), so every edit, from any caller, dirties the project; load and newProject end clean themselves
  // (the whole-data replacement they do is not an edit, so it is not tracked while it runs).
  connect(&initialConditionData_, &Model::InitialConditionData::initialConditionsChanged, this, [this] {
    if (!replacingData_) markDirty();
  });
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
// NOTE: Grid operations are implemented in ProjectManager_Grid.cpp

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

  const bool inverse = modelSettings_.isInverse();
  const auto baseCellId = gridData_->baseCellMap();
  const auto cellChanges = [&](const long cellId) {
    // An override counts even when it equals the Material value: assignment clears it (resetToMaterial).
    if (materialData_->getCellMaterialId(cellId) != materialId) return true;
    if (gridData_->cellPropertyMask(cellId).any()) return true;
    return !sameProperties(gridData_->getCellProperties(static_cast<int>(cellId)),
                           baseProperties(*materialData_, static_cast<int>(baseCellId(cellId)), materialId, inverse));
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

  int newId = materialData_->addMaterial(material);

  markDirty();
  return newId;
}

// Re-inherits the Material value of each assigned cell in `cells`, keeping explicit overrides. Callers own the
// signal and the dirty flag, so their timing stays as it was.
static void refreshCellsFromMaterial(Model::GridData& grid, const Model::MaterialData& materials,
                                     const std::ranges::input_range auto& cells, const bool inverse) {
  const auto baseCellId = grid.baseCellMap();
  for (const long cellId : cells) {
    const int materialId = materials.getCellMaterialId(cellId);
    if (materialId == 0) continue;
    grid.setCellProperties(
        static_cast<int>(cellId),
        inheritMaterial({}, grid.cellProperties()[cellId], grid.cellPropertyMask(cellId), materials,
                        static_cast<int>(baseCellId(cellId)), materialId, inverse));
  }
}

bool ProjectManager::updateMaterial(const int materialId, const MaterialDefinition& material) {
  const auto* current = materialData_->getMaterial(materialId);
  if (!current || !material.isValid()) {
    return false;
  }

  bool gridExists = gridData_->isInitialized();
  bool isInverseProblem = modelSettings_.isInverse();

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

  const auto baseCellId = gridData_->baseCellMap();
  const auto assignedProperties = [&](const long cellId) {
    return materialData_->getCellProperties(static_cast<int>(baseCellId(cellId)), materialId, isInverseProblem);
  };
  if (sameMaterialDefinition(*current, material) && std::ranges::all_of(affectedCells, [&](const long cellId) {
        const auto mask = gridData_->cellPropertyMask(cellId);
        return overriddenProperties(gridData_->cellProperties()[cellId], mask, assignedProperties(cellId)) == mask;
      })) {
    return true;
  }

  // Base grid (ignoring refinement) as the random fields see it
  // (updateMaterial ignores it when !gridExists)
  const auto field = Model::MaterialData::fieldGridFor(gridData_->nx(), gridData_->ny(), gridData_->nz(),
                                                       gridData_->xSpacing(), gridData_->ySpacing(),
                                                       gridData_->zSpacing());

  // MaterialData handles all the update logic internally with uniform spacing
  bool success = materialData_->updateMaterial(materialId, material, gridExists, isInverseProblem, field.nx,
                                               field.ny, field.nz, field.dx, field.dy, field.dz);

  if (success && gridExists) {
    refreshCellsFromMaterial(*gridData_, *materialData_, affectedCells, isInverseProblem);
    emit gridData_->cellPropertiesChanged();
  }
  if (success) {
    markDirty();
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
  int newId = bcData_->addBC(bc);
  markDirty();
  return newId;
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
  if (!bc.isValid()) {
    return false;
  }

  bool success = bcData_->updateBC(bcId, bc);

  if (success)
    // bcData_ already emits bcsChanged() signal

    markDirty();
  return success;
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

  *timeStepData_ = candidate;
  markDirty();
  return true;
}

bool ProjectManager::addOutputTime(const double time) {
  // The solver's check_input rejects a forward-run output time below dt or beyond tmax.
  if (!timeStepData_->isOutputTimeInRange(time)) return false;

  timeStepData_->addOutputTime(time);
  markDirty();
  return true;
}

bool ProjectManager::replaceOutputTimes(const std::vector<double>& times, double* const rejected) {
  for (const double time : times) {
    if (!timeStepData_->isOutputTimeInRange(time)) {
      if (rejected) *rejected = time;
      return false;
    }
  }
  const auto before = timeStepData_->outputTimes();
  timeStepData_->clearOutputTimes();
  for (const double time : times) timeStepData_->addOutputTime(time); // sorted, duplicates merged
  if (timeStepData_->outputTimes() != before) markDirty();
  return true;
}

bool ProjectManager::removeOutputTime(const size_t index) {
  if (index >= timeStepData_->outputTimes().size()) return false;
  timeStepData_->removeOutputTime(index);
  markDirty();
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
  *timeStepData_ = candidate;
  markDirty();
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
  const auto notify = [](const auto& callback) {
    try {
      callback();
    } catch (...) {
      qWarning("Project loaded, but a notification handler failed");
    }
  };
  notify([&] { emit undoStack_->indexChanged(undoStack_->index()); });
  notify([&] { emit undoStack_->canUndoChanged(undoStack_->canUndo()); });
  notify([&] { emit undoStack_->undoTextChanged(undoStack_->undoText()); });
  notify([&] { emit undoStack_->canRedoChanged(undoStack_->canRedo()); });
  notify([&] { emit undoStack_->redoTextChanged(undoStack_->redoText()); });
  if (wasClean != undoStack_->isClean()) {
    notify([&] { emit undoStack_->cleanChanged(undoStack_->isClean()); });
  }
  holdDirtySignal_ = wasHoldingDirtySignal;
  notify([&] { emitIfDirtyChanged(); });
  // One notification, after state and Dirty status are final; listeners refresh from it instead of per-member replays.
  notify([&] { emit projectReplaced(); });
}

bool ProjectManager::updateModelSettings(const Model::ModelSettings& settings) {
  if (!settings.isValid()) {
    return false;
  }
  if (settings == modelSettings_) {
    return true; // writing back the stored value changes nothing, so the project stays clean
  }
  const bool inverseChanged = settings.isInverse() != modelSettings_.isInverse();
  modelSettings_ = settings;
  if (inverseChanged && gridData_->isInitialized()) {
    // An estimated property reads its mean in an inverse run and its random field otherwise: inherited Cell
    // values follow the model type, explicit overrides stay.
    refreshCellsFromMaterial(*gridData_, *materialData_, std::views::iota(0L, gridData_->cellPropertyCount()),
                             modelSettings_.isInverse());
    emit gridData_->cellPropertiesChanged();
  }
  markDirty();
  return true;
}

long ProjectManager::initialConditionNodeCount() const {
  return gridData_->isInitialized() ? gridData_->totalRefinedNodes() : 0;
}

bool ProjectManager::setUniformInitialHead(double head) {
  const double before = initialConditionData_.uniformHead();
  if (!Model::InitialConditionData::isValidUniform(head, initialConditionData_.uniformConcentration())) return false;
  if (head == before) return true;
  auto apply = [this](double value) {
    const QScopedValueRollback guard(replacingData_, true);
    initialConditionData_.setUniformHead(value);
  };
  undoStack_->push(new EditUniformInitialCommand(before, head, std::move(apply)));
  return true;
}

bool ProjectManager::setUniformInitialConcentration(double concentration) {
  const double before = initialConditionData_.uniformConcentration();
  if (!Model::InitialConditionData::isValidUniform(initialConditionData_.uniformHead(), concentration)) return false;
  if (concentration == before) return true;
  auto apply = [this](double value) {
    const QScopedValueRollback guard(replacingData_, true);
    initialConditionData_.setUniformConcentration(value);
  };
  undoStack_->push(new EditUniformInitialCommand(before, concentration, std::move(apply)));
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
    const QScopedValueRollback guard(replacingData_, true);
    initialConditionData_.deserialize(values);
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

void ProjectManager::commitHistoryClearingEdit(const std::function<void()>& change) {
  const DirtyBatch batch(*this); // clearing history alone would publish a false clean before markDirty
  change();
  markDirty();
  undoStack_->clear();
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

bool ProjectManager::updateStress(const int stressId, const Model::Stress& stress, std::string* whyNot) {
  const auto* current = stressData_->getStress(stressId);
  if (!current) {
    if (whyNot) *whyNot = "The stress was removed.";
    return false;
  }

  // The stress dialog copies an empty entry (no pumping, no monitoring) for every well not yet in the stress.
  const Model::Stress candidate = stress.preparedForSave();
  if (!candidate.hasValidName()) {
    if (whyNot) *whyNot = candidate.validationMessage();
    return false;
  }
  for (const auto& [wellId, assignment] : candidate.wellAssignments) {
    if (wellId >= 0 && assignment.isValid()) continue;
    // Preserve retained measurements with neither role, including when the editor repairs the last pumping row.
    // Active may change, but the retained series may not be replaced with new measurements without a role.
    const auto previous = current->wellAssignments.find(wellId);
    if (wellId >= 0 && !assignment.hasFunction() && assignment.seriesProblem().empty() &&
        previous != current->wellAssignments.end()) {
      auto expected = previous->second;
      expected.setActive(assignment.isActive());
      if (expected.hasPumping() && !expected.isMonitoring()) {
        const auto& pumping = Model::WellStressAssignment::series().front();
        const auto& rates = expected.pumpingRates();
        if (std::ranges::none_of(rates, [&pumping](const auto& point) { return pumping.pointProblem(point).empty(); })) {
          expected.setPumpingRates({});
        }
      }
      if (expected == assignment) continue;
    }
    if (whyNot) {
      const auto* well = wellData_->getWell(wellId);
      *whyNot = wellId < 0 ? "Invalid well ID: " + std::to_string(wellId)
                          : "Well '" + (well ? well->name() : std::to_string(wellId)) + "': " + assignment.validationMessage();
    }
    return false;
  }

  // Node BCs have their own undoable commands; this edits name, active and wells only.
  if (current->name == candidate.name && current->active == candidate.active &&
      current->wellAssignments == candidate.wellAssignments) {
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
  if (stressData_->moveStress(stressId, newPosition)) markDirty(); // a move to the same place changes nothing
  return true;
}


// ========== Hard Data Operations ==========

int ProjectManager::addHardDataPoint(const Model::HardDataPoint& point) {
  if (!point.isValid()) {
    return -1;
  }
  int index = hardData_->addDataPoint(point);
  markDirty();
  return index;
}

bool ProjectManager::updateHardDataPoint(const int index, const Model::HardDataPoint& point) {
  if (!point.isValid() || !hardData_->getDataPoint(index)) {
    return false;
  }
  hardData_->updateDataPoint(index, point);
  markDirty();
  return true;
}

bool ProjectManager::removeHardDataPoint(const int index) {
  if (!hardData_->getDataPoint(index)) {
    return false;
  }
  hardData_->removeDataPoint(index);
  markDirty();
  return true;
}

bool ProjectManager::importHardDataFromCSV(const std::string& filename, std::string& errorMessage) {
  bool success = hardData_->importFromCSV(filename, errorMessage);
  if (success) {
    markDirty();
  }
  return success;
}

bool ProjectManager::exportHardDataToCSV(const std::string& filename, std::string& errorMessage) const {
  return hardData_->exportToCSV(filename, errorMessage);
}

int ProjectManager::addWell(const Model::WellDefinition& well) {
  if (!well.isValid()) {
    return -1;
  }

  int newId = wellData_->addWell(well);
  markDirty();
  return newId;
}

bool ProjectManager::updateWell(const int wellId, const Model::WellDefinition& well) {
  const auto* current = wellData_->getWell(wellId);
  if (!current || !well.isValid()) {
    return false;
  }
  auto normalized = well;
  normalized.setId(wellId); // the stored id is kept, so an unset id in the argument is not a change
  if (*current == normalized) {
    return true; // writing back the stored value changes nothing, so the project stays clean
  }

  wellData_->updateWell(wellId, normalized);
  markDirty();
  return true;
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
  bool success = wellData_->importFromCSV(filename, errorMessage);
  if (success) {
    markDirty();
  }
  return success;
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

Model::WellStressAssignment* ProjectManager::getWellAssignment(const int stressId, const int wellId) {
  auto* stress = stressData_->getStress(stressId);
  if (!stress)
    return nullptr;

  return stress->getWellAssignment(wellId);
}

const Model::WellStressAssignment* ProjectManager::getWellAssignment(const int stressId, const int wellId) const {
  auto* stress = stressData_->getStress(stressId);
  if (!stress)
    return nullptr;

  return stress->getWellAssignment(wellId);
}

void ProjectManager::initializeDefaultData() const {

  // ✅ CREATE DEFAULT STRESS PERIOD
  Model::Stress defaultStress;
  defaultStress.name = "Stress01";
  defaultStress.active = true;
  defaultStress.id = 1;

  stressData_->addStress(defaultStress);
  stressData_->setCurrentStress(1); // Select the first stress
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

void ProjectManager::setCellProperty(const long cellId, const Model::HydroProperty property, const double value) {
  gridData_->setCellProperty(static_cast<int>(cellId), property, value);
  auto mask = gridData_->cellPropertyMask(cellId);
  mask.set(static_cast<size_t>(property));
  gridData_->setCellPropertyMask(cellId, mask);
  markDirty();
  emit gridData_->cellPropertiesChanged();
}

Model::HydroPropertySet ProjectManager::getCellProperties(const long cellId) const {
  return gridData_->getCellProperties(static_cast<int>(cellId));
}

void ProjectManager::setCellProperties(const long cellId, const Model::HydroPropertySet& properties) {
  const auto previous = gridData_->getCellProperties(static_cast<int>(cellId));
  const auto mask = editedProperties(previous, properties, gridData_->cellPropertyMask(cellId));
  gridData_->setCellProperties(static_cast<int>(cellId), properties);
  gridData_->setCellPropertyMask(cellId, mask);
  markDirty();
  emit gridData_->cellPropertiesChanged();
}


} // namespace Module
