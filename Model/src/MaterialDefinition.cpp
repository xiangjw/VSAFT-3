#include "MaterialDefinition.h"
#include <sstream>

namespace Model {

MaterialDefinition::MaterialDefinition() = default;

MaterialDefinition::~MaterialDefinition() = default;

MaterialDefinition::MaterialDefinition(const MaterialDefinition&) = default;

MaterialDefinition& MaterialDefinition::operator=(const MaterialDefinition&) = default;

MaterialDefinition::MaterialDefinition(MaterialDefinition&&) noexcept = default;

MaterialDefinition& MaterialDefinition::operator=(MaterialDefinition&&) noexcept = default;

bool MaterialDefinition::isValid() const {
    // Hydraulic conductivity must be positive
    if (Kx <= 0 || Ky <= 0 || Kz <= 0) return false;
    
    // Porosity must be between 0 and 1
    if (porosity <= 0 || porosity > 1.0) return false;
    
    // Specific storage must be positive
    if (Ss <= 0) return false;
    
    // Water content checks
    if (saturatedContent <= residualContent) return false;
    if (residualContent < 0 || saturatedContent > 1.0) return false;
    
    // Dispersivity must be non-negative
    if (longitudinalDispersivity < 0 || transverseDispersivity < 0) return false;
    
    // Bulk density must be positive
    if (bulkDensity <= 0) return false;
    
    return true;
}

std::string MaterialDefinition::validationMessage() const {
    if (Kx <= 0 || Ky <= 0 || Kz <= 0) {
        return "Hydraulic conductivity must be positive";
    }
    if (porosity <= 0 || porosity > 1.0) {
        return "Porosity must be between 0 and 1";
    }
    if (Ss <= 0) {
        return "Specific storage must be positive";
    }
    if (saturatedContent <= residualContent) {
        return "Saturated water content must be greater than residual content";
    }
    if (residualContent < 0 || saturatedContent > 1.0) {
        return "Water content values must be between 0 and 1";
    }
    if (longitudinalDispersivity < 0 || transverseDispersivity < 0) {
        return "Dispersivity values must be non-negative";
    }
    if (bulkDensity <= 0) {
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
    return 0.0;
}

void MaterialDefinition::setProperty(const std::string& propertyName, double value) {
    if (propertyName == "Kx") Kx = value;
    else if (propertyName == "Ky") Ky = value;
    else if (propertyName == "Kz") Kz = value;
    else if (propertyName == "porosity") porosity = value;
    else if (propertyName == "Ss") Ss = value;
    else if (propertyName == "alphaX") alphaX = value;
    else if (propertyName == "betaX") betaX = value;
    else if (propertyName == "alphaY") alphaY = value;
    else if (propertyName == "betaY") betaY = value;
    else if (propertyName == "alphaZ") alphaZ = value;
    else if (propertyName == "betaZ") betaZ = value;
    else if (propertyName == "alphaM") alphaM = value;
    else if (propertyName == "betaM") betaM = value;
    else if (propertyName == "saturatedContent") saturatedContent = value;
    else if (propertyName == "residualContent") residualContent = value;
    else if (propertyName == "longitudinalDispersivity") longitudinalDispersivity = value;
    else if (propertyName == "transverseDispersivity") transverseDispersivity = value;
    else if (propertyName == "molecularDiffusion") molecularDiffusion = value;
    else if (propertyName == "bulkDensity") bulkDensity = value;
}

std::map<std::string, std::string> MaterialDefinition::getPropertyDescriptions() {
    return {
        {"Kx", "Hydraulic Conductivity X (m/day)"},
        {"Ky", "Hydraulic Conductivity Y (m/day)"},
        {"Kz", "Hydraulic Conductivity Z (m/day)"},
        {"porosity", "Effective Porosity"},
        {"Ss", "Specific Storage (1/m)"},
        {"alphaX", "Alpha(x) in K-equation"},
        {"betaX", "Beta(x) in K-equation"},
        {"alphaY", "Alpha(y) in K-equation"},
        {"betaY", "Beta(y) in K-equation"},
        {"alphaZ", "Alpha(z) in K-equation"},
        {"betaZ", "Beta(z) in K-equation"},
        {"alphaM", "Alpha in theta-equation"},
        {"betaM", "Beta in theta-equation"},
        {"saturatedContent", "Saturated Water Content"},
        {"residualContent", "Residual Water Content"},
        {"longitudinalDispersivity", "Longitudinal Dispersivity (m)"},
        {"transverseDispersivity", "Transverse Dispersivity (m)"},
        {"molecularDiffusion", "Molecular Diffusion (m²/day)"},
        {"bulkDensity", "Bulk Density (g/cm³)"}
    };
}

// Helper functions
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
    return ConstitutiveModel::Exponential; // default
}

} // namespace Model