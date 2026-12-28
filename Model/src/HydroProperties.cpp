#include "HydroProperties.h"
#include <array>
#include <stdexcept>

#ifdef USE_FFTW
#include "Random3D.h"
#endif
#include <random>
#include <algorithm>

namespace Model {


namespace {
// The one catalogue: a row per HydroProperty, in enum order. Names are the saved-file keys, so do not rename them.
struct Row {
  const char* key;
  const char* display;
  const char* abbreviation;
  double defaultValue;
  // Editing range shared by both dialogs and HardDataPoint validation: the Material dialog's former
  // limits, the wider of the two dialogs'. A UI limit only; solver/src code/check_input.for has no
  // matching range check. tst_hard_data checks min <= default <= max for every entry
  // (catalogueEntriesAreWellFormed) and that a Kx above maxValue is invalid
  // (newEntryMustLieWithinTheTableRange); no test pins the limit values themselves.
  double minValue;
  double maxValue;
  int decimals;
  bool transport;  // only meaningful when the simulation has solute transport
  bool estimated;  // typically estimated in inverse problems
};
constexpr Row kCatalogue[HYDRO_PROPERTY_COUNT] = {
    {"Kx", "Hydraulic Conductivity X", "Kx", 1e-5, 1e-15, 1e10, 10, false, true},
    {"Ky", "Hydraulic Conductivity Y", "Ky", 1e-5, 1e-15, 1e10, 10, false, true},
    {"Kz", "Hydraulic Conductivity Z", "Kz", 1e-6, 1e-15, 1e10, 10, false, true},
    {"Porosity", "Porosity", "n", 0.3, 0.0, 1.0, 4, false, true},
    {"Ss", "Specific Storage", "Ss", 1e-5, 1e-15, 1.0, 10, false, true},
    {"AlphaX", "Alpha X (Relative K)", "αX", 1.0, 0.0, 1000.0, 4, false, false},
    {"BetaX", "Beta X (Relative K)", "βX", 1.0, 0.0, 1000.0, 4, false, false},
    {"AlphaY", "Alpha Y (Relative K)", "αY", 1.0, 0.0, 1000.0, 4, false, false},
    {"BetaY", "Beta Y (Relative K)", "βY", 1.0, 0.0, 1000.0, 4, false, false},
    {"AlphaZ", "Alpha Z (Relative K)", "αZ", 1.0, 0.0, 1000.0, 4, false, false},
    {"BetaZ", "Beta Z (Relative K)", "βZ", 1.0, 0.0, 1000.0, 4, false, false},
    {"AlphaM", "Alpha (Moisture)", "αM", 1.0, 0.0, 1000.0, 4, false, true},
    {"BetaM", "Beta (Moisture)", "βM", 1.0, 0.0, 1000.0, 4, false, true},
    {"SaturatedContent", "Saturated Water Content", "θs", 0.45, 0.0, 1.0, 4, false, false},
    {"ResidualContent", "Residual Water Content", "θr", 0.05, 0.0, 1.0, 4, false, false},
    {"Longitudinal", "Longitudinal Dispersivity", "αL", 1.0, 0.0, 1000.0, 4, true, false},
    {"Transverse", "Transverse Dispersivity", "αT", 0.1, 0.0, 1000.0, 4, true, false},
    {"Diffusion", "Molecular Diffusion", "D", 1e-9, 0.0, 1.0, 10, true, false},
    {"BulkDensity", "Bulk Density", "ρb", 1650.0, 0.0, 10000.0, 2, true, false},
    {"DistributionCoef", "Distribution Coefficient", "Kd", 0.0, 0.0, 1000.0, 6, true, false}};

const Row& row(const HydroProperty property) {
  const int index = static_cast<int>(property);
  if (index < 0 || index >= HYDRO_PROPERTY_COUNT) throw std::runtime_error("Unknown hydraulic property");
  return kCatalogue[index];
}
}  // namespace

const std::array<HydroProperty, HYDRO_PROPERTY_COUNT>& allHydroProperties() {
  static const auto all = [] {
    std::array<HydroProperty, HYDRO_PROPERTY_COUNT> list{};
    for (int i = 0; i < HYDRO_PROPERTY_COUNT; ++i) list[i] = static_cast<HydroProperty>(i);
    return list;
  }();
  return all;
}

HydroPropertySet::HydroPropertySet() {
  for (const auto property : allHydroProperties()) {
    properties[static_cast<int>(property)] = RandomValue(row(property).defaultValue);
  }
}

std::string hydroPropertyToString(const HydroProperty property) {
  return row(property).key;
}

HydroProperty stringToHydroProperty(const std::string& str) {
  for (const auto property : allHydroProperties()) {
    if (str == row(property).key) return property;
  }
  throw std::runtime_error("Unknown hydraulic property string: " + str);
}


std::string covarianceTypeToString(const CovarianceType type) {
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

std::string constitutiveModelToString(const ConstitutiveModel model) {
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

std::string getHydroPropertyDisplayName(const HydroProperty property) {
  return row(property).display;
}

std::string hydroPropertyAbbreviation(const HydroProperty property) {
  return row(property).abbreviation;
}

HydroPropertyRange hydroPropertyRange(const HydroProperty property) {
  const Row& r = row(property);
  return {r.minValue, r.maxValue, r.decimals};
}

bool isTransportProperty(const HydroProperty property) noexcept {
  const int index = static_cast<int>(property);
  return index >= 0 && index < HYDRO_PROPERTY_COUNT && kCatalogue[index].transport;
}

bool isEstimatedProperty(const HydroProperty property) noexcept {
  const int index = static_cast<int>(property);
  return index >= 0 && index < HYDRO_PROPERTY_COUNT && kCatalogue[index].estimated;
}

std::vector<double> generateRandomField3D(int nx, int ny, int nz, const double dx, const double dy, const double dz,
                                          const RandomValue& params) {
  int totalCells = nx * ny * nz;

  // Validate input
  if (nx <= 0 || ny <= 0 || nz <= 0) {
    throw std::runtime_error("Grid dimensions must be positive");
  }

  if (dx <= 0.0 || dy <= 0.0 || dz <= 0.0) {
    throw std::runtime_error("Grid spacing must be positive");
  }

#ifdef USE_FFTW
  // Use the largest dimension and round up to power of 2
  int n_size = std::max({nx, ny, nz});
  int power = 1;
  while (power < n_size) {
    power *= 2;
  }
  n_size = power;

  // Create Random3D generator
  // Assuming constructor: Random3D(gridSize, correlationScales..., gridSpacing..., variance)
  Random3D generator(n_size,
                     params.correlationScaleX,
                     params.correlationScaleY,
                     params.correlationScaleZ,
                     dx, dy, dz,
                     params.variance);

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