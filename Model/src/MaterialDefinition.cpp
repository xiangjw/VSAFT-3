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
    // General properties - typical values for sandy soil
    properties_[HydroProperty::Kx] = RandomValue(1e-5);              // 1e-5 m/s
    properties_[HydroProperty::Ky] = RandomValue(1e-5);
    properties_[HydroProperty::Kz] = RandomValue(1e-6);              // Lower vertical K
    properties_[HydroProperty::Porosity] = RandomValue(0.3);         // 30%
    properties_[HydroProperty::SpecificStorage] = RandomValue(1e-5); // 1e-5 1/m
    
    // Unsaturated properties - Van Genuchten parameters for sand
    properties_[HydroProperty::AlphaX] = RandomValue(0.01);          // 0.01 1/m
    properties_[HydroProperty::AlphaY] = RandomValue(0.01);
    properties_[HydroProperty::AlphaZ] = RandomValue(0.01);
    properties_[HydroProperty::N] = RandomValue(2.0);                // dimensionless
    properties_[HydroProperty::ResidualContent] = RandomValue(0.05); // 5%
    
    // Solute transport properties
    properties_[HydroProperty::Longitudinal] = RandomValue(1.0);     // 1.0 m
    properties_[HydroProperty::Transverse] = RandomValue(0.1);       // 0.1 m
    properties_[HydroProperty::Diffusion] = RandomValue(1e-9);       // 1e-9 m²/s
    properties_[HydroProperty::BulkDensity] = RandomValue(1.8);      // 1.8 kg/m³
    properties_[HydroProperty::DistributionCoef] = RandomValue(0.0); // 0.0 m³/kg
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
    
    // ✅ FIXED: Read RGB values into color array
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

} // namespace Model