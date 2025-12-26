#include "MaterialData.h"
#include <algorithm>
#include <stdexcept>

namespace Model {

// ========== MaterialDefinition Implementation ==========

MaterialDefinition::MaterialDefinition() = default;

MaterialDefinition::~MaterialDefinition() = default;

MaterialDefinition::MaterialDefinition(const MaterialDefinition&) = default;

MaterialDefinition& MaterialDefinition::operator=(const MaterialDefinition&) = default;

MaterialDefinition::MaterialDefinition(MaterialDefinition&&) noexcept = default;

MaterialDefinition& MaterialDefinition::operator=(MaterialDefinition&&) noexcept = default;

bool MaterialDefinition::isValid() const {
    // Check conductivities are positive
    if (Kx <= 0.0 || Ky <= 0.0 || Kz <= 0.0) {
        return false;
    }
    
    // Check porosity is in valid range [0, 1]
    if (porosity < 0.0 || porosity > 1.0) {
        return false;
    }
    
    // Check specific storage is positive
    if (Ss <= 0.0) {
        return false;
    }
    
    // Check saturated and residual content are in valid range
    if (saturatedContent < 0.0 || saturatedContent > 1.0 ||
        residualContent < 0.0 || residualContent > 1.0) {
        return false;
    }
    
    // Saturated content must be greater than residual content
    if (saturatedContent <= residualContent) {
        return false;
    }
    
    // Check bulk density is positive
    if (bulkDensity <= 0.0) {
        return false;
    }
    
    return true;
}

std::string MaterialDefinition::validationMessage() const {
    if (Kx <= 0.0 || Ky <= 0.0 || Kz <= 0.0) {
        return "Hydraulic conductivities must be positive";
    }
    
    if (porosity < 0.0 || porosity > 1.0) {
        return "Porosity must be between 0 and 1";
    }
    
    if (Ss <= 0.0) {
        return "Specific storage must be positive";
    }
    
    if (saturatedContent < 0.0 || saturatedContent > 1.0) {
        return "Saturated water content must be between 0 and 1";
    }
    
    if (residualContent < 0.0 || residualContent > 1.0) {
        return "Residual water content must be between 0 and 1";
    }
    
    if (saturatedContent <= residualContent) {
        return "Saturated content must be greater than residual content";
    }
    
    if (bulkDensity <= 0.0) {
        return "Bulk density must be positive";
    }
    
    return "Valid";
}

double MaterialDefinition::getProperty(const std::string& propertyName) const {
    if (propertyName == "Kx") return Kx;
    if (propertyName == "Ky") return Ky;
    if (propertyName == "Kz") return Kz;
    if (propertyName == "porosity") return porosity;
    if (propertyName == "Ss") return Ss;
    if (propertyName == "alphaX") return alphaX;
    if (propertyName == "betaX") return betaX;
    if (propertyName == "alphaY") return alphaY;
    if (propertyName == "betaY") return betaY;
    if (propertyName == "alphaZ") return alphaZ;
    if (propertyName == "betaZ") return betaZ;
    if (propertyName == "alphaM") return alphaM;
    if (propertyName == "betaM") return betaM;
    if (propertyName == "saturatedContent") return saturatedContent;
    if (propertyName == "residualContent") return residualContent;
    if (propertyName == "longitudinalDispersivity") return longitudinalDispersivity;
    if (propertyName == "transverseDispersivity") return transverseDispersivity;
    if (propertyName == "molecularDiffusion") return molecularDiffusion;
    if (propertyName == "bulkDensity") return bulkDensity;
    
    throw std::invalid_argument("Unknown property name: " + propertyName);
}

void MaterialDefinition::setProperty(const std::string& propertyName, double value) {
    if (propertyName == "Kx") { Kx = value; return; }
    if (propertyName == "Ky") { Ky = value; return; }
    if (propertyName == "Kz") { Kz = value; return; }
    if (propertyName == "porosity") { porosity = value; return; }
    if (propertyName == "Ss") { Ss = value; return; }
    if (propertyName == "alphaX") { alphaX = value; return; }
    if (propertyName == "betaX") { betaX = value; return; }
    if (propertyName == "alphaY") { alphaY = value; return; }
    if (propertyName == "betaY") { betaY = value; return; }
    if (propertyName == "alphaZ") { alphaZ = value; return; }
    if (propertyName == "betaZ") { betaZ = value; return; }
    if (propertyName == "alphaM") { alphaM = value; return; }
    if (propertyName == "betaM") { betaM = value; return; }
    if (propertyName == "saturatedContent") { saturatedContent = value; return; }
    if (propertyName == "residualContent") { residualContent = value; return; }
    if (propertyName == "longitudinalDispersivity") { longitudinalDispersivity = value; return; }
    if (propertyName == "transverseDispersivity") { transverseDispersivity = value; return; }
    if (propertyName == "molecularDiffusion") { molecularDiffusion = value; return; }
    if (propertyName == "bulkDensity") { bulkDensity = value; return; }
    
    throw std::invalid_argument("Unknown property name: " + propertyName);
}

std::map<std::string, std::string> MaterialDefinition::getPropertyDescriptions() {
    return {
        {"Kx", "First Principal Conductivity (m/day)"},
        {"Ky", "Second Principal Conductivity (m/day)"},
        {"Kz", "Third Principal Conductivity (m/day)"},
        {"porosity", "Effective Porosity"},
        {"Ss", "Specific Storage (1/m)"},
        {"alphaX", "Alpha(x) in the K-equation"},
        {"betaX", "Beta(x) in the K-equation"},
        {"alphaY", "Alpha(y) in the K-equation"},
        {"betaY", "Beta(y) in the K-equation"},
        {"alphaZ", "Alpha(z) in the K-equation"},
        {"betaZ", "Beta(z) in the K-equation"},
        {"alphaM", "Alpha in the theta-equation"},
        {"betaM", "Beta in the theta-equation"},
        {"saturatedContent", "Saturated Water Content"},
        {"residualContent", "Residual Water Content"},
        {"longitudinalDispersivity", "Longitudinal Dispersivity (m)"},
        {"transverseDispersivity", "Transverse Dispersivity (m)"},
        {"molecularDiffusion", "Apparent Molecular Diffusion (m^2/day)"},
        {"bulkDensity", "Bulk Density (g/cm^3)"}
    };
}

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

// ========== Helper Functions ==========

std::string constitutiveModelToString(ConstitutiveModel model) {
    switch (model) {
        case ConstitutiveModel::VanGenuchten: return "Van Genuchten";
        case ConstitutiveModel::Exponential: return "Exponential";
        case ConstitutiveModel::GardnerRusso: return "Gardner-Russo";
        case ConstitutiveModel::UserSpecified: return "User Specified";
        default: return "Unknown";
    }
}

ConstitutiveModel constitutiveModelFromString(const std::string& str) {
    if (str == "Van Genuchten") return ConstitutiveModel::VanGenuchten;
    if (str == "Exponential") return ConstitutiveModel::Exponential;
    if (str == "Gardner-Russo") return ConstitutiveModel::GardnerRusso;
    if (str == "User Specified") return ConstitutiveModel::UserSpecified;
    return ConstitutiveModel::Exponential;  // Default
}

} // namespace Model
