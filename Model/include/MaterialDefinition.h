#pragma once

#include "ModelExport.h"
#include "HydroProperties.h"
#include <string>
#include <map>
#include <vector>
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

  /**
   * @brief Get list of properties that need random field generation
   */
  std::vector<HydroProperty> getRandomProperties() const {
    std::vector<HydroProperty> randomProps;
    for (const auto& [prop, value] : properties_) {
      if (value.needsRandomField()) {
        randomProps.push_back(prop);
      }
    }
    return randomProps;
  }

  /**
   * @brief Check if a specific property is configured as random
   */
  bool isPropertyRandom(const HydroProperty prop) const {
    auto it = properties_.find(prop);
    return it != properties_.end() && it->second.needsRandomField();
  }

  // Copy and move semantics
  MaterialDefinition(const MaterialDefinition&) = default;
  MaterialDefinition& operator=(const MaterialDefinition&) = default;
  MaterialDefinition(MaterialDefinition&&) noexcept = default;
  MaterialDefinition& operator=(MaterialDefinition&&) noexcept = default;

  // ========== Basic Properties ==========
  int id() const { return id_; }
  void setId(const int id) { id_ = id; }

  std::string name() const { return name_; }
  void setName(const std::string& name) { name_ = name; }

  // Color stored as RGB array (0-255)
  QColor color() const { return color_; }
  void setColor(const QColor& color) { color_ = color; }

  bool isHomogeneous() const { return isHomogeneous_; }
  void setHomogeneous(const bool homogeneous) { isHomogeneous_ = homogeneous; }

  ConstitutiveModel constitutiveModel() const { return constitutiveModel_; }
  void setConstitutiveModel(const ConstitutiveModel model) { constitutiveModel_ = model; }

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
  void setKx(const double kx) { setProperty(HydroProperty::Kx, kx); }
  void setKy(const double ky) { setProperty(HydroProperty::Ky, ky); }
  void setKz(const double kz) { setProperty(HydroProperty::Kz, kz); }

  // Porosity (dimensionless, 0-1)
  double porosity() const { return getPropertyValue(HydroProperty::Porosity); }
  void setPorosity(const double porosity) { setProperty(HydroProperty::Porosity, porosity); }

  // Specific storage (1/m)
  double specificStorage() const { return getPropertyValue(HydroProperty::Ss); }
  void setSpecificStorage(const double ss) { setProperty(HydroProperty::Ss, ss); }

  // ========== Validation ==========
  bool isValid() const;
  std::string validationMessage() const;

  // ========== Serialization ==========
  void serialize(std::ostream& out) const;
  bool deserialize(std::istream& in);

private:
  int id_{0};
  std::string name_{"Material"};
  QColor color_{QColor(Qt::gray)}; // Default gray
  bool isHomogeneous_{true};
  ConstitutiveModel constitutiveModel_{ConstitutiveModel::VanGenuchten};

  // Property storage
  std::map<HydroProperty, RandomValue> properties_;
  std::map<HydroProperty, bool> estimationFlags_; // New: separate estimation flags

  // Initialize default properties
  void initializeDefaultProperties();
};

} // namespace Model