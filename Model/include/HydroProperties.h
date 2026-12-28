#pragma once

#include "ModelExport.h"
#include <array>
#include <string>
#include <vector>
#include <optional>
#include <stdexcept>

namespace Model {

/**
 * @brief Hydraulic property types
 */
enum class HydroProperty {
  // Saturated flow properties (0-4)
  Kx = 0, // Hydraulic conductivity X (m/s)
  Ky, // Hydraulic conductivity Y (m/s)
  Kz, // Hydraulic conductivity Z (m/s)
  Porosity, // Porosity (dimensionless)
  Ss, // Specific storage (1/m)

  // Relative conductivity parameters (5-10)
  AlphaX, // Van Genuchten alpha X (1/m)
  BetaX, // Van Genuchten beta X (1/m)
  AlphaY, // Van Genuchten alpha Y (1/m)
  BetaY, // Van Genuchten beta Y (1/m)
  AlphaZ, // Van Genuchten alpha Z (1/m)
  BetaZ, // Van Genuchten beta Z (1/m)

  // Moisture release curve parameters (11-14)
  AlphaM, // Van Genuchten alpha for moisture (1/m)
  BetaM, // Van Genuchten beta for moisture (1/m)
  SaturatedContent, // Saturated water content (dimensionless)
  ResidualContent, // Residual water content (dimensionless)

  // Transport parameters (15-19)
  Longitudinal, // Longitudinal dispersivity (m)
  Transverse, // Transverse dispersivity (m)
  Diffusion, // Molecular diffusion coefficient (m≤/s)
  BulkDensity, // Bulk density (kg/m≥)
  DistributionCoef // Distribution coefficient (m≥/kg)
};

// Total number of hydraulic properties
constexpr int HYDRO_PROPERTY_COUNT = 20;

/**
 * @brief Covariance type for random field generation
 */
enum class CovarianceType {
  Exponential = 0,
  Gaussian,
  Spherical,
};

/**
 * @brief Constitutive model for unsaturated flow
 */
enum class ConstitutiveModel {
  VanGenuchten = 0,
  BrooksCorey,
  Gardner
};

/**
 * @brief Random field value with statistical properties
 * Used for stochastic simulations and parameter specification
 */
struct MODEL_EXPORT RandomValue {
  bool isRandom{false}; // Use random field?
  double mean{0.0}; // Mean value
  double variance{0.0}; // Variance
  unsigned int seed{12345}; // Random seed
  CovarianceType covarianceType{CovarianceType::Exponential};
  double correlationScaleX{1.0}; // Correlation length X (m)
  double correlationScaleY{1.0}; // Correlation length Y (m)
  double correlationScaleZ{1.0}; // Correlation length Z (m)
  std::optional<HydroProperty> property; // Associated property (for random field generation)

  // Default constructor
  RandomValue() = default;

  // Constructor with mean value only
  explicit RandomValue(const double meanValue) noexcept
    : mean(meanValue) {}

  // Constructor with full random field specification (without property)
  RandomValue(const double meanValue, const double varianceValue, const unsigned int seedValue,
              const CovarianceType covType, const double corrX,
              const double corrY, const double corrZ)
    : isRandom(true),
      mean(meanValue),
      variance(varianceValue),
      seed(seedValue),
      covarianceType(covType),
      correlationScaleX(corrX),
      correlationScaleY(corrY),
      correlationScaleZ(corrZ) {
    if (variance < 0.0) {
      throw std::invalid_argument("Variance cannot be negative");
    }
    if (corrX <= 0.0 || corrY <= 0.0 || corrZ <= 0.0) {
      throw std::invalid_argument("Correlation scales must be positive");
    }
  }

  // Constructor with property specification (for random field generation)
  RandomValue(const double meanValue, const double varianceValue, const unsigned int seedValue,
              const CovarianceType covType, const double corrX,
              const double corrY, const double corrZ, HydroProperty prop)
    : isRandom(true),
      mean(meanValue),
      variance(varianceValue),
      seed(seedValue),
      covarianceType(covType),
      correlationScaleX(corrX),
      correlationScaleY(corrY),
      correlationScaleZ(corrZ),
      property(prop) {
    if (variance < 0.0) {
      throw std::invalid_argument("Variance cannot be negative");
    }
    if (corrX <= 0.0 || corrY <= 0.0 || corrZ <= 0.0) {
      throw std::invalid_argument("Correlation scales must be positive");
    }
  }

  // Get effective value (mean for homogeneous or when estimated in inverse)
  double getValue() const noexcept { return mean; }

  // Check if needs random field generation
  bool needsRandomField() const noexcept { return isRandom && variance > 0.0; }

  // Associate with a property (useful when creating from HydroPropertySet)
  void setProperty(HydroProperty prop) { property = prop; }

