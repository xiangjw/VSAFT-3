#include "MaterialData.h"
#include <algorithm>
#include <unordered_map>

namespace Model {

// MaterialDefinition special member functions - explicitly defaulted in .cpp to ensure proper DLL export
MaterialDefinition::MaterialDefinition() = default;
MaterialDefinition::~MaterialDefinition() = default;
MaterialDefinition::MaterialDefinition(const MaterialDefinition&) = default;
MaterialDefinition& MaterialDefinition::operator=(const MaterialDefinition&) = default;
MaterialDefinition::MaterialDefinition(MaterialDefinition&&) noexcept = default;
MaterialDefinition& MaterialDefinition::operator=(MaterialDefinition&&) noexcept = default;

bool MaterialDefinition::isValid() const {
    return Kx > 0 && Ky > 0 && Kz > 0 && Ss > 0 && porosity > 0 && porosity < 1.0;
}

std::string MaterialDefinition::validationMessage() const {
    if (Kx <= 0 || Ky <= 0 || Kz <= 0) {
        return "Hydraulic conductivity must be positive";
    }
    if (Ss <= 0) {
        return "Specific storage must be positive";
    }
    if (porosity <= 0 || porosity >= 1.0) {
        return "Porosity must be between 0 and 1";
    }
    return "Valid";
}

MaterialData::MaterialData() {
    // Add default material
    MaterialDefinition defaultMat;
    defaultMat.id = 0;
    defaultMat.name = "Default Material";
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
        *it = material;
        it->id = id;  // Preserve ID
    }
}

void MaterialData::removeMaterial(int id) {
    // Don't remove default material (id=0)
    if (id == 0) return;
    
    materials_.erase(
        std::remove_if(materials_.begin(), materials_.end(),
                      [id](const MaterialDefinition& m) { return m.id == id; }),
        materials_.end()
    );
    
    // Remove cell assignments
    for (auto it = cellMaterialMap_.begin(); it != cellMaterialMap_.end(); ) {
        if (it->second == id) {
            it = cellMaterialMap_.erase(it);
        } else {
            ++it;
        }
    }
}

const MaterialDefinition* MaterialData::getMaterial(int id) const {
    auto it = std::find_if(materials_.begin(), materials_.end(),
                           [id](const MaterialDefinition& m) { return m.id == id; });
    return it != materials_.end() ? &(*it) : nullptr;
}

void MaterialData::assignMaterialToCell(long cellId, int materialId) {
    cellMaterialMap_[cellId] = materialId;
}

void MaterialData::assignMaterialToCells(const std::vector<long>& cellIds, int materialId) {
    for (long cellId : cellIds) {
        cellMaterialMap_[cellId] = materialId;
    }
}

void MaterialData::clearCellAssignments() {
    cellMaterialMap_.clear();
}

int MaterialData::getMaterialForCell(long cellId) const {
    auto it = cellMaterialMap_.find(cellId);
    return it != cellMaterialMap_.end() ? it->second : 0;  // Default material
}

std::vector<long> MaterialData::getCellsWithMaterial(int materialId) const {
    std::vector<long> cells;
    for (const auto& [cellId, matId] : cellMaterialMap_) {
        if (matId == materialId) {
            cells.push_back(cellId);
        }
    }
    return cells;
}

bool MaterialData::isValid() const {
    for (const auto& mat : materials_) {
        if (!mat.isValid()) {
            return false;
        }
    }
    return !materials_.empty();
}

std::string MaterialData::validationMessage() const {
    if (materials_.empty()) {
        return "No materials defined";
    }
    for (const auto& mat : materials_) {
        if (!mat.isValid()) {
            return "Material '" + mat.name + "': " + mat.validationMessage();
        }
    }
    return "Valid";
}

} // namespace Model
