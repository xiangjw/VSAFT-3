#include "MaterialData.h"
#include <algorithm>

namespace Model {

// ========== MaterialData Implementation ==========

MaterialData::MaterialData() {
    // Create default material
    MaterialDefinition defaultMat;
    defaultMat.id = 0;
    defaultMat.name = "Default Material";
    defaultMat.color = QColor(200, 200, 200);
    materials_.push_back(defaultMat);
}

void MaterialData::addMaterial(const MaterialDefinition& material) {
    MaterialDefinition newMat = material;
    newMat.id = nextMaterialId_++;
    materials_.push_back(newMat);
}

void MaterialData::updateMaterial(int id, const MaterialDefinition& material) {
    auto it = std::find_if(materials_.begin(), materials_.end(),
                          [id](const MaterialDefinition& m) { return m.id == id; });
    if (it != materials_.end()) {
        MaterialDefinition updated = material;
        updated.id = id;  // Preserve ID
        *it = updated;
    }
}

void MaterialData::removeMaterial(int id) {
    // Don't allow removing default material (id = 0)
    if (id == 0) return;
    
    materials_.erase(
        std::remove_if(materials_.begin(), materials_.end(),
                      [id](const MaterialDefinition& m) { return m.id == id; }),
        materials_.end()
    );
}

const MaterialDefinition* MaterialData::getMaterial(int id) const {
    auto it = std::find_if(materials_.begin(), materials_.end(),
                          [id](const MaterialDefinition& m) { return m.id == id; });
    return (it != materials_.end()) ? &(*it) : nullptr;
}

void MaterialData::assignMaterialToCell(long cellId, int materialId) {
    cellAssignments_[cellId] = materialId;
}

void MaterialData::assignMaterialToCells(const std::vector<long>& cellIds, int materialId) {
    for (long cellId : cellIds) {
        cellAssignments_[cellId] = materialId;
    }
}

void MaterialData::clearCellAssignments() {
    cellAssignments_.clear();
}

int MaterialData::getMaterialForCell(long cellId) const {
    auto it = cellAssignments_.find(cellId);
    return (it != cellAssignments_.end()) ? it->second : 0;  // Default to material 0
}

std::vector<long> MaterialData::getCellsWithMaterial(int materialId) const {
    std::vector<long> cells;
    for (const auto& pair : cellAssignments_) {
        if (pair.second == materialId) {
            cells.push_back(pair.first);
        }
    }
    return cells;
}

bool MaterialData::isValid() const {
    if (materials_.empty()) {
        return false;
    }
    
    for (const auto& mat : materials_) {
        if (!mat.isValid()) {
            return false;
        }
    }
    
    return true;
}

std::string MaterialData::validationMessage() const {
    if (materials_.empty()) {
        return "No materials defined";
    }
    
    for (const auto& mat : materials_) {
        if (!mat.isValid()) {
            return "Material '" + mat.name.toStdString() + "': " + mat.validationMessage();
        }
    }
    
    return "Valid";
}

std::unordered_map<long, int> MaterialData::getAllCellAssignments() const {
    return cellAssignments_;
}

void MaterialData::updateCellAssignmentsAfterRefinement(
    const std::unordered_map<long, std::vector<long>>& oldToNewCellMapping) {
    
    // Create new assignments map
    std::unordered_map<long, int> newAssignments;
    
    // For each old cell assignment
    for (const auto& [oldCellId, materialId] : cellAssignments_) {
        // Check if this cell was refined
        auto it = oldToNewCellMapping.find(oldCellId);
        
        if (it != oldToNewCellMapping.end()) {
            // Cell was refined - assign same material to all new cells
            for (long newCellId : it->second) {
                newAssignments[newCellId] = materialId;
            }
        } else {
            // Cell was not refined - keep original assignment
            // (but cell ID may have shifted due to refinement of other cells)
            newAssignments[oldCellId] = materialId;
        }
    }
    
    // Replace with new assignments
    cellAssignments_ = std::move(newAssignments);
}

// ========== REMOVED: Helper Functions ==========
// DELETE THESE - they are already in MaterialDefinition.cpp:/
/*
std::string constitutiveModelToString(ConstitutiveModel model) {
    // ... REMOVED
}

ConstitutiveModel constitutiveModelFromString(const std::string& str) {
    // ... REMOVED
}
*/

} // namespace Model
