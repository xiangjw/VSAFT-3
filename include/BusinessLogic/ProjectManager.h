#pragma once

#include "BusinessLogicExport.h"
#include "DataLayer/GridData.h"
#include "DataLayer/MaterialData.h"
#include "DataLayer/BoundaryConditionData.h"
#include <memory>
#include <functional>

namespace BusinessLogic {

/**
 * @brief Observer pattern callback for data changes
 */
using DataChangeCallback = std::function<void()>;

/**
 * @brief Central business logic coordinator
 * Manages all domain logic and coordinates between data and presentation
 */
class BUSINESSLOGIC_API ProjectManager {
public:
    static ProjectManager& instance();
    
    // Prevent copying
    ProjectManager(const ProjectManager&) = delete;
    ProjectManager& operator=(const ProjectManager&) = delete;
    
    // Data accessors (read-only for presentation layer)
    const DataLayer::GridData& gridData() const { return *gridData_; }
    const DataLayer::MaterialData& materialData() const { return *materialData_; }
    const DataLayer::BoundaryConditionData& bcData() const { return *bcData_; }
    
    // Business operations
    bool createNewGrid(int nx, int ny, int nz, double dx, double dy, double dz);
    bool assignMaterialToCells(const std::vector<long>& cellIds, int materialId);
    bool addFaceBoundaryCondition(long faceId, DataLayer::BCType type, double value, const std::string& name);
    bool addNodeBoundaryCondition(long nodeId, DataLayer::BCType type, double value, const std::string& name);
    
    // Validation
    bool validateProject(std::string& errorMessage) const;
    bool canRunSimulation() const;
    
    // Observers for data changes
    void registerGridChangeObserver(const DataChangeCallback& callback);
    void registerMaterialChangeObserver(const DataChangeCallback& callback);
    void registerBCChangeObserver(const DataChangeCallback& callback);
    
    // Project operations
    void newProject();
    bool loadProject(const std::string& filename);
    bool saveProject(const std::string& filename) const;
    
private:
    ProjectManager();
    ~ProjectManager() = default;
    
    void notifyGridChanged();
    void notifyMaterialChanged();
    void notifyBCChanged();
    
    std::unique_ptr<DataLayer::GridData> gridData_;
    std::unique_ptr<DataLayer::MaterialData> materialData_;
    std::unique_ptr<DataLayer::BoundaryConditionData> bcData_;
    
    std::vector<DataChangeCallback> gridObservers_;
    std::vector<DataChangeCallback> materialObservers_;
    std::vector<DataChangeCallback> bcObservers_;
    
    bool isDirty_{false};
    std::string projectFilename_;
};

} // namespace BusinessLogic
