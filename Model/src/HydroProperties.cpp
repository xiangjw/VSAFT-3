#include "HydroProperties.h"

namespace Model {

std::string hydroPropertyToString(HydroProperty property) {
  switch (property) {
    // Saturated flow properties (0-4)
    case HydroProperty::Kx:
      return "Kx";
    case HydroProperty::Ky:
      return "Ky";
    case HydroProperty::Kz:
      return "Kz";
    case HydroProperty::Porosity:
      return "n";
    case HydroProperty::Ss:
      return "Ss";

    // Relative conductivity parameters (5-10)
    case HydroProperty::AlphaX:
      return "Alpha X";
    case HydroProperty::BetaX:
      return "Beta X";
    case HydroProperty::AlphaY:
      return "Alpha Y";
    case HydroProperty::BetaY:
      return "Beta Y";
    case HydroProperty::AlphaZ:
      return "Alpha Z";
    case HydroProperty::BetaZ:
      return "Beta Z";

    // Moisture release curve parameters (11-14)
    case HydroProperty::AlphaM:
      return "Alpha M";
    case HydroProperty::BetaM:
      return "Beta M";
    case HydroProperty::SaturatedContent:
      return "Saturated Content";
    case HydroProperty::ResidualContent:
      return "Residual Content";

    // Transport parameters (15-19)
    case HydroProperty::Longitudinal:
      return "Longitudinal Dispersivity";
    case HydroProperty::Transverse:
      return "Transverse Dispersivity";
    case HydroProperty::Diffusion:
      return "Diffusion Coefficient";
    case HydroProperty::BulkDensity:
      return "Bulk Density";
    case HydroProperty::DistributionCoef:
      return "Distribution Coefficient";

    default:
      return "Unknown";
  }
}

HydroProperty stringToHydroProperty(const std::string& str) {
  // Saturated flow properties
  if (str == "Kx")
    return HydroProperty::Kx;
  if (str == "Ky")
    return HydroProperty::Ky;
  if (str == "Kz")
    return HydroProperty::Kz;
  if (str == "Porosity")
    return HydroProperty::Porosity;
  if (str == "Specific Storage" || str == "Ss")
    return HydroProperty::Ss;

  // Relative conductivity parameters
  if (str == "Alpha X")
    return HydroProperty::AlphaX;
  if (str == "Beta X")
    return HydroProperty::BetaX;
  if (str == "Alpha Y")
    return HydroProperty::AlphaY;
  if (str == "Beta Y")
    return HydroProperty::BetaY;
  if (str == "Alpha Z")
    return HydroProperty::AlphaZ;
  if (str == "Beta Z")
    return HydroProperty::BetaZ;

  // Moisture release curve parameters
  if (str == "Alpha M")
    return HydroProperty::AlphaM;
  if (str == "Beta M")
    return HydroProperty::BetaM;
  if (str == "Saturated Content")
    return HydroProperty::SaturatedContent;
  if (str == "Residual Content")
    return HydroProperty::ResidualContent;

  // Transport parameters
  if (str == "Longitudinal Dispersivity" || str == "Longitudinal")
    return HydroProperty::Longitudinal;
  if (str == "Transverse Dispersivity" || str == "Transverse")
    return HydroProperty::Transverse;
  if (str == "Diffusion Coefficient" || str == "Diffusion")
    return HydroProperty::Diffusion;
  if (str == "Bulk Density")
    return HydroProperty::BulkDensity;
  if (str == "Distribution Coefficient" || str == "DistributionCoef")
    return HydroProperty::DistributionCoef;

  return HydroProperty::Kx; // Default fallback
}

std::string covarianceTypeToString(CovarianceType type) {
  switch (type) {
    case CovarianceType::Exponential:
      return "Exponential";
    case CovarianceType::Gaussian:
      return "Gaussian";
    case CovarianceType::Spherical:
      return "Spherical";
    case CovarianceType::Linear:
      return "Linear";
    default:
      return "Unknown";
  }
}

std::string constitutiveModelToString(ConstitutiveModel model) {
  switch (model) {
    case ConstitutiveModel::VanGenuchten:
      return "Van Genuchten";
    case ConstitutiveModel::BrooksCorey:
      return "Brooks-Corey";
    case ConstitutiveModel::Gardner:
      return "Gardner";
    default:
      return "Unknown";
  }
}

ConstitutiveModel stringToConstitutiveModel(const std::string& str) {
  if (str == "Van Genuchten")
    return ConstitutiveModel::VanGenuchten;
  if (str == "Brooks-Corey")
    return ConstitutiveModel::BrooksCorey;
  if (str == "Gardner")
    return ConstitutiveModel::Gardner;
  return ConstitutiveModel::VanGenuchten; // Default
}

CovarianceType stringToCovarianceType(const std::string& str) {
  if (str == "Exponential")
    return CovarianceType::Exponential;
  if (str == "Gaussian")
    return CovarianceType::Gaussian;
  if (str == "Spherical")
    return CovarianceType::Spherical;
  if (str == "Linear")
    return CovarianceType::Linear;
  return CovarianceType::Exponential; // Default
}

} // namespace Model