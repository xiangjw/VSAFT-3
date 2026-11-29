#include "ProjectManager.h"
#include "ProjectFile.h"
#include "CellPropertyRefresh.h"
#include "GridBuilder.h"
#include "GridData.h"
#include "MaterialData.h"
#include "BoundaryConditionData.h"
#include "TimeStepData.h"
#include "WellData.h"
#include "Stress.h"
#include "HardData.h"
#include <QFile>
#include <QDataStream>
#include "UndoCommands.h"
#include <QUndoStack>
#include <QScopeGuard>
#include <QScopedValueRollback>
#include <numeric>
#include <algorithm>
#include <cmath>
#include <map>
#include <limits>
#include <new>
#include <optional>
#include <set>
#include <vtkUnstructuredGrid.h>
#if defined(Q_OS_WIN)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(Q_OS_UNIX)
#include <unistd.h>
#endif
using Model::GridData;
using Model::MaterialData;
using Model::MaterialDefinition;
using Model::BoundaryConditionData;
using Model::BoundaryCondition;
using Model::TimeStepData;
using Model::GridBuilder;

namespace Module {

namespace {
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
  // Qt marks the stack never-clean when the saved state is dropped, so isDirty() stays true then.
  undoStack_->setUndoLimit(kUndoLimit);

  // Initialize with default materials immediately (before any grid exists)
  materialData_->initializeWithDefaultMaterial(0); // 0 cells initially