  // Get associated property
  std::optional<HydroProperty> getProperty() const noexcept { return property; }
};

/**
 * @brief Complete hydraulic properties for a material or cell
 * Contains all 20 hydraulic properties
 */
struct MODEL_EXPORT HydroPropertySet {
  RandomValue properties[HYDRO_PROPERTY_COUNT];

  // Default constructor with typical default values
  HydroPropertySet();

  // Get property by enum
  RandomValue& operator[](HydroProperty prop) {
    int idx = static_cast<int>(prop);
    assert(idx >= 0 && idx < HYDRO_PROPERTY_COUNT && "Invalid property index");
    return properties[idx];
  }

  const RandomValue& operator[](HydroProperty prop) const {
    int idx = static_cast<int>(prop);
    assert(idx >= 0 && idx < HYDRO_PROPERTY_COUNT && "Invalid property index");
    return properties[idx];
  }

  // Get property value (mean) by enum
  double getValue(HydroProperty prop) const {
    return properties[static_cast<int>(prop)].getValue();
  }

  // Set property value (deterministic)
  void setValue(HydroProperty prop, const double value) {
    properties[static_cast<int>(prop)] = RandomValue(value);
  }

  // Set property as random
  void setRandom(HydroProperty prop, const double mean, const double variance,
                 const unsigned int seed, const CovarianceType covType,
                 const double corrX, const double corrY, const double corrZ) {
    properties[static_cast<int>(prop)] = RandomValue(mean, variance, seed,
                                                     covType, corrX, corrY, corrZ, prop);
  }

  // Check if any property needs random field generation
  bool hasRandomProperties() const noexcept {
    for (int i = 0; i < HYDRO_PROPERTY_COUNT; ++i) {
      if (properties[i].needsRandomField()) {
        return true;
      }
    }
    return false;
  }

  // Get list of properties that need random field generation
  std::vector<HydroProperty> getRandomProperties() const {
    std::vector<HydroProperty> randomProps;
    randomProps.reserve(HYDRO_PROPERTY_COUNT); // Avoid reallocations
    for (int i = 0; i < HYDRO_PROPERTY_COUNT; ++i) {
      if (properties[i].needsRandomField()) {
        randomProps.push_back(static_cast<HydroProperty>(i));
      }
    }
    return randomProps;
  }

  // Get RandomValue with property set (for random field generation)
  RandomValue getRandomValueWithProperty(HydroProperty prop) const {
    RandomValue rv = properties[static_cast<int>(prop)];
    rv.setProperty(prop);
    return rv;
  }
};

/**
 * @brief Generate 3D random field using FFT-based method
 * Uses BASE grid dimensions and uniform spacing (ignores refinement)
 * @param nx, ny, nz BASE grid dimensions (ignoring refinement)
 * @param dx, dy, dz Uniform BASE grid spacing in meters (ignoring refinement)
 * @param params Random field parameters (mean, variance, correlation, seed, etc.)
 * @return Vector of random field values (size = nx*ny*nz)
 */
MODEL_EXPORT std::vector<double> generateRandomField3D(int nx, int ny, int nz, double dx, double dy, double dz,
                                                       const RandomValue& params);

// Utility functions
MODEL_EXPORT std::string hydroPropertyToString(HydroProperty property);
MODEL_EXPORT HydroProperty stringToHydroProperty(const std::string& str);
MODEL_EXPORT std::string covarianceTypeToString(CovarianceType type);
MODEL_EXPORT CovarianceType stringToCovarianceType(const std::string& str);
MODEL_EXPORT std::string constitutiveModelToString(ConstitutiveModel model);
MODEL_EXPORT ConstitutiveModel stringToConstitutiveModel(const std::string& str);

/**
 * @brief Get display name for hydraulic property
 */
MODEL_EXPORT std::string getHydroPropertyDisplayName(HydroProperty property);

/**
 * @brief Editing range and displayed decimals for a property, shared by the GUI dialogs and validation
 */
struct MODEL_EXPORT HydroPropertyRange {
  double minValue;
  double maxValue;
  int decimals;
};
MODEL_EXPORT HydroPropertyRange hydroPropertyRange(HydroProperty property);

/**
 * @brief Short label for a property, e.g. "Kx" or "œÅb"-style abbreviations used in tables
 */
MODEL_EXPORT std::string hydroPropertyAbbreviation(HydroProperty property);

/**
 * @brief Every property, in enum order (index = static_cast<int>(property))
 */
MODEL_EXPORT const std::array<HydroProperty, HYDRO_PROPERTY_COUNT>& allHydroProperties();

/**
 * @brief True for the properties used only when the simulation has solute transport
 */
MODEL_EXPORT bool isTransportProperty(HydroProperty property) noexcept;

/**
 * @brief Check if property is typically used for parameter estimation in inverse problems
 */
MODEL_EXPORT bool isEstimatedProperty(HydroProperty property) noexcept;

} // namespace Model