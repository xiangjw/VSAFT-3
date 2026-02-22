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
#include <memory>
#include <functional>
#include <vector>
#include <string>
#include <unordered_map>
#include <QObject>
#include <QUndoStack>
#include <QDataStream>

namespace Module {

/**
 * @brief Observer pattern callback for data changes
 */
using DataChangeCallback = std::function<void()>;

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
  void initializeDefaultData() const;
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
  bool createNewGrid(int nx, int ny, int nz, double dx, double dy, double dz);

  bool createVariableGrid(const std::vector<double>& xSpacing,
                          const std::vector<double>& ySpacing,
                          const std::vector<double>& zSpacing,
                          double originX = 0.0,
                          double originY = 0.0,
                          double originZ = 0.0);

  bool refineGridCells(char direction, int start, int end, unsigned char level);

  // ========== Material Operations ==========
  bool assignMaterialToCells(const std::vector<long>& cellIds, int materialId);
  int addMaterial(const Model::MaterialDefinition& material);
  bool updateMaterial(int materialId, const Model::MaterialDefinition& material);
  bool removeMaterial(int materialId);

  // ✅ NEW: Cell Property Operations (ONLY ADDITION - NO CHANGES TO EXISTING CODE)
  /**
   * @brief Update all cell properties from current material assignments
   * Call after material assignment or material property changes
   */
  void updateCellPropertiesFromMaterials() const;


  /**
   * @brief Get cell property value
   */
  double getCellProperty(long cellId, Model::HydroProperty property) const;

  /**
   * @brief Set cell property value
   */
  void setCellProperty(long cellId, Model::HydroProperty property, double value);

  /**
   * @brief Get all properties for a cell
   */
  Model::HydroPropertySet getCellProperties(long cellId) const;

  /**
   * @brief Set all properties for a cell
   */
  void setCellProperties(long cellId, const Model::HydroPropertySet& properties);

  // ========== Boundary Condition Operations ==========
  // BC management
  int addBC(const Model::BoundaryCondition& bc);
  bool updateBC(int bcId, const Model::BoundaryCondition& bc);
  bool removeBC(int bcId);
  bool assignBCToNodes(int bcId, const std::vector<long>& nodeIds);
  void removeNodeAssignments(const std::vector<long>& nodeIds);

  // ========== Time Step Operations ==========
  bool updateTimeStepSettings(double initialDt, double maxDt, double multiplier,
                              double totalTime, int reductionFactor);
  bool addOutputTime(double time);

  // ========== Validation ==========
  bool validateProject(std::string& errorMessage) const;
  bool canRunSimulation() const;

  // ========== Observer Registration ==========
  void registerGridChangeObserver(const DataChangeCallback& callback);
  void registerMaterialChangeObserver(const DataChangeCallback& callback);
  void registerBCChangeObserver(const DataChangeCallback& callback);
  void registerTimeStepChangeObserver(const DataChangeCallback& callback);

  // ========== Project Operations ==========
  void newProject();
  bool loadProject(const std::string& filename);
  bool saveProject(const std::string& filename) const;

  // Stream-based serialization (used by MainWindow for combined project+view files)
  void writeToStream(QDataStream& ds) const;
  bool readFromStream(QDataStream& ds);

  bool isDirty() const { return isDirty_; }
  const std::string& projectFilename() const { return projectFilename_; }
  void setProjectFilename(const std::string& fn) { projectFilename_ = fn; }

  // Add settings access
  const Model::ModelSettings& modelSettings() const { return modelSettings_; }

  // Update model settings and mark project dirty
  void updateModelSettings(const Model::ModelSettings& settings);

  // Add initial condition access
  Model::InitialConditionData& initialConditionData() {
    return initialConditionData_;
  }

  const Model::InitialConditionData& initialConditionData() const {
    return initialConditionData_;
  }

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
  void updateStress(int stressId, const Model::Stress& stress);
  void removeStress(int stressId);
  void moveStress(int stressId, int newPosition);

  // Hard data operations
  Model::HardData& hardData() { return *hardData_; }
  const Model::HardData& hardData() const { return *hardData_; }

  int addHardDataPoint(const Model::HardDataPoint& point);
  void updateHardDataPoint(int index, const Model::HardDataPoint& point);
  void removeHardDataPoint(int index);

  bool importHardDataFromCSV(const std::string& filename, std::string& errorMsg);
  bool exportHardDataToCSV(const std::string& filename, std::string& errorMsg) const;

  // Well assignments in stress
  void assignWellToStress(int stressId, int wellId, const Model::WellStressAssignment& assignment);
  void removeWellFromStress(int stressId, int wellId);

  Model::WellStressAssignment* getWellAssignment(int stressId, int wellId);
  const Model::WellStressAssignment* getWellAssignment(int stressId, int wellId) const;

  // ========== Undo/Redo Support ==========
  QUndoStack* undoStack() { return undoStack_.get(); }
  const QUndoStack* undoStack() const { return undoStack_.get(); }

signals:
  void materialAssignmentsChanged();
  void bcAssignmentsChanged();

private:
  ProjectManager();

  // Data storage
  std::unique_ptr<Model::GridData> gridData_;
  std::unique_ptr<Model::MaterialData> materialData_;
  std::unique_ptr<Model::BoundaryConditionData> bcData_;
  std::unique_ptr<Model::TimeStepData> timeStepData_;
  std::unique_ptr<Model::WellData> wellData_;
  std::unique_ptr<Model::StressData> stressData_;
  std::unique_ptr<Model::HardData> hardData_;

  // Undo/Redo support
  std::unique_ptr<QUndoStack> undoStack_;

  // Project state
  std::string projectFilename_;
  bool isDirty_{false};
  void markDirty();

  // Observers
  std::vector<DataChangeCallback> gridObservers_;
  std::vector<DataChangeCallback> materialObservers_;
  std::vector<DataChangeCallback> bcObservers_;
  std::vector<DataChangeCallback> timeStepObservers_;

  // Helper methods for notifications
  void notifyGridChanged() const;
  void notifyTimeStepChanged() const;

  // Helper methods for grid refinement
  std::unordered_map<long, std::vector<long>> calculateCellMappingAfterRefinement(
      char direction, int start, int end, unsigned char level) const;

  static long calculateNewCellId(int i, int j, int k, int subIndex,
                                 char direction, int refineStart, int splitFactor,
                                 int nx, int ny, int nz);

  Model::ModelSettings modelSettings_;
  Model::InitialConditionData initialConditionData_;
};

} // namespace Module