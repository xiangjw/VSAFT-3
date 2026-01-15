#include "HydroProperties.h"
#include <map>
#include <stdexcept>

#ifdef USE_FFTW
#include "Random3D.h"
#endif
#include <numeric>
#include <random>
#include <algorithm>

namespace Model {

// Default constructor with typical default values
HydroPropertySet::HydroPropertySet() {
  // Saturated flow properties
  properties[static_cast<int>(HydroProperty::Kx)] = RandomValue(1e-5);
  properties[static_cast<int>(HydroProperty::Ky)] = RandomValue(1e-5);
  properties[static_cast<int>(HydroProperty::Kz)] = RandomValue(1e-6);
  properties[static_cast<int>(HydroProperty::Porosity)] = RandomValue(0.3);
  properties[static_cast<int>(HydroProperty::Ss)] = RandomValue(1e-4);

  // Relative conductivity parameters
  properties[static_cast<int>(HydroProperty::AlphaX)] = RandomValue(1.0);
  properties[static_cast<int>(HydroProperty::BetaX)] = RandomValue(2.0);
  properties[static_cast<int>(HydroProperty::AlphaY)] = RandomValue(1.0);
  properties[static_cast<int>(HydroProperty::BetaY)] = RandomValue(2.0);
  properties[static_cast<int>(HydroProperty::AlphaZ)] = RandomValue(1.0);
  properties[static_cast<int>(HydroProperty::BetaZ)] = RandomValue(2.0);

  // Moisture release curve parameters
  properties[static_cast<int>(HydroProperty::AlphaM)] = RandomValue(1.0);
  properties[static_cast<int>(HydroProperty::BetaM)] = RandomValue(2.0);
  properties[static_cast<int>(HydroProperty::SaturatedContent)] = RandomValue(0.4);
  properties[static_cast<int>(HydroProperty::ResidualContent)] = RandomValue(0.05);

  // Transport parameters
  properties[static_cast<int>(HydroProperty::Longitudinal)] = RandomValue(1.0);
  properties[static_cast<int>(HydroProperty::Transverse)] = RandomValue(0.1);
  properties[static_cast<int>(HydroProperty::Diffusion)] = RandomValue(1e-9);
  properties[static_cast<int>(HydroProperty::BulkDensity)] = RandomValue(1500.0);
  properties[static_cast<int>(HydroProperty::DistributionCoef)] = RandomValue(0.0);
}

std::string hydroPropertyToString(HydroProperty property) {
  static const std::map<HydroProperty, std::string> propertyNames = {
      {HydroProperty::Kx, "Kx"},
      {HydroProperty::Ky, "Ky"},
      {HydroProperty::Kz, "Kz"},
      {HydroProperty::Porosity, "Porosity"},
      {HydroProperty::Ss, "Ss"},
      {HydroProperty::AlphaX, "AlphaX"},
      {HydroProperty::BetaX, "BetaX"},
      {HydroProperty::AlphaY, "AlphaY"},
      {HydroProperty::BetaY, "BetaY"},
      {HydroProperty::AlphaZ, "AlphaZ"},
      {HydroProperty::BetaZ, "BetaZ"},
      {HydroProperty::AlphaM, "AlphaM"},
      {HydroProperty::BetaM, "BetaM"},
      {HydroProperty::SaturatedContent, "SaturatedContent"},
      {HydroProperty::ResidualContent, "ResidualContent"},
      {HydroProperty::Longitudinal, "Longitudinal"},
      {HydroProperty::Transverse, "Transverse"},
      {HydroProperty::Diffusion, "Diffusion"},
      {HydroProperty::BulkDensity, "BulkDensity"},
      {HydroProperty::DistributionCoef, "DistributionCoef"}};

  auto it = propertyNames.find(property);
  if (it != propertyNames.end()) {
    return it->second;
  }
  throw std::runtime_error("Unknown hydraulic property");
}

HydroProperty stringToHydroProperty(const std::string& str) {
  static const std::map<std::string, HydroProperty> propertyMap = {
      {"Kx", HydroProperty::Kx},
      {"Ky", HydroProperty::Ky},
      {"Kz", HydroProperty::Kz},
      {"Porosity", HydroProperty::Porosity},
      {"Ss", HydroProperty::Ss},
      {"AlphaX", HydroProperty::AlphaX},
      {"BetaX", HydroProperty::BetaX},
      {"AlphaY", HydroProperty::AlphaY},
      {"BetaY", HydroProperty::BetaY},
      {"AlphaZ", HydroProperty::AlphaZ},
      {"BetaZ", HydroProperty::BetaZ},
      {"AlphaM", HydroProperty::AlphaM},
      {"BetaM", HydroProperty::BetaM},
      {"SaturatedContent", HydroProperty::SaturatedContent},
      {"ResidualContent", HydroProperty::ResidualContent},
      {"Longitudinal", HydroProperty::Longitudinal},
      {"Transverse", HydroProperty::Transverse},
      {"Diffusion", HydroProperty::Diffusion},
      {"BulkDensity", HydroProperty::BulkDensity},
      {"DistributionCoef", HydroProperty::DistributionCoef}};

  auto it = propertyMap.find(str);
  if (it != propertyMap.end()) {
    return it->second;
  }
  throw std::runtime_error("Unknown hydraulic property string: " + str);
}

std::string covarianceTypeToString(CovarianceType type) {
  switch (type) {
    case CovarianceType::Exponential:
      return "Exponential";
    case CovarianceType::Gaussian:
      return "Gaussian";
    case CovarianceType::Spherical:
      return "Spherical";
    default:
      throw std::runtime_error("Unknown covariance type");
  }
}

CovarianceType stringToCovarianceType(const std::string& str) {
  if (str == "Exponential")
    return CovarianceType::Exponential;
  if (str == "Gaussian")
    return CovarianceType::Gaussian;
  if (str == "Spherical")
    return CovarianceType::Spherical;
  throw std::runtime_error("Unknown covariance type string: " + str);
}

std::string constitutiveModelToString(ConstitutiveModel model) {
  switch (model) {
    case ConstitutiveModel::VanGenuchten:
      return "VanGenuchten";
    case ConstitutiveModel::BrooksCorey:
      return "BrooksCorey";
    case ConstitutiveModel::Gardner:
      return "Gardner";
    default:
      throw std::runtime_error("Unknown constitutive model");
  }
}

ConstitutiveModel stringToConstitutiveModel(const std::string& str) {
  if (str == "VanGenuchten")
    return ConstitutiveModel::VanGenuchten;
  if (str == "BrooksCorey")
    return ConstitutiveModel::BrooksCorey;
  if (str == "Gardner")
    return ConstitutiveModel::Gardner;
  throw std::runtime_error("Unknown constitutive model string: " + str);
}

std::string getHydroPropertyDisplayName(HydroProperty property) {
  static const std::map<HydroProperty, std::string> displayNames = {
      {HydroProperty::Kx, "Hydraulic Conductivity X"},
      {HydroProperty::Ky, "Hydraulic Conductivity Y"},
      {HydroProperty::Kz, "Hydraulic Conductivity Z"},
      {HydroProperty::Porosity, "Porosity"},
      {HydroProperty::Ss, "Specific Storage"},
      {HydroProperty::AlphaX, "Alpha X (Relative K)"},
      {HydroProperty::BetaX, "Beta X (Relative K)"},
      {HydroProperty::AlphaY, "Alpha Y (Relative K)"},
      {HydroProperty::BetaY, "Beta Y (Relative K)"},
      {HydroProperty::AlphaZ, "Alpha Z (Relative K)"},
      {HydroProperty::BetaZ, "Beta Z (Relative K)"},
      {HydroProperty::AlphaM, "Alpha (Moisture)"},
      {HydroProperty::BetaM, "Beta (Moisture)"},
      {HydroProperty::SaturatedContent, "Saturated Water Content"},
      {HydroProperty::ResidualContent, "Residual Water Content"},
      {HydroProperty::Longitudinal, "Longitudinal Dispersivity"},
      {HydroProperty::Transverse, "Transverse Dispersivity"},
      {HydroProperty::Diffusion, "Molecular Diffusion"},
      {HydroProperty::BulkDensity, "Bulk Density"},
      {HydroProperty::DistributionCoef, "Distribution Coefficient"}};

  auto it = displayNames.find(property);
  if (it != displayNames.end()) {
    return it->second;
  }
  return hydroPropertyToString(property);
}

std::string getHydroPropertyUnit(HydroProperty property) {
  static const std::map<HydroProperty, std::string> units = {{HydroProperty::Kx, "m/s"},
                                                             {HydroProperty::Ky, "m/s"},
                                                             {HydroProperty::Kz, "m/s"},
                                                             {HydroProperty::Porosity, "-"},
                                                             {HydroProperty::Ss, "1/m"},
                                                             {HydroProperty::AlphaX, "1/m"},
                                                             {HydroProperty::BetaX, "1/m"},
                                                             {HydroProperty::AlphaY, "1/m"},
                                                             {HydroProperty::BetaY, "1/m"},
                                                             {HydroProperty::AlphaZ, "1/m"},
                                                             {HydroProperty::BetaZ, "1/m"},
                                                             {HydroProperty::AlphaM, "1/m"},
                                                             {HydroProperty::BetaM, "1/m"},
                                                             {HydroProperty::SaturatedContent, "-"},
                                                             {HydroProperty::ResidualContent, "-"},
                                                             {HydroProperty::Longitudinal, "m"},
                                                             {HydroProperty::Transverse, "m"},
                                                             {HydroProperty::Diffusion, "m²/s"},
                                                             {HydroProperty::BulkDensity, "kg/m³"},
                                                             {HydroProperty::DistributionCoef, "m³/kg"}};

  auto it = units.find(property);
  if (it != units.end()) {
    return it->second;
  }
  return "";
}

bool isEstimatedProperty(HydroProperty property) noexcept {
  // Properties typically estimated in inverse problems
  switch (property) {
    case HydroProperty::Kx:
    case HydroProperty::Ky:
    case HydroProperty::Kz:
    case HydroProperty::Porosity:
    case HydroProperty::Ss:
    case HydroProperty::AlphaM:
    case HydroProperty::BetaM:
      return true;
    default:
      return false;
  }
}

std::vector<double> generateRandomField3D(
    int nx, int ny, int nz,
    const std::vector<double>& dx,
    const std::vector<double>& dy,
    const std::vector<double>& dz,
    const RandomValue& params
) {
    int totalCells = nx * ny * nz;
    
    // Validate input
    if (dx.size() != static_cast<size_t>(nx) ||
        dy.size() != static_cast<size_t>(ny) ||
        dz.size() != static_cast<size_t>(nz)) {
        throw std::runtime_error("Grid dimension mismatch");
    }
    
#ifdef USE_FFTW
    // Calculate average grid spacing
    double avgDx = std::accumulate(dx.begin(), dx.end(), 0.0) / dx.size();
    double avgDy = std::accumulate(dy.begin(), dy.end(), 0.0) / dy.size();
    double avgDz = std::accumulate(dz.begin(), dz.end(), 0.0) / dz.size();
    
    // Use the largest dimension and round up to power of 2
    int n_size = std::max({nx, ny, nz});
    int power = 1;
    while (power < n_size) {
        power *= 2;
    }
    n_size = power;
    
    // Average correlation length
    double correlation_length = (params.correlationScaleX + 
                                  params.correlationScaleY + 
                                  params.correlationScaleZ) / 3.0;
    
    // Create Random3D generator
    Random3D generator(n_size, avgDx, avgDy, avgDz, 
                      correlation_length, params.variance);
    
    // Set correlation model
    switch (params.covarianceType) {
        case CovarianceType::Exponential:
            generator.setCorrelationModel(Random3D::CorrelationModel::Exponential);
            break;
        case CovarianceType::Gaussian:
            generator.setCorrelationModel(Random3D::CorrelationModel::Gaussian);
            break;
        case CovarianceType::Spherical:
            generator.setCorrelationModel(Random3D::CorrelationModel::Spherical);
            break;
        default:
            throw std::runtime_error("Unknown covariance type");
    }
    
    // Generate the random field
    std::vector<double> fullField = generator.generate(params.seed);
    
    // Extract needed portion and add mean
    std::vector<double> result(totalCells);
    for (int k = 0; k < nz; ++k) {
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                int srcIdx = k * n_size * n_size + j * n_size + i;
                int dstIdx = k * nx * ny + j * nx + i;
                result[dstIdx] = fullField[srcIdx] + params.mean;
            }
        }
    }
    
    return result;
    
#else
    // Fallback without FFTW
    std::vector<double> result(totalCells);
    std::mt19937 gen(params.seed);
    std::normal_distribution<double> dist(params.mean, std::sqrt(params.variance));
    
    for (int i = 0; i < totalCells; ++i) {
        result[i] = dist(gen);
    }
    
    return result;
#endif
}

} // namespace Model