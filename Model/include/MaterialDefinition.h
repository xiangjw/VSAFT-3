#pragma once

#include "ModelExport.h"
#include "HydroProperties.h"
#include <string>
#include <map>
#include <array>
#include <QColor>

namespace Model {

/**
 * @brief Material definition with hydraulic properties
 * 
 * Represents a single material zone with:
 * - Basic identification (id, name, color)
 * - Homogeneity flag
 * - Constitutive model selection
 * - Hydraulic properties (can be deterministic or random)
 * 
 * Corresponds to "Zone" in old VSAFT3 code
 */
class MODEL_EXPORT MaterialDefinition {
public:
    MaterialDefinition();
    explicit MaterialDefinition(int id, const std::string& name);
    ~MaterialDefinition() = default;
    
    // Copy and move semantics
    MaterialDefinition(const MaterialDefinition&) = default;
    MaterialDefinition& operator=(const MaterialDefinition&) = default;
    MaterialDefinition(MaterialDefinition&&) noexcept = default;
    MaterialDefinition& operator=(MaterialDefinition&&) noexcept = default;
    
    // ========== Basic Properties ==========
    int id() const { return id_; }
    void setId(int id) { id_ = id; }
    
    std::string name() const { return name_; }
    void setName(const std::string& name) { name_ = name; }
    
    // Color stored as RGB array (0-255)
    QColor color() const { return color_; }
    //void setColor(QColor color) { color_ = color; }
    void setColor(const QColor& color) { color_ = color; }
    
    bool isHomogeneous() const { return isHomogeneous_; }
    void setHomogeneous(bool homogeneous) { isHomogeneous_ = homogeneous; }
    
    ConstitutiveModel constitutiveModel() const { return constitutiveModel_; }
    void setConstitutiveModel(ConstitutiveModel model) { constitutiveModel_ = model; }
    
    // ========== Property Access ==========
    
    // Get property value (returns mean value)
    double getPropertyValue(HydroProperty property) const;
    
    // Get full random value specification
    const RandomValue& getProperty(HydroProperty property) const;
    
    // Set property (deterministic value)
    void setProperty(HydroProperty property, double value);
    
    // Set property (full random field specification)
    void setProperty(HydroProperty property, const RandomValue& value);
    
    // Get all properties
    const std::map<HydroProperty, RandomValue>& properties() const { return properties_; }
    void setProperties(const std::map<HydroProperty, RandomValue>& props) { properties_ = props; }

    // ========== Parameter Estimation (Inverse Modeling) ==========

    // Check if property should be estimated
    bool isPropertyEstimated(HydroProperty property) const;

    // Set whether property should be estimated
    void setPropertyEstimation(HydroProperty property, bool estimate);

    // Get all properties marked for estimation
    std::vector<HydroProperty> getEstimatedProperties() const;

    // Get estimation flags for all properties
    const std::map<HydroProperty, bool>& getEstimationFlags() const { return estimationFlags_; }

    void setEstimationFlags(const std::map<HydroProperty, bool>& flags) { estimationFlags_ = flags; }
    // ========== Quick Access to Common Properties ==========
    
    // Hydraulic conductivity (m/s)
    double Kx() const { return getPropertyValue(HydroProperty::Kx); }
    double Ky() const { return getPropertyValue(HydroProperty::Ky); }
    double Kz() const { return getPropertyValue(HydroProperty::Kz); }
    void setKx(double kx) { setProperty(HydroProperty::Kx, kx); }
    void setKy(double ky) { setProperty(HydroProperty::Ky, ky); }
    void setKz(double kz) { setProperty(HydroProperty::Kz, kz); }
    
    // Porosity (dimensionless, 0-1)
    double porosity() const { return getPropertyValue(HydroProperty::Porosity); }
    void setPorosity(double porosity) { setProperty(HydroProperty::Porosity, porosity); }
    
    // Specific storage (1/m)
    double specificStorage() const { return getPropertyValue(HydroProperty::Ss); }
    void setSpecificStorage(double ss) { setProperty(HydroProperty::Ss, ss); }
    
    // ========== Validation ==========
    bool isValid() const;
    std::string validationMessage() const;
    
    // ========== Serialization ==========
    void serialize(std::ostream& out) const;
    bool deserialize(std::istream& in);
    
private:
    int id_{0};
    std::string name_{"Material"};
    QColor color_{QColor(Qt::gray)};  // Default gray
    bool isHomogeneous_{true};
    ConstitutiveModel constitutiveModel_{ConstitutiveModel::VanGenuchten};
    
    // Property storage
    std::map<HydroProperty, RandomValue> properties_;
    std::map<HydroProperty, bool> estimationFlags_;  // New: separate estimation flags
    // Initialize default properties
    void initializeDefaultProperties();
    
    // Relative Conductivity Parameters
    double alphaX_{1.0};
    double betaX_{1.0};
    double alphaY_{1.0};
    double betaY_{1.0};
    double alphaZ_{1.0};
    double betaZ_{1.0};
    
    // Moisture Release Curve Parameters
    double alphaM_{1.0};
    double betaM_{1.0};
    double saturatedContent_{0.45};
    double residualContent_{0.05};
    
    // Transport Parameters
    double longitudinalDispersivity_{1.0};
    double transverseDispersivity_{0.1};
    double molecularDiffusion_{1.0e-9};
    double bulkDensity_{1650.0};
    double distributionCoef_{0.0};
};

} // namespace Model