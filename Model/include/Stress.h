#pragma once

#include "ModelExport.h"
#include "WellDefinition.h"
#include <map>
#include <vector>
#include <string>

namespace Model {

/**
 * @brief Time series data for well measurements
 * Maps time -> value
 */
using TimeSeriesData = std::map<double, double>;

/**
 * @brief Well assignment data within a stress scenario
 * Defines how one well is used in this stress (pumping/monitoring with time series)
 */
struct MODEL_EXPORT WellStressAssignment {
    int wellId{-1};
    
    // Pumping data
    bool isPumping{false};
    bool hasFlow{false};
    bool hasSolute{false};
    TimeSeriesData flowData;      // Time -> flow rate
    TimeSeriesData soluteData;    // Time -> solute mass rate
    
    // Monitoring/Observation data
    bool isMonitoring{false};
    bool hasHead{false};
    bool hasConcentration{false};
    bool hasMoisture{false};
    TimeSeriesData headData;          // Time -> observed head
    TimeSeriesData concentrationData; // Time -> observed concentration
    TimeSeriesData moistureData;      // Time -> observed moisture
    
    bool isActive() const { return isPumping || isMonitoring; }
};

/**
 * @brief Stress - represents one complete pumping test scenario
 * 
 * A stress is a complete simulation setup with:
 * - Specific boundary condition assignments (which nodes/faces have which BCs)
 * - Specific well assignments (which wells are active and how they're used)
 * - Time series data for all active components
 * 
 * Multiple stresses = multiple different pumping test scenarios at the same site
 * Time steps are defined globally (not per stress)
 */
class MODEL_EXPORT Stress {
public:
    Stress();
    ~Stress() = default;
    
    Stress(const Stress&) = default;
    Stress& operator=(const Stress&) = default;
    Stress(Stress&&) noexcept = default;
    Stress& operator=(Stress&&) noexcept = default;

    // Identification
    int id{0};
    std::string name{"Stress01"};
    bool active{true};
    
    // ========== Boundary Condition Assignments ==========
    // Maps: nodeId -> BC definition ID
    std::map<long, int> nodeBCAssignments;
    
    // Maps: faceId -> BC definition ID  
    std::map<long, int> faceBCAssignments;
    
    // Assign BC to nodes/faces in this stress
    void assignBCToNode(long nodeId, int bcDefinitionId);
    void assignBCToFace(long faceId, int bcDefinitionId);
    void removeBCFromNode(long nodeId);
    void removeBCFromFace(long faceId);
    
    // Get BC assignment
    int getBCForNode(long nodeId) const;
    int getBCForFace(long faceId) const;
    
    // ========== Well Assignments ==========
    // Maps: wellId -> well stress assignment
    std::map<int, WellStressAssignment> wellAssignments;
    
    // Assign well in this stress
    void setWellAssignment(int wellId, const WellStressAssignment& assignment);
    
    // Get well assignment
    const WellStressAssignment* getWellAssignment(int wellId) const;
    WellStressAssignment* getWellAssignment(int wellId);
    
    // Remove well assignment
    void removeWellAssignment(int wellId);
    
    // Check if well is assigned
    bool hasWell(int wellId) const;
    
    // Get all assigned wells
    std::vector<int> getAssignedWells() const;
    
    // Statistics
    int assignedNodeCount() const { return static_cast<int>(nodeBCAssignments.size()); }
    int assignedFaceCount() const { return static_cast<int>(faceBCAssignments.size()); }
    int assignedWellCount() const { return static_cast<int>(wellAssignments.size()); }
    int pumpingWellCount() const;
    int monitoringWellCount() const;
    
    // Validation
    bool isValid() const;
    std::string validationMessage() const;
};

} // namespace Model