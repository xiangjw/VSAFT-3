#include "MaterialDefinition.h"
#include <stdexcept>

namespace Model {

MaterialDefinition::MaterialDefinition() {
  initializeDefaultProperties();
}

MaterialDefinition::MaterialDefinition(const int id, const std::string& name)
  : id_(id), name_(name) {
  initializeDefaultProperties();
}

void MaterialDefinition::initializeDefaultProperties() {
  // One source of truth for the starting values: the shared property table.
  const HydroPropertySet defaults;
  for (const auto property : allHydroProperties()) properties_[property] = defaults[property];
}

double MaterialDefinition::getPropertyValue(const HydroProperty property) const {
  auto it = properties_.find(property);
  if (it != properties_.end()) {
    return it->second.mean;
  }
  return 0.0;
}

const RandomValue& MaterialDefinition::getProperty(const HydroProperty property) const {
  auto it = properties_.find(property);
  if (it != properties_.end()) {
    return it->second;
  }

  // Return a default RandomValue
  static RandomValue defaultValue;
  return defaultValue;
}

void MaterialDefinition::setProperty(const HydroProperty property, const double value) {
  properties_[property] = RandomValue(value);
}

void MaterialDefinition::setProperty(const HydroProperty property, const RandomValue& value) {
  properties_[property] = value;
}

bool MaterialDefinition::isValid() const {
  // Check basic properties
  if (name_.empty())
    return false;

  // Check that critical hydraulic properties are positive
  if (getPropertyValue(HydroProperty::Kx) <= 0.0)
    return false;
  if (getPropertyValue(HydroProperty::Ky) <= 0.0)
    return false;
  if (getPropertyValue(HydroProperty::Kz) <= 0.0)
    return false;

  // Check porosity range (0, 1)
  double porosity = getPropertyValue(HydroProperty::Porosity);
  if (porosity <= 0.0 || porosity >= 1.0)
    return false;

  // Check specific storage is positive
  if (getPropertyValue(HydroProperty::Ss) <= 0.0)
    return false;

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

bool MaterialDefinition::isPropertyEstimated(const HydroProperty property) const {
  auto it = estimationFlags_.find(property);
  return it != estimationFlags_.end() ? it->second : false;
}

void MaterialDefinition::setPropertyEstimation(const HydroProperty property, const bool estimate) {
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