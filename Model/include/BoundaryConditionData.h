#pragma once

#include "ModelExport.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include <QtGui/QColor>

namespace Model {

/**
 * @brief Boundary condition types
 */
enum class BCType { 
    NoFlow = 0, 
    ConstantHead = 1, 
    ConstantFlux = 2, 
    Well = 3,
    TimeDependentHead = 4,
    TimeDependentFlux = 5
};

/**
 * @brief Time-dependent boundary condition value
 * Maps time (days) to value
 */
using TimeValueMap = std::map<double, double>;

/**
 * @brief Boundary condition definition (template for creating BCs)
 */
struct MODEL_API BoundaryConditionDefinition {
    BoundaryConditionDefinition();
    ~BoundaryConditionDefinition();
    BoundaryConditionDefinition(const BoundaryConditionDefinition&);
    BoundaryConditionDefinition& operator=(const BoundaryConditionDefinition&);
    BoundaryConditionDefinition(BoundaryConditionDefinition&&) noexcept;
    BoundaryConditionDefinition& operator=(BoundaryConditionDefinition&&) noexcept;

    int id{-1};                     // Unique BC definition ID
    std::string name;               // BC name
    QColor color{200, 100, 100};    // Visualization color
    BCType type{BCType::NoFlow};    // BC type
    bool active{true};              // Is BC active
    
    // For constant BCs
    double constantValue{0.0};      // Single constant value
    
    // For time-dependent BCs
    TimeValueMap timeValues;        // Time-dependent values
    
    bool isValid() const;
    std::string validationMessage() const;
    
    // Get value at specific time (interpolates if needed)
    double getValueAtTime(double time) const;
};

/**
 * @brief Assignment of BC definition to geometric entities
 */
struct MODEL_API BoundaryConditionAssignment {
    int bcDefinitionId{-1};         // Which BC definition to use
    std::vector<long> entityIds;    // Face IDs or Node IDs
    
    bool isValid() const;
};

/**
 * @brief Container for boundary condition data
 * Separates BC definitions from their geometric assignments
 */
class MODEL_API BoundaryConditionData {
public:
    BoundaryConditionData();
    ~BoundaryConditionData() = default;

    // ========== BC Definitions Management ==========
    // Add a new BC definition and return its ID
    int addBCDefinition(const BoundaryConditionDefinition& bcDef);
    
    // Update existing BC definition
    void updateBCDefinition(int id, const BoundaryConditionDefinition& bcDef);
    
    // Remove BC definition (also removes all assignments using it)
    void removeBCDefinition(int id);
    
    // Get BC definition by ID
    const BoundaryConditionDefinition* getBCDefinition(int id) const;
    BoundaryConditionDefinition* getBCDefinition(int id);
    
    // Get all BC definitions
    const std::vector<BoundaryConditionDefinition>& getAllBCDefinitions() const { 
        return bcDefinitions_; 
    }
    
    // Get BC definitions by type
    std::vector<const BoundaryConditionDefinition*> getBCDefinitionsByType(BCType type) const;
    
    // ========== Face BC Assignments ==========
    // Assign BC definition to faces
    void assignBCToFaces(int bcDefinitionId, const std::vector<long>& faceIds);
    
    // Remove BC assignment from faces
    void removeFaceAssignments(const std::vector<long>& faceIds);
    
    // Get BC definition ID assigned to a face (-1 if none)
    int getFaceBCDefinitionId(long faceId) const;
    
    // Get all faces assigned to a BC definition
    std::vector<long> getFacesWithBC(int bcDefinitionId) const;
    
    // Get all face assignments
    const std::unordered_map<long, int>& getAllFaceAssignments() const { 
        return faceAssignments_; 
    }
    
    // ========== Node BC Assignments ==========
    // Assign BC definition to nodes
    void assignBCToNodes(int bcDefinitionId, const std::vector<long>& nodeIds);
    
    // Remove BC assignment from nodes
    void removeNodeAssignments(const std::vector<long>& nodeIds);
    
    // Get BC definition ID assigned to a node (-1 if none)
    int getNodeBCDefinitionId(long nodeId) const;
    
    // Get all nodes assigned to a BC definition
    std::vector<long> getNodesWithBC(int bcDefinitionId) const;
    
    // Get all node assignments
    const std::unordered_map<long, int>& getAllNodeAssignments() const { 
        return nodeAssignments_; 
    }
    
    // ========== Clear Operations ==========
    void clearAll();
    void clearAllDefinitions();
    void clearAllFaceAssignments();
    void clearAllNodeAssignments();
    
    // ========== Statistics ==========
    int getBCDefinitionCount() const { return static_cast<int>(bcDefinitions_.size()); }
    int getAssignedFaceCount() const { return static_cast<int>(faceAssignments_.size()); }
    int getAssignedNodeCount() const { return static_cast<int>(nodeAssignments_.size()); }
    
    // ========== Validation ==========
    bool isValid() const;
    std::string validationMessage() const;

private:
    // BC definitions (templates)
    std::vector<BoundaryConditionDefinition> bcDefinitions_;
    int nextBCDefinitionId_{1};
    
    // Assignments: entity ID -> BC definition ID
    std::unordered_map<long, int> faceAssignments_;  // faceId -> bcDefinitionId
    std::unordered_map<long, int> nodeAssignments_;  // nodeId -> bcDefinitionId
    
    // Helper: Find BC definition by ID
    std::vector<BoundaryConditionDefinition>::iterator findBCDefinition(int id);
    std::vector<BoundaryConditionDefinition>::const_iterator findBCDefinition(int id) const;
};

// Helper functions
MODEL_API std::string bcTypeToString(BCType type);
MODEL_API BCType bcTypeFromString(const std::string& str);

} // namespace Model
