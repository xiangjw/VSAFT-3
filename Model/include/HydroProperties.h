#pragma once

#include "ModelExport.h"
#include <string>

namespace Model {

/**
 * @brief Hydraulic property types
 */
enum class HydroProperty {
    // General properties (0-4)
    Kx = 0,              // Hydraulic conductivity X (m/s)
    Ky,                  // Hydraulic conductivity Y (m/s)
    Kz,                  // Hydraulic conductivity Z (m/s)
    Porosity,            // Porosity (dimensionless)
    SpecificStorage,     // Specific storage (1/m)
    
    // Unsaturated properties (5-9)
    AlphaX,              // Van Genuchten alpha X (1/m)
    AlphaY,              // Van Genuchten alpha Y (1/m)
    AlphaZ,              // Van Genuchten alpha Z (1/m)
    N,                   // Van Genuchten n (dimensionless)
    ResidualContent,     // Residual water content (dimensionless)
    
    // Solute transport properties (10-14)
    Longitudinal,        // Longitudinal dispersivity (m)
    Transverse,          // Transverse dispersivity (m)
    Diffusion,           // Molecular diffusion coefficient (m²/s)
    BulkDensity,         // Bulk density (kg/m³)
    DistributionCoef     // Distribution coefficient (m³/kg)
};

/**
 * @brief Covariance type for random field generation
 */
enum class CovarianceType {
    Exponential = 0,
    Gaussian,
    Spherical,
    Linear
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
 * Used for stochastic simulations
 */
struct MODEL_EXPORT RandomValue {
    bool isRandom{false};                           // Use random field?
    double mean{0.0};                               // Mean value
    double variance{0.0};                           // Variance
    unsigned int seed{12345};                       // Random seed
    CovarianceType covarianceType{CovarianceType::Exponential};
    double correlationScaleX{1.0};                  // Correlation length X (m)
    double correlationScaleY{1.0};                  // Correlation length Y (m)
    double correlationScaleZ{1.0};                  // Correlation length Z (m)
    
    // Default constructor
    RandomValue() = default;
    
    // Constructor with mean value only
    explicit RandomValue(double meanValue) 
        : isRandom(false), mean(meanValue) {}
    
    // Constructor with full random field specification
    RandomValue(double meanValue, double varianceValue, unsigned int seedValue,
                CovarianceType covType, double corrX, double corrY, double corrZ)
        : isRandom(true), mean(meanValue), variance(varianceValue),
          seed(seedValue), covarianceType(covType),
          correlationScaleX(corrX), correlationScaleY(corrY), correlationScaleZ(corrZ) {}
};

// Utility functions
MODEL_EXPORT std::string hydroPropertyToString(HydroProperty property);
MODEL_EXPORT HydroProperty stringToHydroProperty(const std::string& str);
MODEL_EXPORT std::string covarianceTypeToString(CovarianceType type);
MODEL_EXPORT std::string constitutiveModelToString(ConstitutiveModel model);

} // namespace Model