  // Note: NO default BCs are created (per requirements)
}

// ========== Grid Operations ==========
// NOTE: Grid operations are implemented in ProjectManager_Grid.cpp

// ========== Material Operations ==========

bool ProjectManager::assignMaterialToCells(const std::vector<long>& cellIds, const int materialId) {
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
  const BaseCellMap baseCellId(refinement);
  const bool changes = std::any_of(cellIds.begin(), cellIds.end(), [&](const long cellId) {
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
  });
  if (!changes) return true;

  // The command applies ids and hydraulic properties (push runs redo()); undo/redo restore both.
  undoStack_->push(new AssignMaterialCommand(cellIds, materialId, this));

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
  if (!material.isValid()) {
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
    if (std::any_of(affectedCells.begin(), affectedCells.end(), [slotCount](const long id) { return id >= slotCount; })) {
      return false;
    }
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
    const std::vector<unsigned char> refinement[3]{gridData_->xRefinement(), gridData_->yRefinement(),
                                                    gridData_->zRefinement()};
    const BaseCellMap baseCellId(refinement);
    for (const long cellId : affectedCells) {
      gridData_->setCellProperties(static_cast<int>(cellId),
          materialData_->getCellProperties(static_cast<int>(baseCellId(cellId)), materialId, isInverseProblem));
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


bool ProjectManager::assignBCToNodes(const int bcId, const std::vector<long>& nodeIds) {
  // Check if BC exists
  if (!bcData_->getBC(bcId)) {
    return false;
  }

  // Get current stress
  auto* currentStress = stressData_->getCurrentStress();
  if (!currentStress) {
    return false; // No active stress
  }

  // Validate node IDs
  int totalNodes = gridData_->totalRefinedNodes();
  for (long nodeId : nodeIds) {
    if (nodeId < 0 || nodeId >= totalNodes) {
      return false;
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
    return true;
  }

  // Undoable: grid-edit and BC-delete snapshots rely on every node assignment being in the history.
  undoStack_->push(new NodeBCEditCommand(currentStress->id, changing, bcId, this));
  return true;
}

void ProjectManager::removeNodeAssignments(const std::vector<long>& nodeIds) {
  // Get current stress
  const auto* currentStress = stressData_->getCurrentStress();
  if (!currentStress) {
    return; // No active stress
  }

  std::vector<long> assigned; // clearing a node with no BC changes nothing: no undo step, no redo dropped
  for (const long nodeId : nodeIds) {
    if (currentStress->nodeBCAssignments.contains(nodeId)) {
      assigned.push_back(nodeId);
    }
  }
  if (!assigned.empty()) {
    undoStack_->push(new NodeBCEditCommand(currentStress->id, assigned, -1, this));
  }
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

// ========== Helper lambdas for time series ==========
namespace {
quint64 availableLoadMemory() {
#if defined(Q_OS_WIN)
  MEMORYSTATUSEX status{};
  status.dwLength = sizeof(status);
  return GlobalMemoryStatusEx(&status) ? status.ullAvailPhys : 0;
#elif defined(Q_OS_UNIX) && defined(_SC_AVPHYS_PAGES)
  const long pages = sysconf(_SC_AVPHYS_PAGES);
  const long pageSize = sysconf(_SC_PAGESIZE);
  return pages > 0 && pageSize > 0 ? quint64(pages) * quint64(pageSize) : 0;
#else
  return 0;
#endif
}


void writeTimeValues(QDataStream& ds, const std::vector<Model::TimeValue>& series) {
  ds << static_cast<qint32>(series.size());
  for (const auto& tv : series) {
    ds << tv.time << tv.value;
  }
}

// A damaged count must not loop past the data that is there: false unless `count` records of `recordBytes` remain.
bool countFits(const QDataStream& ds, const qint32 count, const qint64 recordBytes) {
  return ds.status() == QDataStream::Ok && count >= 0 && ds.device() &&
         static_cast<qint64>(count) * recordBytes <= ds.device()->bytesAvailable();
}

bool readTimeValues(QDataStream& ds, std::vector<Model::TimeValue>& series) {
  qint32 count;
  ds >> count;
  if (count < 0 || ds.status() != QDataStream::Ok)
    return false;
  // A damaged count must not reserve or loop past the data that is there: each entry is two doubles.
  const qint64 available = ds.device() ? ds.device()->bytesAvailable() : 0;
  if (static_cast<qint64>(count) * 16 > available)
    return false;
  series.clear();
  series.reserve(count);
  for (qint32 i = 0; i < count; ++i) {
    double t, v;
    ds >> t >> v;
    if (ds.status() != QDataStream::Ok)
      return false;
    series.push_back({t, v});
  }
  return true;
}

// Optional trailing section of the project body: initial conditions. Absent when they are the defaults, so files
// without it (every file written before it existed) load with default initial conditions.
constexpr int kStateFieldCount = 6;

void writeState(QDataStream& ds, const Model::State& state) {
  const std::optional<double> fields[kStateFieldCount] = {state.head(), state.flux(), state.pressureHead(),
                                                          state.waterContent(), state.concentration(),
                                                          state.soluteFlux()};
  quint8 mask = 0;
  for (int i = 0; i < kStateFieldCount; ++i) {
    if (fields[i]) mask |= static_cast<quint8>(1 << i);
  }
  ds << mask;
  for (const auto& field : fields) {
    if (field) ds << *field;
  }
}

bool readState(QDataStream& ds, Model::State& state) {
  quint8 mask;
  ds >> mask;
  if (ds.status() != QDataStream::Ok || mask >> kStateFieldCount) return false;
  double value = 0;
  const auto next = [&](const int bit) { return mask & (1 << bit) ? (ds >> value, true) : false; };
  if (next(0)) state.setHead(value);
  if (next(1)) state.setFlux(value);
  if (next(2)) state.setPressureHead(value);
  if (next(3)) state.setWaterContent(value);
  if (next(4)) state.setConcentration(value);
  if (next(5)) state.setSoluteFlux(value);
  return ds.status() == QDataStream::Ok;
}

// Cells along one axis after refinement (level 0 = unrefined), as the writer's refinement arrays record it.
qint64 refinedCells(const qint32 layers, const std::vector<unsigned char>& refinement) {
  qint64 cells = 0;
  for (qint32 i = 0; i < layers; ++i) {
    cells += i < static_cast<qint32>(refinement.size()) && refinement[i] > 1 ? refinement[i] : 1;
  }
  return cells;
}

} // namespace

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

void ProjectManager::writeToStream(QDataStream& ds) const {
  // ---- 1. Grid ----
  quint8 hasGrid = gridData_->isInitialized() ? 1 : 0;
  ds << hasGrid;
  if (hasGrid) {
    ds << gridData_->nx()
        << gridData_->ny()
        << gridData_->nz();
    ds << gridData_->originX() << gridData_->originY() << gridData_->originZ();

    const auto& xs = gridData_->xSpacing();
    const auto& ys = gridData_->ySpacing();
    const auto& zs = gridData_->zSpacing();
    ds << static_cast<qint32>(xs.size());
    for (double v : xs)
      ds << v;
    ds << static_cast<qint32>(ys.size());
    for (double v : ys)
      ds << v;
    ds << static_cast<qint32>(zs.size());
    for (double v : zs)
      ds << v;

    const auto& xr = gridData_->xRefinement();
    const auto& yr = gridData_->yRefinement();
    const auto& zr = gridData_->zRefinement();
    ds << static_cast<qint32>(xr.size());
    for (unsigned char b : xr)
      ds << b;
    ds << static_cast<qint32>(yr.size());
    for (unsigned char b : yr)
      ds << b;
    ds << static_cast<qint32>(zr.size());
    for (unsigned char b : zr)
      ds << b;

    const auto& cellMats = gridData_->getCellMaterialAssignments();
    ds << static_cast<qint32>(cellMats.size());
    for (int m : cellMats)
      ds << m;
  }

  // ---- 2. Materials ----
  const auto& materials = materialData_->getAllMaterials();
  ds << static_cast<qint32>(materials.size());
  for (const auto& mat : materials) {
    ds << mat.id();
    ds << QString::fromStdString(mat.name());
    const QColor& col = mat.color();
    ds << col.red() << col.green() << col.blue() << col.alpha();
    ds << static_cast<quint8>(mat.isHomogeneous() ? 1 : 0);
    ds << static_cast<int>(mat.constitutiveModel());

    const auto& props = mat.properties();
    ds << static_cast<qint32>(props.size());
    for (const auto& [propKey, rv] : props) {
      ds << static_cast<int>(propKey);
      ds << static_cast<quint8>(rv.isRandom ? 1 : 0);
      ds << rv.mean;
      if (rv.isRandom) {
        ds << rv.variance << rv.seed;
        ds << static_cast<int>(rv.covarianceType);
        ds << rv.correlationScaleX << rv.correlationScaleY << rv.correlationScaleZ;
      }
    }

    const auto& flags = mat.getEstimationFlags();
    ds << static_cast<qint32>(flags.size());
    for (const auto& [propKey, flagVal] : flags) {
      ds << static_cast<int>(propKey) << static_cast<quint8>(flagVal ? 1 : 0);
    }
  }

  const auto& cellMatMap = materialData_->getAllCellAssignments();
  ds << static_cast<qint32>(cellMatMap.size());
  for (const auto& [cellId, matId] : cellMatMap) {
    ds << static_cast<qint64>(cellId) << matId;
  }

  // ---- 3. Boundary Conditions ----
  const auto& bcs = bcData_->getAllBCs();
  ds << static_cast<qint32>(bcs.size());
  for (const auto& bc : bcs) {
    ds << bc.getId();
    ds << QString::fromStdString(bc.getName());
    ds << static_cast<int>(bc.getType());
    unsigned char r, g, b;
    bc.getColor(r, g, b);
    ds << r << g << b;

    const auto& flowBC = bc.getFlowBC();
    ds << static_cast<quint8>(flowBC.active ? 1 : 0) << static_cast<qint32>(flowBC.values.size());
    for (const auto& [t, v] : flowBC.values)
      ds << t << v;

    const auto& transBC = bc.getTransportBC();
    ds << static_cast<quint8>(transBC.active ? 1 : 0) << static_cast<qint32>(transBC.values.size());
    for (const auto& [t, v] : transBC.values)
      ds << t << v;
  }

  // ---- 4. Time Step Data ----
  ds << timeStepData_->initialTimeStep()
      << timeStepData_->maximumTimeStep()
      << timeStepData_->timeStepMultiplier()
      << timeStepData_->totalSimulationTime();
  ds << timeStepData_->reductionFactor();
  const auto& outputTimes = timeStepData_->outputTimes();
  ds << static_cast<qint32>(outputTimes.size());
  for (double t : outputTimes)
    ds << t;

  // ---- 5. Wells ----
  const auto& wells = wellData_->getAllWells();
  ds << static_cast<qint32>(wells.size());
  for (const auto& well : wells) {
    ds << well.id();
    ds << QString::fromStdString(well.name());
    ds << well.x() << well.y() << well.z();
  }

  // ---- 6. Stresses ----
  ds << stressData_->getCurrentStressId();
  const auto& stresses = stressData_->getAllStresses();
  ds << static_cast<qint32>(stresses.size());
  for (const auto& stress : stresses) {
    ds << stress.id;
    ds << QString::fromStdString(stress.name);
    ds << static_cast<quint8>(stress.active ? 1 : 0);

    ds << static_cast<qint32>(stress.nodeBCAssignments.size());
    for (const auto& [nodeId, bcId] : stress.nodeBCAssignments) {
      ds << static_cast<qint64>(nodeId) << bcId;
    }

    ds << static_cast<qint32>(stress.wellAssignments.size());
    for (const auto& [wellId, wa] : stress.wellAssignments) {
      ds << wellId;
      ds << static_cast<quint8>(wa.isActive() ? 1 : 0);
      ds << static_cast<quint8>(wa.isMonitoring() ? 1 : 0);
      writeTimeValues(ds, wa.pumpingRates());
      writeTimeValues(ds, wa.injectionConcentrations());
      writeTimeValues(ds, wa.measuredHeads());
      writeTimeValues(ds, wa.measuredFluxX());
      writeTimeValues(ds, wa.measuredFluxY());
      writeTimeValues(ds, wa.measuredFluxZ());
      writeTimeValues(ds, wa.measuredMoisture());
      writeTimeValues(ds, wa.measuredConcentrations());
      writeTimeValues(ds, wa.measuredConcentrationFlux());
    }
  }

  // ---- 7. Model Settings ----
  const auto& s = modelSettings_;
  ds << s.title();
  ds << static_cast<int>(s.simulationType());
  ds << static_cast<int>(s.modelType());
  ds << static_cast<quint8>(s.isPicard() ? 1 : 0);
  ds << s.storageScheme();
  ds << static_cast<quint8>(s.isConstantConductivity() ? 1 : 0);
  ds << s.maxIterations();
  ds << s.headTolerance();
  ds << s.timeStepInitial() << s.timeStepMaximum() << s.timeStepMultiplier() << s.totalTime();
  ds << s.maxTimeStepReductions();
  ds << static_cast<quint8>(s.isPressureHead() ? 1 : 0);
  ds << static_cast<quint8>(s.tracePulse() ? 1 : 0);
  ds << s.partitioning() << s.forwardRate() << s.backwardRate() << s.equilibrium() << s.decay();
  ds << s.outputDirectory();
  ds << static_cast<quint8>(s.saveVTK() ? 1 : 0);
  ds << static_cast<quint8>(s.saveTecplot() ? 1 : 0);
  ds << s.outputInterval();

  // ---- 8. Initial conditions (optional; omitted when default) ----
  // Override ids use refined node numbering and must be valid for the saved grid.
  const auto ic = initialConditionData_.serialize();
  const Model::InitialConditionData::SerializedData defaults = Model::InitialConditionData().serialize();
  const long nodeCount = initialConditionNodeCount();
  std::map<long, Model::State> overrides; // sorted: the file does not depend on hash order
  for (const auto& [nodeId, state] : ic.nodeOverrides) {
    if (!Model::InitialConditionData::isValidEntry(nodeId, state, nodeCount)) {
      ds.setStatus(QDataStream::WriteFailed);
      return;
    }
    overrides.emplace(nodeId, state);
  }
  if (!Model::InitialConditionData::isValidUniform(ic.uniformHead, ic.uniformConcentration)) {
    ds.setStatus(QDataStream::WriteFailed);
    return;
  }
  const std::vector<unsigned char> refinement[3]{gridData_->xRefinement(), gridData_->yRefinement(),
                                                  gridData_->zRefinement()};
  const BaseCellMap baseCellId(refinement);
  const bool inverse = modelSettings_.modelType() == Model::ModelSettings::ModelType::Inverse;
  auto visitCellOverrides = [&](const auto& visit) {
    const Model::HydroPropertySet defaults;
    for (int cell = 0; cell < gridData_->cellPropertyCount(); ++cell) {
      auto baseline = defaults;
      const int materialId = materialData_->getCellMaterialId(cell);
      refreshAssignedCellProperties(baseline, *materialData_, static_cast<int>(baseCellId(cell)), materialId, inverse);
      const auto& actual = gridData_->cellProperties()[cell];
      const auto manual = gridData_->cellPropertyMask(cell);
      for (int index = 0; index < Model::HYDRO_PROPERTY_COUNT; ++index) {
        if (manual[index] || !sameProperty(actual.properties[index], baseline.properties[index])) {
          visit(cell, index, actual.properties[index]);
        }
      }
    }
  };
  qint64 cellPropertyCount = 0;
  visitCellOverrides([&](int, int, const Model::RandomValue&) { ++cellPropertyCount; });
  if (cellPropertyCount > std::numeric_limits<qint32>::max()) {
    ds.setStatus(QDataStream::WriteFailed);
    return;
  }
  const auto randomFields = materialData_->cachedRandomFields();
  const bool saveRandomFields = !randomFields.empty() ||
      std::any_of(materials.begin(), materials.end(), [](const auto& material) {
        return !material.isHomogeneous() && !material.getRandomProperties().empty();
      });
  const qint64 baseCells = gridData_->isInitialized()
      ? static_cast<qint64>(gridData_->nx()) * gridData_->ny() * gridData_->nz() : 0;
  for (const auto& field : randomFields) {
    if (static_cast<qint64>(field.values.size()) != baseCells ||
        !std::all_of(field.values.begin(), field.values.end(), [](double value) { return std::isfinite(value); })) {
      ds.setStatus(QDataStream::WriteFailed);
      return;
    }
  }
  if (ic.uniformHead != defaults.uniformHead || ic.uniformConcentration != defaults.uniformConcentration ||
      !overrides.empty() || cellPropertyCount > 0 || saveRandomFields) {
    ds << kInitialConditionTag << ic.uniformHead << ic.uniformConcentration << static_cast<qint32>(overrides.size());
    for (const auto& [nodeId, state] : overrides) {
      ds << static_cast<qint64>(nodeId);
      writeState(ds, state);
    }
  }
  if (saveRandomFields) {
    ds << kRandomFieldsTag << static_cast<qint32>(randomFields.size());
    for (const auto& field : randomFields) {
      ds << static_cast<qint32>(field.materialId) << static_cast<qint32>(field.property)
         << static_cast<qint32>(field.values.size());
      for (const double value : field.values) ds << value;
    }
  }
  if (cellPropertyCount > 0) {
    ds << kCellPropertiesTag << static_cast<qint32>(cellPropertyCount);
    visitCellOverrides([&](const int cell, const int index, const Model::RandomValue& value) {
      ds << static_cast<qint32>(cell) << static_cast<quint8>(index) << static_cast<quint8>(value.isRandom)
         << value.mean << value.variance << static_cast<quint32>(value.seed)
         << static_cast<quint8>(value.covarianceType)
         << value.correlationScaleX << value.correlationScaleY << value.correlationScaleZ
         << static_cast<qint32>(value.property ? static_cast<int>(*value.property) : -1);
    });
  }
}

bool ProjectManager::readFromStream(QDataStream& ds) {
  if (!ds.device() || ds.device()->isSequential()) return false;
  std::unique_ptr<ProjectManager> scratch;
  try {
    scratch.reset(new ProjectManager);
    if (!scratch->readBody(ds) || ds.status() != QDataStream::Ok) {
      return false;
    }
    if (failLiveLoadForTest_) throw std::bad_alloc();
  } catch (const std::exception&) {
    return false;
  }
  const bool wasClean = undoStack_->isClean();
  const bool wasHoldingDirtySignal = holdDirtySignal_;
  holdDirtySignal_ = true;
  replacingData_ = true;
  gridData_->swapData(*scratch->gridData_);
  materialData_->swapData(*scratch->materialData_);
  bcData_->swapData(*scratch->bcData_);
  wellData_->swapData(*scratch->wellData_);
  stressData_->swapData(*scratch->stressData_);
  initialConditionData_.swapData(scratch->initialConditionData_);
  std::swap(*timeStepData_, *scratch->timeStepData_);
  std::swap(modelSettings_, scratch->modelSettings_);
  {
    const QSignalBlocker blocker(undoStack_.get());
    undoStack_->clear();
  }
  scratch.reset();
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
  notify([&] { emit materialData_->materialsChanged(); });
  notify([&] { emit bcData_->bcsChanged(); });
  notify([&] { emit stressData_->stressesChanged(); });
  notify([&] { emit stressData_->currentStressChanged(stressData_->getCurrentStressId()); });
  notify([&] { emit initialConditionData_.initialConditionsChanged(); });
  nonUndoableDirty_ = false;
  replacingData_ = false;
  holdDirtySignal_ = wasHoldingDirtySignal;
  notify([&] { emitIfDirtyChanged(); });
  return true;
}

bool ProjectManager::readBody(QDataStream& ds) {
  // ---- 1. Grid ----
  quint8 hasGrid = 0;
  ds >> hasGrid;
  if (ds.status() != QDataStream::Ok) return false;
  qint64 savedNodes = 0; // nodes of the grid as saved (refined numbering), for validating initial-condition ids

  if (hasGrid) {
    qint32 nx, ny, nz;
    double originX, originY, originZ;
    ds >> nx >> ny >> nz >> originX >> originY >> originZ;
    if (ds.status() != QDataStream::Ok || !gridWithinSizeLimit(nx, ny, nz, false)) return false;

    qint32 xsSize;
    ds >> xsSize;
    if (ds.status() != QDataStream::Ok || xsSize != nx) return false;
    std::vector<double> xs(xsSize);
    for (double& v : xs)
      ds >> v;

    qint32 ysSize;
    ds >> ysSize;
    if (ds.status() != QDataStream::Ok || ysSize != ny) return false;
    std::vector<double> ys(ysSize);
    for (double& v : ys)
      ds >> v;

    qint32 zsSize;
    ds >> zsSize;
    if (ds.status() != QDataStream::Ok || zsSize != nz) return false;
    std::vector<double> zs(zsSize);
    for (double& v : zs)
      ds >> v;

    qint32 xrSize;
    ds >> xrSize;
    if (ds.status() != QDataStream::Ok || xrSize < 0 || xrSize > nx) return false;
    std::vector<unsigned char> xr(xrSize);
    for (auto& b : xr)
      ds >> b;

    qint32 yrSize;
    ds >> yrSize;
    if (ds.status() != QDataStream::Ok || yrSize < 0 || yrSize > ny) return false;
    std::vector<unsigned char> yr(yrSize);
    for (auto& b : yr)
      ds >> b;

    qint32 zrSize;
    ds >> zrSize;
    if (ds.status() != QDataStream::Ok || zrSize < 0 || zrSize > nz) return false;
    std::vector<unsigned char> zr(zrSize);
    for (auto& b : zr)
      ds >> b;

    if (ds.status() != QDataStream::Ok)
      return false;
    const qint64 refinedNx = refinedCells(nx, xr);
    const qint64 refinedNy = refinedCells(ny, yr);
    const qint64 refinedNz = refinedCells(nz, zr);
    // Cell counts and point ids are stored as int, including in GridBuilder's index arithmetic.
    constexpr qint64 maxLoadedCells = std::numeric_limits<int>::max();
    if (refinedNx <= 0 || refinedNy <= 0 || refinedNz <= 0 ||
        refinedNx > maxLoadedCells / refinedNy || refinedNx * refinedNy > maxLoadedCells / refinedNz) return false;
    if (refinedNx + 1 > maxLoadedCells / (refinedNy + 1) ||
        (refinedNx + 1) * (refinedNy + 1) > maxLoadedCells / (refinedNz + 1)) return false;
    savedNodes = (refinedNx + 1) * (refinedNy + 1) * (refinedNz + 1);
    const quint64 availableMemory = availableLoadMemory();
    const quint64 estimatedBytes =
        quint64(refinedNx * refinedNy * refinedNz) * (sizeof(Model::HydroPropertySet) + 128) +
        quint64(savedNodes) * 32 + quint64(nx) * quint64(ny) * quint64(nz) * sizeof(Model::HydroPropertySet);
    if (availableMemory != 0 && estimatedBytes > availableMemory - availableMemory / 4) return false;

    // Build grid in place: views hold connections to this object (see newProject)
    gridData_->clear();
    gridData_->initialize(nx, ny, nz, xs, ys, zs);
    gridData_->setOrigin(originX, originY, originZ);
    for (int i = 0; i < static_cast<int>(xr.size()); ++i)
      gridData_->refineCellsInDirection('X', i, i, xr[i]);
    for (int i = 0; i < static_cast<int>(yr.size()); ++i)
      gridData_->refineCellsInDirection('Y', i, i, yr[i]);
    for (int i = 0; i < static_cast<int>(zr.size()); ++i)
      gridData_->refineCellsInDirection('Z', i, i, zr[i]);
    if (!rebuildGrid()) return false;
    gridData_->resizeCellProperties(gridData_->getTotalCellsWithRefinement());

    qint32 numCellMats;
    ds >> numCellMats;
    if (!countFits(ds, numCellMats, 4)) return false;
    for (qint32 i = 0; i < numCellMats; ++i) {
      qint32 matId;
      ds >> matId;
      gridData_->setCellMaterial(i, matId);
    }
  } else {
    gridData_->clear();
  }

  // ---- 2. Materials ----
  materialData_->clearMaterials();
  materialData_->clearCellAssignments();

  qint32 numMaterials;
  ds >> numMaterials;
  if (!countFits(ds, numMaterials, 37)) return false; // smallest record: fixed fields plus empty name
  for (qint32 i = 0; i < numMaterials; ++i) {
    qint32 id;
    ds >> id;
    QString name;
    ds >> name;
    qint32 r, g, b, a;
    ds >> r >> g >> b >> a;
    quint8 isHomo;
    ds >> isHomo;
    qint32 constitModel;
    ds >> constitModel;

    MaterialDefinition mat(id, name.toStdString());
    mat.setColor(QColor(r, g, b, a));
    mat.setHomogeneous(isHomo != 0);
    mat.setConstitutiveModel(static_cast<Model::ConstitutiveModel>(constitModel));

    qint32 numProps;
    ds >> numProps;
    if (!countFits(ds, numProps, 13)) return false;
    for (qint32 j = 0; j < numProps; ++j) {
      qint32 propKey;
      ds >> propKey;
      quint8 isRandom;
      ds >> isRandom;
      double mean;
      ds >> mean;
      if (isRandom) {
        double variance;
        quint32 seed;
        qint32 covType;
        double corrX, corrY, corrZ;
        ds >> variance >> seed >> covType >> corrX >> corrY >> corrZ;
        Model::RandomValue rv(mean, variance, seed,
                              static_cast<Model::CovarianceType>(covType),
                              corrX, corrY, corrZ);
        mat.setProperty(static_cast<Model::HydroProperty>(propKey), rv);
      } else {
        mat.setProperty(static_cast<Model::HydroProperty>(propKey), mean);
      }
    }

    qint32 numFlags;
    ds >> numFlags;
    if (!countFits(ds, numFlags, 5)) return false;
    for (qint32 j = 0; j < numFlags; ++j) {
      qint32 propKey;
      quint8 flagVal;
      ds >> propKey >> flagVal;
      mat.setPropertyEstimation(static_cast<Model::HydroProperty>(propKey), flagVal != 0);
    }

    materialData_->directAddMaterial(mat);
  }

  qint32 numCellAssign;
  ds >> numCellAssign;
  if (!countFits(ds, numCellAssign, 12)) return false;
  for (qint32 i = 0; i < numCellAssign; ++i) {
    qint64 cellId;
    qint32 matId;
    ds >> cellId >> matId;
    if (ds.status() != QDataStream::Ok) return false;
    materialData_->assignMaterialToCell(static_cast<long>(cellId), matId);
  }

  // ---- 3. Boundary Conditions ----
  bcData_->clearBCs();

  qint32 numBCs;
  ds >> numBCs;
  if (!countFits(ds, numBCs, 25)) return false;
  for (qint32 i = 0; i < numBCs; ++i) {
    qint32 id;
    ds >> id;
    QString name;
    ds >> name;
    qint32 type;
    ds >> type;
    unsigned char cr, cg, cb;
    ds >> cr >> cg >> cb;

    BoundaryCondition bc(name.toStdString(), static_cast<Model::BCType>(type));
    bc.setId(id);
    bc.setColor(cr, cg, cb);

    quint8 flowActive;
    qint32 flowCount;
    ds >> flowActive >> flowCount;
    bc.getFlowBC().active = flowActive != 0;
    bc.getFlowBC().values.clear();
    if (!countFits(ds, flowCount, 16)) return false;
    for (qint32 j = 0; j < flowCount; ++j) {
      double t, v;
      ds >> t >> v;
      if (ds.status() != QDataStream::Ok) return false;
      bc.getFlowBC().values[t] = v;
    }

    quint8 transActive;
    qint32 transCount;
    ds >> transActive >> transCount;
    bc.getTransportBC().active = transActive != 0;
    bc.getTransportBC().values.clear();
    if (!countFits(ds, transCount, 16)) return false;
    for (qint32 j = 0; j < transCount; ++j) {
      double t, v;
      ds >> t >> v;
      if (ds.status() != QDataStream::Ok) return false;
      bc.getTransportBC().values[t] = v;
    }

    bcData_->directAddBC(bc);
  }

  // ---- 4. Time Step Data ----
  {
    double idt, maxdt, mult, total;
    qint32 redFactor;
    ds >> idt >> maxdt >> mult >> total >> redFactor;
    timeStepData_->setInitialTimeStep(idt);
    timeStepData_->setMaximumTimeStep(maxdt);
    timeStepData_->setTimeStepMultiplier(mult);
    timeStepData_->setTotalSimulationTime(total);
    timeStepData_->setReductionFactor(redFactor);
    timeStepData_->clearOutputTimes();
    qint32 numOutputTimes;
    ds >> numOutputTimes;
    if (!countFits(ds, numOutputTimes, 8)) return false;
    for (qint32 i = 0; i < numOutputTimes; ++i) {
      double t;
      ds >> t;
      timeStepData_->addOutputTime(t);
    }
  }

  // ---- 5. Wells ----
  {
    // In place and silent, as in newProject: the load is not an edit, and the GUI refreshes the wells after it
    const QSignalBlocker wellBlock(wellData_.get());
    wellData_->clear();
  }

  qint32 numWells;
  ds >> numWells;
  if (!countFits(ds, numWells, 32)) return false;
  for (qint32 i = 0; i < numWells; ++i) {
    qint32 id;
    ds >> id;
    QString name;
    ds >> name;
    double x, y, z;
    ds >> x >> y >> z;

    Model::WellDefinition well;
    well.setId(id);
    well.setName(name.toStdString());
    well.setX(x);
    well.setY(y);
    well.setZ(z);
    wellData_->directAddWell(well);
  }

  // ---- 6. Stresses ----
  stressData_->clearAll();

  qint32 savedCurrentStressId;
  ds >> savedCurrentStressId;
  qint32 numStresses;
  ds >> numStresses;
  if (!countFits(ds, numStresses, 17)) return false;
  for (qint32 i = 0; i < numStresses; ++i) {
    qint32 id;
    ds >> id;
    QString name;
    ds >> name;
    quint8 active;
    ds >> active;

    Model::Stress stress;
    stress.id = id;
    stress.name = name.toStdString();
    stress.active = active != 0;

    qint32 numBCAssign;
    ds >> numBCAssign;
    if (!countFits(ds, numBCAssign, 12)) return false;
    for (qint32 j = 0; j < numBCAssign; ++j) {
      qint64 nodeId;
      qint32 bcId;
      ds >> nodeId >> bcId;
      // Same id rule as the initial-condition overrides: a node of the grid as saved
      if (ds.status() != QDataStream::Ok || nodeId < 0 || nodeId >= savedNodes) return false;
      stress.nodeBCAssignments[static_cast<long>(nodeId)] = bcId;
    }

    qint32 numWellAssign;
    ds >> numWellAssign;
    if (!countFits(ds, numWellAssign, 30)) return false;
    for (qint32 j = 0; j < numWellAssign; ++j) {
      qint32 wellId;
      ds >> wellId;
      quint8 isActive, isMonitoring;
      ds >> isActive >> isMonitoring;

      Model::WellStressAssignment wa;
      wa.setWellId(wellId);
      wa.setActive(isActive != 0);
      wa.setMonitoring(isMonitoring != 0);

      std::vector<Model::TimeValue> series;
      if (!readTimeValues(ds, series)) return false;
      wa.setPumpingRates(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setInjectionConcentrations(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredHeads(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredFluxX(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredFluxY(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredFluxZ(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredMoisture(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredConcentrations(series);
      if (!readTimeValues(ds, series)) return false;
      wa.setMeasuredConcentrationFlux(series);

      stress.wellAssignments[wellId] = wa;
    }

    stressData_->directAddStress(stress);
  }

  if (ds.status() != QDataStream::Ok)
    return false;

  // Restore current stress selection
  stressData_->setCurrentStress(savedCurrentStressId);

  // ---- 7. Model Settings ----
  // Always present (kProjectVersion 2 writes them): a body that ends here was cut, e.g. by a damaged
  // view offset, and must not load as "no settings" (it would keep the open project's settings).
  {
    QString title;
    ds >> title;
    qint32 simType, modType;
    ds >> simType >> modType;
    quint8 isPicard;
    ds >> isPicard;
    qint32 storScheme;
    ds >> storScheme;
    quint8 isConstCond;
    ds >> isConstCond;
    qint32 maxIter;
    ds >> maxIter;
    double headTol;
    ds >> headTol;
    double tsInit, tsMax, tsMult, tsTotal;
    ds >> tsInit >> tsMax >> tsMult >> tsTotal;
    qint32 maxTsRed;
    ds >> maxTsRed;
    quint8 pressHead, tracePulse;
    ds >> pressHead >> tracePulse;
    double partitioning, fwdRate, bwdRate, equil, decay;
    ds >> partitioning >> fwdRate >> bwdRate >> equil >> decay;
    QString outDir;
    ds >> outDir;
    quint8 saveVTK, saveTec;
    ds >> saveVTK >> saveTec;
    qint32 outInterval;
    ds >> outInterval;

    modelSettings_.setTitle(title);
    modelSettings_.setSimulationType(static_cast<Model::ModelSettings::SimulationType>(simType));
    modelSettings_.setModelType(static_cast<Model::ModelSettings::ModelType>(modType));
    modelSettings_.setIsPicard(isPicard != 0);
    modelSettings_.setStorageScheme(storScheme);
    modelSettings_.setIsConstantConductivity(isConstCond != 0);
    modelSettings_.setMaxIterations(maxIter);
    modelSettings_.setHeadTolerance(headTol);
    modelSettings_.setTimeStepInitial(tsInit);
    modelSettings_.setTimeStepMaximum(tsMax);
    modelSettings_.setTimeStepMultiplier(tsMult);
    modelSettings_.setTotalTime(tsTotal);
    modelSettings_.setMaxTimeStepReductions(maxTsRed);
    modelSettings_.setIsPressureHead(pressHead != 0);
    modelSettings_.setTracePulse(tracePulse != 0);
    modelSettings_.setPartitioning(partitioning);
    modelSettings_.setForwardRate(fwdRate);
    modelSettings_.setBackwardRate(bwdRate);
    modelSettings_.setEquilibrium(equil);
    modelSettings_.setDecay(decay);
    modelSettings_.setOutputDirectory(outDir);
    modelSettings_.setSaveVTK(saveVTK != 0);
    modelSettings_.setSaveTecplot(saveTec != 0);
    modelSettings_.setOutputInterval(outInterval);
  }

  if (ds.status() != QDataStream::Ok) {
    return false; // the settings block has no check of its own
  }

  // ---- 8. Initial conditions ----
  // A body that ends after the settings is an older file: default initial conditions. Anything else must be a
  // whole, valid block; a cut or damaged one fails the load (the scratch parse keeps the open project intact).
  Model::InitialConditionData::SerializedData ic = Model::InitialConditionData().serialize();
  if (!ds.atEnd()) {
    quint32 tag;
    qint32 count;
    ds >> tag >> ic.uniformHead >> ic.uniformConcentration >> count;
    // Smallest entry: node id (8) + field mask (1).
    if (ds.status() != QDataStream::Ok || tag != kInitialConditionTag || count < 0 ||
        count > ds.device()->bytesAvailable() / 9 ||
        !Model::InitialConditionData::isValidUniform(ic.uniformHead, ic.uniformConcentration)) {
      return false;
    }
    for (qint32 i = 0; i < count; ++i) {
      qint64 nodeId;
      ds >> nodeId;
      Model::State state;
      // Validate before inserting, and refuse a repeated id, so a later entry cannot overwrite an earlier one.
      if (ds.status() != QDataStream::Ok || !readState(ds, state) || nodeId < 0 || nodeId >= savedNodes ||
          !Model::InitialConditionData::isValidEntry(static_cast<long>(nodeId), state, static_cast<long>(savedNodes)) ||
          !ic.nodeOverrides.emplace(static_cast<long>(nodeId), state).second) {
        return false;
      }
    }
  }
  initialConditionData_.deserialize(ic);
  if (!initialConditionData_.isValid()) return false;
  bool hasRandomFields = false;
  if (!ds.atEnd()) {
    const qint64 sectionPosition = ds.device()->pos();
    quint32 tag;
    ds >> tag;
    if (ds.status() != QDataStream::Ok || !ds.device()->seek(sectionPosition)) return false;
    if (tag == kRandomFieldsTag) {
      qint32 count;
      ds >> tag >> count;
      const qint64 baseCells = gridData_->isInitialized()
          ? static_cast<qint64>(gridData_->nx()) * gridData_->ny() * gridData_->nz() : 0;
      if (ds.status() != QDataStream::Ok || count < 0 ||
          count > ds.device()->bytesAvailable() / 12 ||
          count > static_cast<qint64>(materialData_->getAllMaterials().size()) * Model::HYDRO_PROPERTY_COUNT)
        return false;
      std::vector<Model::MaterialData::CachedRandomField> fields;
      fields.reserve(count);
      for (int entry = 0; entry < count; ++entry) {
        qint32 materialId, property, size;
        ds >> materialId >> property >> size;
        if (ds.status() != QDataStream::Ok || size != baseCells ||
            size < 0 || size > ds.device()->bytesAvailable() / 8 ||
            property < 0 || property >= Model::HYDRO_PROPERTY_COUNT) return false;
        Model::MaterialData::CachedRandomField field{materialId, static_cast<Model::HydroProperty>(property), {}};
        field.values.resize(size);
        for (double& value : field.values) ds >> value;
        if (ds.status() != QDataStream::Ok) return false;
        fields.push_back(std::move(field));
      }
      if (!materialData_->setCachedRandomFields(fields)) return false;
      hasRandomFields = true;
    }
  }
  if (!hasRandomFields && gridData_->isInitialized()) {
    const auto& xSpacing = gridData_->xSpacing();
    const auto& ySpacing = gridData_->ySpacing();
    const auto& zSpacing = gridData_->zSpacing();
    for (const auto& material : materialData_->getAllMaterials()) {
      if (material.isHomogeneous()) continue;
      for (int index = 0; index < Model::HYDRO_PROPERTY_COUNT; ++index) {
        const auto property = static_cast<Model::HydroProperty>(index);
        const auto& value = material.getProperty(property);
        if (value.isRandom && value.variance > 0.0 && !material.isPropertyEstimated(property) &&
            !materialData_->generateRandomFieldForSingleProperty(
                material.id(), property, gridData_->nx(), gridData_->ny(), gridData_->nz(),
                xSpacing[0], ySpacing[0], zSpacing[0])) return false;
      }
    }
  }
  // Restore material-derived values before applying saved per-cell overrides.
  updateCellPropertiesFromMaterials();
  if (!ds.atEnd()) {
    quint32 tag;
    qint32 count;
    ds >> tag >> count;
    constexpr qint64 recordBytes = 55;
    if (ds.status() != QDataStream::Ok || tag != kCellPropertiesTag || count <= 0 ||
        count > ds.device()->bytesAvailable() / recordBytes ||
        static_cast<qint64>(count) > static_cast<qint64>(gridData_->cellPropertyCount()) * Model::HYDRO_PROPERTY_COUNT) {
      return false;
    }
    std::pair<int, int> previous{-1, -1};
    for (int entry = 0; entry < count; ++entry) {
      qint32 cell, property;
      quint8 index, random, covariance;
      quint32 seed;
      Model::RandomValue value;
      ds >> cell >> index >> random >> value.mean >> value.variance >> seed >> covariance
         >> value.correlationScaleX >> value.correlationScaleY >> value.correlationScaleZ >> property;
      if (ds.status() != QDataStream::Ok || cell < 0 || cell >= gridData_->cellPropertyCount() ||
          index >= Model::HYDRO_PROPERTY_COUNT || random > 1 || covariance > 2 || property < -1 ||
          property >= Model::HYDRO_PROPERTY_COUNT || std::pair<int, int>{cell, index} <= previous) return false;
      previous = {cell, index};
      value.isRandom = random != 0;
      value.seed = seed;
      value.covarianceType = static_cast<Model::CovarianceType>(covariance);
      if (property >= 0) value.property = static_cast<Model::HydroProperty>(property);
      auto properties = gridData_->getCellProperties(cell);
      properties.properties[index] = value;
      gridData_->setCellProperties(cell, properties);
      auto mask = gridData_->cellPropertyMask(cell);
      mask.set(index);
      gridData_->setCellPropertyMask(cell, mask);
    }
    if (!ds.atEnd()) return false;
  }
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

bool ProjectManager::exportSimulationFiles(const std::string& directory, std::string& errorMessage) const {
  // Validate first
  if (!canRunSimulation()) {
    errorMessage = "Project validation failed";
    return false;
  }

  const bool isForward = modelSettings_.modelType() == Model::ModelSettings::ModelType::Forward;
  const bool hasTransport = modelSettings_.hasTransport();
  const bool isTransient = modelSettings_.isTransient();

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
  }

  // 2. Each data class exports itself
  if (!gridData_->exportGridFile(directory + "/grid.dat", errorMessage))
    return false;
  if (!gridData_->exportNodeFile(directory + "/node.dat", errorMessage))
    return false;
  if (!materialData_->exportElementFile(directory + "/element.dat", gridData_->grid(), errorMessage))
    return false;
  if (!materialData_->exportMaterialFile(directory + "/material.dat", hasTransport, errorMessage))
    return false;
  if (!modelSettings_.exportProblemFile(directory + "/problem.dat", errorMessage))
    return false;
  if (!modelSettings_.exportSimulationFile(directory + "/simulation.dat", errorMessage))
    return false;
  if (!stressData_->exportBoundaryFile(directory + "/boundary.dat", errorMessage))
    return false;
  if (!bcData_->exportToFile(directory + "/bc.dat", hasTransport, errorMessage))
    return false;
  if (!wellData_->exportToFile(directory + "/wells.dat", errorMessage))
    return false;
  if (!timeStepData_->exportToFile(directory + "/time.dat", isTransient, errorMessage))
    return false;
  if (!stressData_->exportSourcesFile(directory + "/sources.dat", *wellData_, hasTransport, errorMessage))
    return false;

  // 3. Export observation file based on problem type
  if (isForward) {
    // Forward problem: export obwell.dat (monitoring wells)
    if (!stressData_->exportMonitoringFile(directory + "/obwell.dat", *wellData_, hasTransport, errorMessage))
      return false;
  } else {
    // Inverse problem: export invobs.dat (observation data for calibration)
    if (!stressData_->exportObservationFile(directory + "/invobs.dat", *wellData_, *gridData_, hasTransport,
                                            errorMessage))
      return false;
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
  const BaseCellMap baseCellId(refinement);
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
