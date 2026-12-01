#include "ProjectManager.h"
#include "ProjectFile.h"
#include "BaseCellMap.h"
#include "CellPropertyRefresh.h"
#include "GridBuilder.h"
#include "GridData.h"
#include "SimulationMesh.h"
#include "SimulationFileWrite.h"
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
    if (ignoreNextInitialConditionNotification_) {
      ignoreNextInitialConditionNotification_ = false;
      return;
    }
    if (!replacingData_) markDirty();
  });
  connect(hardData_.get(), &Model::HardData::hardDataChanged, this, [this] {
    if (ignoreNextHardDataNotification_) {
      ignoreNextHardDataNotification_ = false;
      return;
    }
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

  const bool inverse = modelSettings_.modelType() == Model::ModelSettings::ModelType::Inverse;
  const std::vector<unsigned char> refinement[3]{gridData_->xRefinement(), gridData_->yRefinement(),
                                                  gridData_->zRefinement()};
  const Model::BaseCellMap baseCellId(refinement);
  const auto cellChanges = [&](const long cellId) {
    if (materialData_->getCellMaterialId(cellId) != materialId) return true;
    const auto current = gridData_->getCellProperties(static_cast<int>(cellId));
    const auto assigned = materialData_->getCellProperties(static_cast<int>(baseCellId(cellId)), materialId, inverse);
    for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
      const auto& a = current.properties[i];
      const auto& b = assigned.properties[i];
      if (a.isRandom != b.isRandom || a.mean != b.mean || a.variance != b.variance || a.seed != b.seed ||
          a.covarianceType != b.covarianceType || a.correlationScaleX != b.correlationScaleX ||
          a.correlationScaleY != b.correlationScaleY || a.correlationScaleZ != b.correlationScaleZ ||
          a.property != b.property) return true;
    }
    return false;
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

bool ProjectManager::updateMaterial(const int materialId, const MaterialDefinition& material) {
  const auto* current = materialData_->getMaterial(materialId);
  if (!current || !material.isValid()) {
    return false;
  }

  bool gridExists = gridData_->isInitialized();
  bool isInverseProblem = modelSettings_.modelType() == Model::ModelSettings::ModelType::Inverse;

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

  const std::vector<unsigned char> refinement[3]{gridData_->xRefinement(), gridData_->yRefinement(),
                                                  gridData_->zRefinement()};
  const Model::BaseCellMap baseCellId(refinement);
  const auto assignedProperties = [&](const long cellId) {
    return materialData_->getCellProperties(static_cast<int>(baseCellId(cellId)), materialId, isInverseProblem);
  };
  if (sameMaterialDefinition(*current, material) && std::ranges::all_of(affectedCells, [&](const long cellId) {
        if (gridData_->cellPropertyMask(cellId).any()) return false;
        const auto& actual = gridData_->cellProperties()[cellId];
        const auto assigned = assignedProperties(cellId);
        return std::ranges::equal(actual.properties, assigned.properties, sameProperty);
      })) {
    return true;
  }

  // ✅ Extract BASE grid parameters (ignoring refinement)
  int baseNx = gridData_->nx(); // Base grid dimensions
  int baseNy = gridData_->ny();
  int baseNz = gridData_->nz();

  // ✅ Calculate uniform base grid spacing
  // TODO: Later will enforce uniform spacing requirement for base grid
  // For now, use first element as representative uniform spacing
  double uniformDx = 0.0;
  double uniformDy = 0.0;
  double uniformDz = 0.0;

  if (gridExists) {
    const auto& xSpacing = gridData_->xSpacing();
    const auto& ySpacing = gridData_->ySpacing();
    const auto& zSpacing = gridData_->zSpacing();

    if (!xSpacing.empty() && !ySpacing.empty() && !zSpacing.empty()) {
      uniformDx = xSpacing[0];
      uniformDy = ySpacing[0];
      uniformDz = zSpacing[0];
    }
  }

  // ✅ MaterialData handles all the update logic internally with uniform spacing
  bool success = materialData_->updateMaterial(materialId, material, gridExists, isInverseProblem,
                                               baseNx, baseNy, baseNz,
                                               uniformDx, uniformDy, uniformDz);

  if (success && gridExists) {
    for (const long cellId : affectedCells) {
      gridData_->setCellProperties(static_cast<int>(cellId), assignedProperties(cellId));
      gridData_->setCellPropertyMask(cellId, {});
    }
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
                                            const int reductionFactor) {
  // Validate inputs
  if (initialDt <= 0.0 || doubleMaxDt < initialDt || multiplier < 1.0 || totalTime <= 0.0 || reductionFactor <= 0) {
    return false;
  }

  timeStepData_->setInitialTimeStep(initialDt);
  timeStepData_->setMaximumTimeStep(doubleMaxDt);
  timeStepData_->setTimeStepMultiplier(multiplier);
  timeStepData_->setTotalSimulationTime(totalTime);
  timeStepData_->setReductionFactor(reductionFactor);

  markDirty();
  return true;
}

bool ProjectManager::addOutputTime(const double time) {
  if (time < 0.0 || time > timeStepData_->totalSimulationTime()) {
    return false;
  }

  timeStepData_->addOutputTime(time);
  markDirty();
  return true;
}

// ========== Validation ==========

bool ProjectManager::validateProject(std::string& errorMessage) const {
  // Validate grid
  if (!gridData_->isValid()) {
    errorMessage = "Grid: " + gridData_->validationMessage();
    return false;
  }

  // Validate materials
  if (!materialData_->isValid()) {
    errorMessage = "Materials: " + materialData_->validationMessage();
    return false;
  }

  // Validate boundary conditions
  if (!bcData_->isValid()) {
    errorMessage = "Boundary Conditions: " + bcData_->getValidationMessage();
    return false;
  }

  // Validate time step settings
  if (!timeStepData_->isValid()) {
    errorMessage = "Time Step: " + timeStepData_->validationMessage();
    return false;
  }

  errorMessage = "Project is valid";
  return true;
}

bool ProjectManager::canRunSimulation() const {
  // Business rule: Need valid grid, at least one material, and at least one BC
  return gridData_->isValid() && materialData_->materialCount() > 0;
}

QStringList ProjectManager::simulationInputWarnings() const {
  QStringList warnings;
  if (!canRunSimulation()) return warnings;

  const Model::SimulationMesh mesh(gridData_->grid(), *materialData_);
  if (mesh.cells().empty()) {
    warnings.append(tr("The Grid has no Cells assigned to a simulation Material."));
    return warnings;
  }
  const bool inverse = modelSettings_.modelType() == Model::ModelSettings::ModelType::Inverse;
  using Property = Model::HydroProperty;
  for (const auto* definition : materialData_->representedSimulationMaterials(mesh, inverse)) {
    const auto& material = *definition;
    const auto saturated = material.getPropertyValue(Property::SaturatedContent);
    const auto residual = material.getPropertyValue(Property::ResidualContent);
    const auto maximum = std::min(1.0, material.getPropertyValue(Property::Porosity) + 0.1);
    if (!std::isfinite(saturated) || !std::isfinite(residual) ||
        residual < 0 || saturated <= residual || saturated > maximum) {
      warnings.append(tr("Material \"%1\" has saturated water content %2 and residual water content %3. "
                         "Use 0 ≤ residual < saturated ≤ %4 (porosity plus 0.10, capped at 1).")
                          .arg(QString::fromStdString(material.name()))
                          .arg(saturated).arg(residual).arg(maximum));
    }
  }

  const auto boundaryCount = stressData_->exportBoundaryNodeCount(&mesh);
  if (boundaryCount < 3) {
    warnings.append(tr("The first Stress has %1 boundary-condition Nodes. "
                       "Assign boundary conditions to at least 3 Nodes connected to simulation Cells.").arg(boundaryCount));
  }
  return warnings;
}

// ========== Project Operations ==========

void ProjectManager::newProject() {
  // Reset all data in place: MainWindow holds signal connections to these objects, which a replacement would
  // leave dead. (timeStepData_ has no listener.)
  gridData_->clear();

  // Clear materials and reinitialize (this also clears random fields)
  materialData_->clearMaterials();
  materialData_->clearCellAssignments();
  materialData_->initializeWithDefaultMaterial(0);

  // Reset BCs (starts empty - no default BCs per requirements)
  // Silent: the reset is not an edit (the listeners' onProjectEdited would mark dirty); the GUI refreshes after.
  {
    const QSignalBlocker bcBlock(bcData_.get());
    const QSignalBlocker wellBlock(wellData_.get());
    const QSignalBlocker stressBlock(stressData_.get());
    const QSignalBlocker hardBlock(hardData_.get());
    bcData_->clearBCs();
    wellData_->clear();
    stressData_->resetToDefault();
    hardData_->clear();
  }
  timeStepData_ = std::make_unique<TimeStepData>();
  replacingData_ = true;
  initialConditionData_.deserialize(Model::InitialConditionData().serialize()); // defaults, no node overrides
  replacingData_ = false;
  undoStack_->clear();
  projectFilename_.clear();
  nonUndoableDirty_ = false;
  emitIfDirtyChanged();
}

void ProjectManager::updateModelSettings(const Model::ModelSettings& settings) {
  modelSettings_ = settings;
  markDirty();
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

bool ProjectManager::replaceNodeInitialStates(const std::vector<std::pair<long, Model::State>>& states) {
  const auto before = initialConditionData_.serialize();
  EditInitialConditionsCommand::Changes oldValues;
  EditInitialConditionsCommand::Changes newValues;
  for (const auto& [nodeId, state] : states) {
    if (!Model::InitialConditionData::isValidEntry(nodeId, state, initialConditionNodeCount())) return false;
    const auto oldEntry = before.nodeOverrides.find(nodeId);
    oldValues[nodeId] = oldEntry == before.nodeOverrides.end() ? std::nullopt : std::optional(oldEntry->second);
    newValues[nodeId] = state;
  }
  for (auto it = newValues.begin(); it != newValues.end();) {
    if (oldValues.at(it->first) == it->second) {
      oldValues.erase(it->first);
      it = newValues.erase(it);
    } else {
      ++it;
    }
  }
  if (newValues.empty()) return true;
  auto apply = [this](const EditInitialConditionsCommand::Changes& changes) {
    auto values = initialConditionData_.serialize();
    for (const auto& [nodeId, state] : changes) {
      if (state) values.nodeOverrides[nodeId] = *state;
      else values.nodeOverrides.erase(nodeId);
    }
    const QScopedValueRollback guard(replacingData_, true);
    initialConditionData_.deserialize(values);
  };
  undoStack_->push(new EditInitialConditionsCommand(std::move(oldValues), std::move(newValues), std::move(apply)));
  return true;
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
  const auto before = initialConditionData_.serialize();
  EditInitialConditionsCommand::Changes oldValues;
  EditInitialConditionsCommand::Changes newValues;
  for (const auto& [nodeId, previous] : before.nodeOverrides) {
    oldValues[nodeId] = previous;
    newValues[nodeId] = std::nullopt;
  }
  for (long nodeId = 0; nodeId < count; ++nodeId) {
    if (!oldValues.contains(nodeId)) oldValues[nodeId] = std::nullopt;
    newValues[nodeId] = state;
  }
  for (auto it = newValues.begin(); it != newValues.end();) {
    if (oldValues.at(it->first) == it->second) {
      oldValues.erase(it->first);
      it = newValues.erase(it);
    } else {
      ++it;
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
  EditInitialConditionsCommand::Changes oldValues;
  EditInitialConditionsCommand::Changes newValues;
  for (const auto& [nodeId, state] : edits) {
    const auto oldEntry = before.nodeOverrides.find(nodeId);
    const auto newEntry = after.nodeOverrides.find(nodeId);
    const std::optional<Model::State> oldValue =
        oldEntry == before.nodeOverrides.end() ? std::nullopt : std::optional(oldEntry->second);
    const std::optional<Model::State> newValue =
        newEntry == after.nodeOverrides.end() ? std::nullopt : std::optional(newEntry->second);
    if (oldValue != newValue) {
      oldValues[nodeId] = oldValue;
      newValues[nodeId] = newValue;
    }
  }
  if (oldValues.empty()) return true;
  auto apply = [this](const EditInitialConditionsCommand::Changes& changes) {
    auto values = initialConditionData_.serialize();
    for (const auto& [nodeId, state] : changes) {
      if (state) values.nodeOverrides[nodeId] = *state;
      else values.nodeOverrides.erase(nodeId);
    }
    const QScopedValueRollback guard(replacingData_, true);
    initialConditionData_.deserialize(values);
  };
  undoStack_->push(new EditInitialConditionsCommand(std::move(oldValues), std::move(newValues), std::move(apply)));
  return true;
}

// ========== Dirty State ==========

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

  // Adding or removing a stress is not undoable. Grid-edit snapshots hold per-stress node ids in the
  // old grid numbering, so a stress that appears (or vanishes) after the snapshot would be restored
  // wrongly. Dropping the history is the simplest way to guarantee no stale command can run.
  const DirtyBatch batch(*this); // clearing history alone would publish a false clean before markDirty
  undoStack_->clear();
  int id = stressData_->addStress(stress);
  markDirty();
  return id;
}

void ProjectManager::updateStress(const int stressId, const Model::Stress& stress) {
  const auto* current = stressData_->getStress(stressId);
  if (!current || !stress.isValid()) {
    return;
  }

  if (current->name == stress.name && current->active == stress.active &&
      current->wellAssignments == stress.wellAssignments &&
      current->nodeBCAssignments == stress.nodeBCAssignments) return;
  if (current->nodeBCAssignments != stress.nodeBCAssignments) {
    stressData_->updateStress(stressId, stress);
    markDirty();
    return;
  }
  undoStack_->push(new EditStressCommand(*stressData_, stressId, *current, stress));
}

bool ProjectManager::removeStress(const int stressId) {
  if (!stressData_->removeStress(stressId)) {
    return false;
  }
  const DirtyBatch batch(*this); // see addStress
  undoStack_->clear(); // snapshots must not outlive a structural stress edit
  markDirty();
  return true;
}

void ProjectManager::moveStress(const int stressId, const int newPosition) {
  stressData_->moveStress(stressId, newPosition);
  markDirty();
}


// ========== Hard Data Operations ==========

int ProjectManager::addHardDataPoint(const Model::HardDataPoint& point) {
  int index = hardData_->addDataPoint(point);
  markDirty();
  return index;
}

void ProjectManager::updateHardDataPoint(const int index, const Model::HardDataPoint& point) {
  hardData_->updateDataPoint(index, point);
  markDirty();
}

void ProjectManager::removeHardDataPoint(const int index) {
  hardData_->removeDataPoint(index);
  markDirty();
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
  if (!well.isValid()) {
    return false;
  }

  wellData_->updateWell(wellId, well);
  markDirty();
  return true;
}

bool ProjectManager::removeWell(const int wellId) {
  const DirtyBatch batch(*this);
  undoStack_->clear();
  stressData_->removeWellFromAllStresses(wellId);

  // Remove well definition
  wellData_->removeWell(wellId);
  markDirty();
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

// ✅ NEW: Well assignment operations for stresses
void ProjectManager::assignWellToStress(const int stressId, const int wellId,
                                        const Model::WellStressAssignment& assignment) {
  auto* stress = stressData_->getStress(stressId);
  if (!stress)
    return;

  if (!assignment.isValid())
    return;

  auto updated = *stress;
  updated.assignWell(wellId, assignment);
  updateStress(stressId, updated);
}

void ProjectManager::removeWellFromStress(const int stressId, const int wellId) {
  auto* stress = stressData_->getStress(stressId);
  if (!stress)
    return;

  auto updated = *stress;
  updated.removeWellAssignment(wellId);
  updateStress(stressId, updated);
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
  // Validate first
  if (!canRunSimulation()) {
    errorMessage = "Project validation failed";
    return false;
  }
  auto* grid = gridData_->grid();
  const Model::SimulationMesh mesh(grid, *materialData_);
  if (mesh.cells().empty()) {
    errorMessage = tr("The Grid has no Cells assigned to a simulation Material.").toStdString();
    return false;
  }

  const bool isForward = modelSettings_.modelType() == Model::ModelSettings::ModelType::Forward;
  const bool hasTransport = modelSettings_.hasTransport();
  const bool isTransient = modelSettings_.isTransient();

  const QDir destinationDir(QString::fromStdString(destination));
  if (!destinationDir.exists()) {
    errorMessage = "Simulation input destination does not exist";
    return false;
  }
  QTemporaryDir staging(destinationDir.filePath(".vsaft-export-XXXXXX"));
  if (!staging.isValid()) {
    errorMessage = "Cannot create Simulation input staging directory";
    return false;
  }
  const auto directory = staging.path().toStdString();

  // 1. Control file
  {
    QFile file(QString::fromStdString(directory + "/vsaft3.con"));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
      errorMessage = "Cannot create vsaft3.con";
      return false;
    }
    QTextStream out(&file);
    out << (isForward ? 0 : 1) << "\n";
    out << "grid.dat\nproblem.dat\nsimulation.dat\nsources.dat\ntime.dat\n";
    out << "material.dat\nobwell.dat\nnode.dat\nelement.dat\nboundary.dat\n";
    out << "bc.dat\noutput.dat\nplot.dat\n";
    if (!finishSimulationFile(out, file, errorMessage))
      return false;
  }

  // 2. Each data class exports itself
  if (!gridData_->exportGridFile(directory + "/grid.dat", errorMessage, &mesh))
    return false;
  if (!gridData_->exportNodeFile(directory + "/node.dat", initialConditionData_, errorMessage, &mesh))
    return false;
  const auto materialRows = materialData_->simulationMaterialRows(mesh, !isForward);
  if (!materialData_->exportElementFile(directory + "/element.dat", grid, mesh, materialRows, errorMessage))
    return false;
  if (!materialData_->exportMaterialFile(directory + "/material.dat", hasTransport, materialRows, errorMessage))
    return false;
  if (!modelSettings_.exportProblemFile(directory + "/problem.dat", errorMessage))
    return false;
  if (!modelSettings_.exportSimulationFile(directory + "/simulation.dat", errorMessage))
    return false;
  if (!stressData_->exportBoundaryFiles(directory + "/boundary.dat", directory + "/bc.dat", *bcData_, errorMessage, &mesh))
    return false;
  if (!timeStepData_->exportToFile(directory + "/time.dat", isTransient, errorMessage))
    return false;
  if (!stressData_->exportSourcesFile(directory + "/sources.dat", *wellData_, *gridData_, mesh, hasTransport,
                                      modelSettings_.tracePulse(), timeStepData_->totalSimulationTime(),
                                      errorMessage))
    return false;
  // The solver reads obwell.dat for both problem types.
  if (!stressData_->exportMonitoringFile(directory + "/obwell.dat", *wellData_, *gridData_, mesh, errorMessage))
    return false;

  if (!isForward) {
    if (!modelSettings_.exportInverseFiles(directory, errorMessage))
      return false;
    if (!stressData_->exportObservationFile(directory + "/InvObs.dat", *wellData_, *gridData_, mesh, hasTransport,
                                            errorMessage))
      return false;
  }

  const auto files = QDir(staging.path()).entryList(QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
  for (const auto& name : files) {
    const QFileInfo target(destinationDir.filePath(name));
    if (target.isDir() || target.isSymLink()) {
      errorMessage = "Cannot replace Simulation input " + name.toStdString();
      return false;
    }
  }
  for (const auto& name : files) {
    QFile source(staging.filePath(name));
    QSaveFile target(destinationDir.filePath(name));
    if (!source.open(QIODevice::ReadOnly) || !target.open(QIODevice::WriteOnly)) {
      errorMessage = "Cannot publish Simulation input " + name.toStdString() +
                     "; earlier files may already have been replaced";
      return false;
    }
    while (!source.atEnd()) {
      const auto block = source.read(65536);
      if (block.isEmpty() || target.write(block) != block.size()) {
        errorMessage = "Cannot write Simulation input " + name.toStdString() +
                       "; earlier files may already have been replaced";
        return false;
      }
    }
    if (source.error() != QFileDevice::NoError || !target.commit()) {
      errorMessage = "Cannot finish publishing Simulation input " + name.toStdString() +
                     "; earlier files may already have been replaced";
      return false;
    }
  }
  return true;
}

// ========== Cell Property Operations ==========

void ProjectManager::updateCellPropertiesFromMaterials() const {
  if (!gridData_->isInitialized()) {
    return;
  }

  bool isInverseProblem = modelSettings_.modelType() == Model::ModelSettings::ModelType::Inverse;
  // Every property slot (refined cells included), from MaterialData's assignments. A cell with no
  // material keeps its stored value: it has no definition to derive one from.
  const int slotCount = gridData_->cellPropertyCount();
  const std::vector<unsigned char> refinement[3]{gridData_->xRefinement(), gridData_->yRefinement(),
                                                  gridData_->zRefinement()};
  const Model::BaseCellMap baseCellId(refinement);
  for (int cellId = 0; cellId < slotCount; ++cellId) {
    if (const int materialId = materialData_->getCellMaterialId(cellId); materialId != 0) {
      Model::HydroPropertySet properties;
      refreshAssignedCellProperties(properties, *materialData_, static_cast<int>(baseCellId(cellId)),
                                    materialId, isInverseProblem);
      gridData_->setCellProperties(cellId, properties);
      gridData_->setCellPropertyMask(cellId, {});
    }
  }
}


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
  auto mask = gridData_->cellPropertyMask(cellId);
  for (int index = 0; index < Model::HYDRO_PROPERTY_COUNT; ++index) {
    if (!sameProperty(previous.properties[index], properties.properties[index])) mask.set(index);
  }
  gridData_->setCellProperties(static_cast<int>(cellId), properties);
  gridData_->setCellPropertyMask(cellId, mask);
  markDirty();
  emit gridData_->cellPropertiesChanged();
}


} // namespace Module
