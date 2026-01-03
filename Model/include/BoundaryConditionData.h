#pragma once

#include "ModelExport.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <map>

namespace Model {

/**
 * @brief Boundary condition type enumeration
 */
enum class BCType {
    Head,           // Specified head (Dirichlet for flow)
    Flux,           // Specified flux (Neumann for flow)
    Concentration,  // Specified concentration (Dirichlet for transport)
    ConcFlux,       // Specified concentration flux (Neumann for transport)
    HeadConc,       // Combined head and concentration
    FluxConc        // Combined flux and concentration flux
};

/**
 * @brief Convert BCType to string
 */
MODEL_EXPORT std::string bcTypeToString(BCType type);

/**
 * @brief Convert string to BCType
 */
MODEL_EXPORT BCType stringToBCType(const std::string& str);

/**
 * @brief Single boundary condition definition with time-varying values
 */
struct MODEL_EXPORT BCDefinition {
    bool active{true};                  // Is this BC component active?
    std::map<double, double> values;    // Time -> Value mapping
    
    BCDefinition();
    explicit BCDefinition(double constantValue);
    
    // Get value at specific time (interpolated if necessary)
    double getValueAtTime(double time) const;
    
    // Set constant value
    void setConstantValue(double value);
    
    // Add time-varying value
    void addTimeValue(double time, double value);
    
    // Clear all values
    void clear();
};

/**
 * @brief Complete boundary condition entry
 */
class MODEL_EXPORT BoundaryCondition {
public:
    BoundaryCondition();
    explicit BoundaryCondition(const std::string& name, BCType type);
    ~BoundaryCondition() = default;
    
    // ========== Basic Properties ==========
    int getId() const { return id_; }
    void setId(int id) { id_ = id; }
    
    const std::string& getName() const { return name_; }
    void setName(const std::string& name) { name_ = name; }
    
    BCType getType() const { return type_; }
    void setType(BCType type) { type_ = type; }
    
    // ========== Color (for visualization) ==========
    void setColor(unsigned char r, unsigned char g, unsigned char b);
    void getColor(unsigned char& r, unsigned char& g, unsigned char& b) const;
    
    // ========== BC Definitions ==========
    BCDefinition& getFlowBC() { return flowBC_; }
    const BCDefinition& getFlowBC() const { return flowBC_; }
    
    BCDefinition& getTransportBC() { return transportBC_; }
    const BCDefinition& getTransportBC() const { return transportBC_; }
    
    // ========== Validation ==========
    bool isValid() const;
    std::string getValidationMessage() const;
    
    // ========== Serialization ==========
    void serialize(std::ostream& out) const;
    bool deserialize(std::istream& in);
    
private:
    int id_{0};
    std::string name_;
    BCType type_{BCType::Head};
    unsigned char color_[3]{128, 128, 128};  // RGB color
    
    BCDefinition flowBC_;       // For Head, Flux, or flow component
    BCDefinition transportBC_;  // For Concentration, ConcFlux, or transport component
};

/**
 * @brief Boundary condition database and node assignment manager
 * 
 * Manages:
 * - Collection of BC definitions
 * - Node-to-BC assignments
 */
class MODEL_EXPORT BoundaryConditionData {
public:
    BoundaryConditionData();
    ~BoundaryConditionData() = default;
    
    // ========== BC Management ==========
    
    // Add new BC (returns assigned ID)
    int addBC(const BoundaryCondition& bc);
    
    // Remove BC (nodes assigned to it become unassigned)
    bool removeBC(int bcId);
    
    // Get BC by ID
    BoundaryCondition* getBC(int id);
    const BoundaryCondition* getBC(int id) const;
    
    // Get all BCs
    std::vector<BoundaryCondition>& getAllBCs() { return boundaryConditions_; }
    const std::vector<BoundaryCondition>& getAllBCs() const { return boundaryConditions_; }
    
    // Get BC count
    int bcCount() const { return static_cast<int>(boundaryConditions_.size()); }
    
    // Clear all BCs
    void clearBCs();
    
    // Generate next BC name (BC1, BC2, BC3...)
    std::string generateNextBCName() const;
    
    // ========== Node Assignment ==========
    
    // Assign BC to node
    void assignBCToNode(long nodeId, int bcId);
    
    // Assign BC to multiple nodes
    void assignBCToNodes(const std::vector<long>& nodeIds, int bcId);
    
    // Get BC ID for node (returns -1 if not assigned)
    int getNodeBCId(long nodeId) const;
    
    // Get all node assignments
    const std::unordered_map<long, int>& getAllNodeAssignments() const {
        return nodeAssignments_;
    }
    
    // Clear node assignments
    void clearNodeAssignments();
    
    // Remove assignment for specific node
    void removeNodeAssignment(long nodeId);
    
    // ========== Statistics ==========
    
    // Get number of nodes assigned to each BC
    std::unordered_map<int, int> getBCUsageStatistics() const;
    
    // Get nodes assigned to specific BC
    std::vector<long> getNodesWithBC(int bcId) const;
    
    // Count nodes with specific BC
    int countNodesWithBC(int bcId) const;
    
    // ========== Validation ==========
    bool isValid() const;
    std::string getValidationMessage() const;
    
    // ========== Serialization ==========
    void serialize(std::ostream& out) const;
    bool deserialize(std::istream& in);
    
    // ========== Clear Operations ==========
    void clearAll();
    
private:
    std::vector<BoundaryCondition> boundaryConditions_;
    std::unordered_map<long, int> nodeAssignments_;  // nodeId -> bcId
    int nextBCId_{1};
};

} // namespace Model
