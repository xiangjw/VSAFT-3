#pragma once

#include "ModelExport.h"
#include "WellDefinition.h"
#include <vector>
#include <unordered_map>
#include <string>

namespace Model {

/**
 * @brief Container for well definition management
 * Manages well definitions and their node assignments (one well -> one node)
 */
class MODEL_EXPORT WellData {
public:
    WellData();
    ~WellData() = default;

    // ========== Well Definition Management ==========
    
    // Add new well and return its ID
    int addWell(const WellDefinition& well);
    
    // Update existing well
    void updateWell(int wellId, const WellDefinition& well);
    
    // Remove well by ID
    void removeWell(int wellId);
    
    // Get well by ID
    const WellDefinition* getWell(int wellId) const;
    WellDefinition* getWell(int wellId);
    
    // Get all wells
    const std::vector<WellDefinition>& getAllWells() const { return wells_; }
    
    // Get wells by type
    std::vector<const WellDefinition*> getWellsByType(WellType type) const;
    std::vector<const WellDefinition*> getPumpingWells() const;
    std::vector<const WellDefinition*> getMonitoringWells() const;
    
    // ========== Node Assignment (One Well -> One Node) ==========
    
    // Assign well to a specific node
    void assignWellToNode(int wellId, long nodeId);
    
    // Get the node assigned to a well (-1 if not assigned)
    long getNodeForWell(int wellId) const;
    
    // Get the well assigned to a node (-1 if not assigned)
    int getWellForNode(long nodeId) const;
    
    // Remove well assignment from its node
    void removeWellFromNode(int wellId);
    
    // Clear all node assignments
    void clearAllNodeAssignments();
    
    // ========== Statistics ==========
    
    int getWellCount() const { return static_cast<int>(wells_.size()); }
    int getAssignedWellCount() const { return static_cast<int>(wellToNode_.size()); }
    
    // ========== Validation ==========
    
    bool isValid() const;
    std::string validationMessage() const;
    
    // ========== Clear ==========
    
    void clearAll();

private:
    std::vector<WellDefinition> wells_;
    int nextWellId_{1};
    
    // Well to node assignment (one-to-one mapping)
    std::unordered_map<int, long> wellToNode_;  // wellId -> nodeId
    std::unordered_map<long, int> nodeToWell_;  // nodeId -> wellId
    
    // Helper: Find well by ID
    std::vector<WellDefinition>::iterator findWell(int wellId);
    std::vector<WellDefinition>::const_iterator findWell(int wellId) const;
};

} // namespace Model