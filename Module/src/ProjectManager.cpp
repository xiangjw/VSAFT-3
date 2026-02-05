#include "ProjectManager.h"
#include "GridBuilder.h"
#include "GridData.h"
#include "MaterialData.h"
#include "BoundaryConditionData.h"
#include "TimeStepData.h"
#include "WellData.h"
#include "Stress.h"
#include "HardData.h"
#include <Qfile>
#include "UndoCommands.h"
#include <QUndoStack>   
using Model::GridData;
using Model::MaterialData;
using Model::MaterialDefinition;
using Model::BoundaryConditionData;
using Model::BoundaryCondition;
using Model::TimeStepData;
using Model::GridBuilder;

namespace Module {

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
      undoStack_(std::make_unique<QUndoStack>()) {
  // Initialize with default materials immediately (before any grid exists)
  materialData_->initializeWithDefaultMaterial(0); // 0 cells initially

  // Note: NO default BCs are created (per requirements)
}

// ========== Grid Operations ==========
// NOTE: Grid operations are implemented in ProjectManager_Grid.cpp

// ========== Material Operations ==========

bool ProjectManager::assignMaterialToCells(const std::vector<long>& cellIds, int materialId) {
  // Validate material exists (0 is valid for "Not Used")
  if (materialId != 0 && !materialData_->getMaterial(materialId)) {
    return false;
  }

  // Validate cell IDs are within grid bounds
  int totalCells = gridData_->totalCells();
  for (long cellId : cellIds) {
    if (cellId < 0 || cellId >= totalCells) {
      return false;
    }
  }

  // Push undo command instead of direct assignment
  auto* cmd = new AssignMaterialCommand(cellIds, materialId, this);
  undoStack_->push(cmd);

  materialData_->assignMaterialToCells(cellIds, materialId);
  
  // ✅ Update cell properties using MaterialData
  bool isInverseProblem = (modelSettings_.modelType() == Model::ModelSettings::ModelType::Inverse);
  for (long cellId : cellIds) {
    Model::HydroPropertySet props = materialData_->getCellProperties(
        static_cast<int>(cellId), materialId, isInverseProblem);
    gridData_->setCellProperties(static_cast<int>(cellId), props);
  }
  
  emit materialAssignmentsChanged();
  markDirty();
  notifyGridChanged();
  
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

bool ProjectManager::updateMaterial(int materialId, const MaterialDefinition& material) {
  if (!material.isValid()) {
    return false;
  }

  bool gridExists = gridData_->isInitialized();
  bool isInverseProblem = (modelSettings_.modelType() == Model::ModelSettings::ModelType::Inverse);

  // ✅ Extract BASE grid parameters (ignoring refinement)
  int baseNx = gridData_->nx();  // Base grid dimensions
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
    // Update cell properties for all cells with this material
    std::vector<long> affectedCells = materialData_->getCellsWithMaterial(materialId);
    // GridData updates properties AND emits signal
    gridData_->updateMaterialProperties(affectedCells, materialId, *materialData_, isInverseProblem);
    markDirty();
  }

  return success;
}

bool ProjectManager::removeMaterial(int materialId) {
  // Don't allow removing "Not Used" material (ID 0)
  if (materialId <= 0) {
    return false;
  }

  // ✅ MaterialData handles clearing random fields for this material
  bool result = materialData_->removeMaterial(materialId);
  if (result) {
    markDirty();
  }
  return result;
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

bool ProjectManager::removeBC(int bcId) {
  if (bcId <= 0) {
    return false;
  }

  // ✅ Use BoundaryConditionData API
  bool success = bcData_->removeBC(bcId);

  if (success) {
    // bcData_ already emits bcsChanged() signal
    // Also remove BC assignments from all stresses
    stressData_->removeBCFromAllStresses(bcId);

    markDirty();
  }

  return success;
}

bool ProjectManager::updateBC(int bcId, const BoundaryCondition& bc) {
  if (!bc.isValid()) {
    return false;
  }

 bool success = bcData_->updateBC(bcId, bc);

  if(success) 
   // bcData_ already emits bcsChanged() signal
   
   markDirty();
  return success;
}


bool ProjectManager::assignBCToNodes(int bcId, const std::vector<long>& nodeIds) {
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
  int totalNodes = gridData_->totalNodes();
  for (long nodeId : nodeIds) {
    if (nodeId < 0 || nodeId >= totalNodes) {
      return false;
    }
  }

  // Assign BC to nodes in current stress
  for (long nodeId : nodeIds) {
    currentStress->assignBCToNode(nodeId, bcId);
  }

  emit bcAssignmentsChanged();
  
  markDirty();
  return true;
}

void ProjectManager::removeNodeAssignments(const std::vector<long>& nodeIds) {
  // Get current stress
  auto* currentStress = stressData_->getCurrentStress();
  if (!currentStress) {
    return; // No active stress
  }

  // Remove BC assignments from nodes in current stress
  for (long nodeId : nodeIds) {
    currentStress->removeBCFromNode(nodeId);
  }

  emit bcAssignmentsChanged();
  
  markDirty();
}

// ========== Time Step Operations ==========

bool ProjectManager::updateTimeStepSettings(double initialDt, double doubleMaxDt, double multiplier, double totalTime,
                                            int reductionFactor) {
  // Validate inputs
  if (initialDt <= 0.0 || doubleMaxDt < initialDt || multiplier < 1.0 || totalTime <= 0.0 || reductionFactor <= 0) {
    return false;
  }

  timeStepData_->setInitialTimeStep(initialDt);
  timeStepData_->setMaximumTimeStep(doubleMaxDt);
  timeStepData_->setTimeStepMultiplier(multiplier);
  timeStepData_->setTotalSimulationTime(totalTime);
  timeStepData_->setReductionFactor(reductionFactor);

  notifyTimeStepChanged();
  markDirty();
  return true;
}

bool ProjectManager::addOutputTime(double time) {
  if (time < 0.0 || time > timeStepData_->totalSimulationTime()) {
    return false;
  }

  timeStepData_->addOutputTime(time);
  notifyTimeStepChanged();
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

// ========== Observers ==========

void ProjectManager::registerGridChangeObserver(const DataChangeCallback& callback) {
  gridObservers_.push_back(callback);
}

void ProjectManager::registerMaterialChangeObserver(const DataChangeCallback& callback) {
  materialObservers_.push_back(callback);
}

void ProjectManager::registerBCChangeObserver(const DataChangeCallback& callback) {
  bcObservers_.push_back(callback);
}

void ProjectManager::registerTimeStepChangeObserver(const DataChangeCallback& callback) {
  timeStepObservers_.push_back(callback);
}

// ========== Project Operations ==========

void ProjectManager::newProject() {
  // Reset all data
  gridData_ = std::make_unique<GridData>();

  // Clear materials and reinitialize (this also clears random fields)
  materialData_->clearMaterials();
  materialData_->clearCellAssignments();
  materialData_->initializeWithDefaultMaterial(0);

  // Reset BCs (starts empty - no default BCs per requirements)
  bcData_ = std::make_unique<BoundaryConditionData>();

  timeStepData_ = std::make_unique<TimeStepData>();
  wellData_ = std::make_unique<Model::WellData>();
  stressData_ = std::make_unique<Model::StressData>();
  hardData_ = std::make_unique<Model::HardData>();
  undoStack_->clear();  
  projectFilename_.clear();
  isDirty_ = false;

  // Notify all observers
  notifyGridChanged();
  notifyTimeStepChanged();
}

bool ProjectManager::loadProject(const std::string& filename) {
  // TODO: Implement file loading
  (void)filename;
  return false;
}

bool ProjectManager::saveProject(const std::string& filename) const {
  // TODO: Implement file saving
  (void)filename;
  return false;
}

// ========== Private Helpers ==========

void ProjectManager::notifyGridChanged() {
  for (const auto& observer : gridObservers_) {
    observer();
  }
}

void ProjectManager::notifyTimeStepChanged() {
  for (const auto& observer : timeStepObservers_) {
    observer();
  }
}

void ProjectManager::markDirty() {
  isDirty_ = true;
}

// ========== Stress Operations ==========

int ProjectManager::addStress(const Model::Stress& stress) {
  if (!stress.isValid()) {
    return -1;
  }

  int id = stressData_->addStress(stress);
  markDirty();
  return id;
}

void ProjectManager::updateStress(int stressId, const Model::Stress& stress) {
  if (!stress.isValid()) {
    return;
  }

  stressData_->updateStress(stressId, stress);
  markDirty();
}

void ProjectManager::removeStress(int stressId) {
  stressData_->removeStress(stressId);
  markDirty();
}

void ProjectManager::moveStress(int stressId, int newPosition) {
  stressData_->moveStress(stressId, newPosition);
  markDirty();
}


// ========== Hard Data Operations ==========

int ProjectManager::addHardDataPoint(const Model::HardDataPoint& point) {
  int index = hardData_->addDataPoint(point);
  markDirty();
  return index;
}

void ProjectManager::updateHardDataPoint(int index, const Model::HardDataPoint& point) {
  hardData_->updateDataPoint(index, point);
  markDirty();
}

void ProjectManager::removeHardDataPoint(int index) {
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

bool ProjectManager::updateWell(int wellId, const Model::WellDefinition& well) {
  if (!well.isValid()) {
    return false;
  }

  wellData_->updateWell(wellId, well);
  markDirty();
  return true;
}

bool ProjectManager::removeWell(int wellId) {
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
void ProjectManager::assignWellToStress(int stressId, int wellId, const Model::WellStressAssignment& assignment) {
  auto* stress = stressData_->getStress(stressId);
  if (!stress)
    return;

  if (!assignment.isValid())
    return;

  stress->assignWell(wellId, assignment);
  markDirty();
}

void ProjectManager::removeWellFromStress(int stressId, int wellId) {
  auto* stress = stressData_->getStress(stressId);
  if (!stress)
    return;

  stress->removeWellAssignment(wellId);
  markDirty();
}

Model::WellStressAssignment* ProjectManager::getWellAssignment(int stressId, int wellId) {
  auto* stress = stressData_->getStress(stressId);
  if (!stress)
    return nullptr;

  return stress->getWellAssignment(wellId);
}

const Model::WellStressAssignment* ProjectManager::getWellAssignment(int stressId, int wellId) const {
  auto* stress = stressData_->getStress(stressId);
  if (!stress)
    return nullptr;

  return stress->getWellAssignment(wellId);
}

void ProjectManager::initializeDefaultData() {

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

void ProjectManager::updateCellPropertiesFromMaterials() {
  if (!gridData_->isInitialized()) {
    return;
  }
  
  bool isInverseProblem = (modelSettings_.modelType() == Model::ModelSettings::ModelType::Inverse);
  int totalCells = gridData_->totalCells();
  
  for (int cellId = 0; cellId < totalCells; ++cellId) {
    int materialId = gridData_->getCellMaterial(cellId);
    Model::HydroPropertySet props = materialData_->getCellProperties(cellId, materialId, isInverseProblem);
    gridData_->setCellProperties(cellId, props);
  }
}



double ProjectManager::getCellProperty(long cellId, Model::HydroProperty property) const {
  return gridData_->getCellProperty(static_cast<int>(cellId), property);
}

void ProjectManager::setCellProperty(long cellId, Model::HydroProperty property, double value) {
  gridData_->setCellProperty(static_cast<int>(cellId), property, value);
  markDirty();
}

Model::HydroPropertySet ProjectManager::getCellProperties(long cellId) const {
  return gridData_->getCellProperties(static_cast<int>(cellId));
}

void ProjectManager::setCellProperties(long cellId, const Model::HydroPropertySet& properties) {
  gridData_->setCellProperties(static_cast<int>(cellId), properties);
  markDirty();
}


} // namespace Module