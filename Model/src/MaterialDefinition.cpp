#include "MaterialDefinition.h"
#include <stdexcept>
#include <sstream>

namespace Model {

MaterialDefinition::MaterialDefinition() {
    initializeDefaultProperties();
}

MaterialDefinition::MaterialDefinition(int id, const std::string& name)
    : id_(id), name_(name) {
    initializeDefaultProperties();
}

void MaterialDefinition::initializeDefaultProperties() {
    // ========== Saturated Flow Properties ==========
    properties_[HydroProperty::Kx] = RandomValue(1e-5);      // 1e-5 m/s
    properties_[HydroProperty::Ky] = RandomValue(1e-5);      // 1e-5 m/s
    properties_[HydroProperty::Kz] = RandomValue(1e-6);      // 1e-6 m/s (lower vertical K)
    properties_[HydroProperty::Porosity] = RandomValue(0.3); // 30%
    properties_[HydroProperty::Ss] = RandomValue(1e-5);      // 1e-5 1/m (FIXED: was SpecificStorage)
    
    // ========== Relative Conductivity Parameters ==========
    properties_[HydroProperty::AlphaX] = RandomValue(1.0);   // 1.0 1/m
    properties_[HydroProperty::BetaX] = RandomValue(1.0);    // 1.0 1/m
    properties_[HydroProperty::AlphaY] = RandomValue(1.0);   // 1.0 1/m
    properties_[HydroProperty::BetaY] = RandomValue(1.0);    // 1.0 1/m
    properties_[HydroProperty::AlphaZ] = RandomValue(1.0);   // 1.0 1/m
    properties_[HydroProperty::BetaZ] = RandomValue(1.0);    // 1.0 1/m
    
    // ========== Moisture Release Curve Parameters ==========
    properties_[HydroProperty::AlphaM] = RandomValue(1.0);             // 1.0 1/m (Van Genuchten alpha)
    properties_[HydroProperty::BetaM] = RandomValue(1.0);              // 1.0 1/m (Van Genuchten n)
    properties_[HydroProperty::SaturatedContent] = RandomValue(0.45);  // 45% (saturated water content)
    properties_[HydroProperty::ResidualContent] = RandomValue(0.05);   // 5% (residual water content)
    
    // ========== Transport Parameters ==========
    properties_[HydroProperty::Longitudinal] = RandomValue(1.0);       // 1.0 m (longitudinal dispersivity)
    properties_[HydroProperty::Transverse] = RandomValue(0.1);         // 0.1 m (transverse dispersivity)
    properties_[HydroProperty::Diffusion] = RandomValue(1e-9);         // 1e-9 m²/s (molecular diffusion)
    properties_[HydroProperty::BulkDensity] = RandomValue(1650.0);     // 1650 kg/m³ (bulk density)
    properties_[HydroProperty::DistributionCoef] = RandomValue(0.0);   // 0.0 m³/kg (distribution coefficient)
}

double MaterialDefinition::getPropertyValue(HydroProperty property) const {
    auto it = properties_.find(property);
    if (it != properties_.end()) {
        return it->second.mean;
    }
    return 0.0;
}

const RandomValue& MaterialDefinition::getProperty(HydroProperty property) const {
    auto it = properties_.find(property);
    if (it != properties_.end()) {
        return it->second;
    }
    
    // Return a default RandomValue
    static RandomValue defaultValue;
    return defaultValue;
}

void MaterialDefinition::setProperty(HydroProperty property, double value) {
    properties_[property] = RandomValue(value);
}

void MaterialDefinition::setProperty(HydroProperty property, const RandomValue& value) {
    properties_[property] = value;
}

bool MaterialDefinition::isValid() const {
    // Check basic properties
    if (name_.empty()) return false;
    
    // Check that critical hydraulic properties are positive
    if (getPropertyValue(HydroProperty::Kx) <= 0.0) return false;
    if (getPropertyValue(HydroProperty::Ky) <= 0.0) return false;
    if (getPropertyValue(HydroProperty::Kz) <= 0.0) return false;
    
    // Check porosity range (0, 1)
    double porosity = getPropertyValue(HydroProperty::Porosity);
    if (porosity <= 0.0 || porosity >= 1.0) return false;
    
    // Check specific storage is positive
    if (getPropertyValue(HydroProperty::Ss) <= 0.0) return false;
    
    return true;
}

std::string MaterialDefinition::validationMessage() const {
    if (name_.empty()) {
        return "Material name cannot be empty";
    }
    
    if (getPropertyValue(HydroProperty::Kx) <= 0.0) {
        return "Hydraulic conductivity Kx must be positive";
    }
    if (getPropertyValue(HydroProperty::Ky) <= 0.0) {
        return "Hydraulic conductivity Ky must be positive";
    }
    if (getPropertyValue(HydroProperty::Kz) <= 0.0) {
        return "Hydraulic conductivity Kz must be positive";
    }
    
    double porosity = getPropertyValue(HydroProperty::Porosity);
    if (porosity <= 0.0 || porosity >= 1.0) {
        return "Porosity must be between 0 and 1";
    }
    
    if (getPropertyValue(HydroProperty::Ss) <= 0.0) {
        return "Specific storage must be positive";
    }
    
    return "Valid";
}

void MaterialDefinition::serialize(std::ostream& out) const {
    out << id_ << " " << name_ << " ";
    out << color_.red() << " " 
        << color_.green() << " " 
        << color_.blue() << " ";
    out << (isHomogeneous_ ? 1 : 0) << " ";
    out << static_cast<int>(constitutiveModel_) << "\n";
    
    // Write properties
    for (const auto& [property, value] : properties_) {
        out << static_cast<int>(property) << " ";
        out << (value.isRandom ? 1 : 0) << " ";
        out << value.mean << " " << value.variance << " ";
        
        if (value.isRandom) {
            out << value.seed << " " << static_cast<int>(value.covarianceType) << " ";
            out << value.correlationScaleX << " " 
                << value.correlationScaleY << " " 
                << value.correlationScaleZ;
        }
        out << "\n";
    }
}

bool MaterialDefinition::deserialize(std::istream& in) {
    int r, g, b, homogeneous, constModel;
    in >> id_ >> name_ >> r >> g >> b >> homogeneous >> constModel;
    
    if (in.fail()) return false;
    
    // Set RGB color values
    color_.setRed(static_cast<int>(r));
    color_.setGreen(static_cast<int>(g));
    color_.setBlue(static_cast<int>(b));
    
    isHomogeneous_ = (homogeneous != 0);
    constitutiveModel_ = static_cast<ConstitutiveModel>(constModel);
    
    // Read properties until next material or EOF
    properties_.clear();
    std::string line;
    while (std::getline(in, line) && !line.empty()) {
        std::istringstream lineStream(line);
        int propInt, isRandom;
        double mean, variance;
        
        lineStream >> propInt >> isRandom >> mean >> variance;
        if (lineStream.fail()) continue;
        
        HydroProperty prop = static_cast<HydroProperty>(propInt);
        RandomValue rv(mean);
        rv.isRandom = (isRandom != 0);
        rv.variance = variance;
        
        if (rv.isRandom) {
            int covType;
            lineStream >> rv.seed >> covType 
                       >> rv.correlationScaleX 
                       >> rv.correlationScaleY 
                       >> rv.correlationScaleZ;
            
            if (lineStream.fail()) continue;
            rv.covarianceType = static_cast<CovarianceType>(covType);
        }
        
        properties_[prop] = rv;
    }
    
    return true;
}

bool MaterialDefinition::isPropertyEstimated(HydroProperty property) const {
  auto it = estimationFlags_.find(property);
  return it != estimationFlags_.end() ? it->second : false;
}

void MaterialDefinition::setPropertyEstimation(HydroProperty property, bool estimate) {
  estimationFlags_[property] = estimate;
}

std::vector<HydroProperty> MaterialDefinition::getEstimatedProperties() const {
  std::vector<HydroProperty> result;
  for (const auto& [property, estimate] : estimationFlags_) {
    if (estimate) {
      result.push_back(property);
    }
  }
  return result;
}
} // namespace Model