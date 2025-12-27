#pragma once

#include "ModelExport.h"
#include "WellDefinition.h"
#include <vector>
#include <unordered_map>
#include <string>

namespace Model {

/**
 * @brief Container for well data management
 * Manages well definitions and their node assignments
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
    
    // Remove well (also removes node assignments)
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
    
    // ========== Node Assignment ==========
    
    // Manually assign well to specific nodes
    void assignWellToNodes(int wellId, const std::vector<long>& nodeIds);
    
    // Auto-assign well to nodes based on location
    void autoAssignWellToGrid(int wellId, int nx, int ny, int nz,
                              double dx, double dy, double dz,
                              double originX, double originY, double originZ);
    
    // Get nodes assigned to a well
    std::vector<long> getNodesForWell(int wellId) const;
    
    // Get well ID assigned to a node (-1 if none)
    int getWellForNode(long nodeId) const;
    
    // Remove well assignments from nodes
    void removeWellFromNodes(const std::vector<long>& nodeIds);
    void clearAllNodeAssignments();
    
    // ========== Statistics ==========
    
    int getWellCount() const { return static_cast<int>(wells_.size()); }
    int getAssignedNodeCount() const { return static_cast<int>(nodeAssignments_.size()); }
    
    // ========== Validation ==========
    
    bool isValid() const;
    std::string validationMessage() const;
    
    // ========== Clear ==========
    
    void clearAll();

private:
    std::vector<WellDefinition> wells_;
    int nextWellId_{1};
    
    // Node assignments: nodeId -> wellId
    std::unordered_map<long, int> nodeAssignments_;
    
    // Helper: Find well by ID
    std::vector<WellDefinition>::iterator findWell(int wellId);
    std::vector<WellDefinition>::const_iterator findWell(int wellId) const;
};

} // namespace Model