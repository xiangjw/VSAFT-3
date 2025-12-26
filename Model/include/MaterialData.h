#pragma once

#include "ModelExport.h"
#include "MaterialDefinition.h"
#include <vector>
#include <unordered_map>

namespace Model {

class MODEL_EXPORT MaterialData {
 public:
    MaterialData();  // Add constructor
    
    // Material management
    void addMaterial(const MaterialDefinition& material);
    void updateMaterial(int id, const MaterialDefinition& material);
    void removeMaterial(int id);
    
    const MaterialDefinition* getMaterial(int id) const;
    std::vector<MaterialDefinition>& getAllMaterials() { return materials_; }
    const std::vector<MaterialDefinition>& getAllMaterials() const { return materials_; }
    
    int getMaterialCount() const { return static_cast<int>(materials_.size()); }
    
    // Cell assignments (cellId -> materialId)
    void assignMaterialToCell(long cellId, int materialId);
    void assignMaterialToCells(const std::vector<long>& cellIds, int materialId);
    void clearCellAssignments();
    
    int getMaterialForCell(long cellId) const;
    std::vector<long> getCellsWithMaterial(int materialId) const;

    // Validation
    bool isValid() const;
    std::string validationMessage() const;
    
    // Get all cell assignments
    std::unordered_map<long, int> getAllCellAssignments() const;
    
    // Update cell assignments after grid refinement
    // Maps old cell IDs to new cell IDs with same material
    void updateCellAssignmentsAfterRefinement(
        const std::unordered_map<long, std::vector<long>>& oldToNewCellMapping);

private:
    std::vector<MaterialDefinition> materials_;
    std::unordered_map<long, int> cellAssignments_;  // cellId -> materialId
    int nextMaterialId_{1};
};

} // namespace Model
