#include "HydroProperties.h"

namespace Model {

std::string hydroPropertyToString(HydroProperty property) {
    switch (property) {
        case HydroProperty::Kx: return "Kx";
        case HydroProperty::Ky: return "Ky";
        case HydroProperty::Kz: return "Kz";
        case HydroProperty::Porosity: return "Porosity";
        case HydroProperty::SpecificStorage: return "Specific Storage";
        case HydroProperty::AlphaX: return "Alpha X";
        case HydroProperty::AlphaY: return "Alpha Y";
        case HydroProperty::AlphaZ: return "Alpha Z";
        case HydroProperty::N: return "N";
        case HydroProperty::ResidualContent: return "Residual Content";
        case HydroProperty::Longitudinal: return "Longitudinal Dispersivity";
        case HydroProperty::Transverse: return "Transverse Dispersivity";
        case HydroProperty::Diffusion: return "Diffusion Coefficient";
        case HydroProperty::BulkDensity: return "Bulk Density";
        case HydroProperty::DistributionCoef: return "Distribution Coefficient";
        default: return "Unknown";
    }
}

HydroProperty stringToHydroProperty(const std::string& str) {
    if (str == "Kx") return HydroProperty::Kx;
    if (str == "Ky") return HydroProperty::Ky;
    if (str == "Kz") return HydroProperty::Kz;
    if (str == "Porosity") return HydroProperty::Porosity;
    if (str == "Specific Storage") return HydroProperty::SpecificStorage;
    if (str == "Alpha X") return HydroProperty::AlphaX;
    if (str == "Alpha Y") return HydroProperty::AlphaY;
    if (str == "Alpha Z") return HydroProperty::AlphaZ;
    if (str == "N") return HydroProperty::N;
    if (str == "Residual Content") return HydroProperty::ResidualContent;
    if (str == "Longitudinal Dispersivity") return HydroProperty::Longitudinal;
    if (str == "Transverse Dispersivity") return HydroProperty::Transverse;
    if (str == "Diffusion Coefficient") return HydroProperty::Diffusion;
    if (str == "Bulk Density") return HydroProperty::BulkDensity;
    if (str == "Distribution Coefficient") return HydroProperty::DistributionCoef;
    return HydroProperty::Kx;
}

std::string covarianceTypeToString(CovarianceType type) {
    switch (type) {
        case CovarianceType::Exponential: return "Exponential";
        case CovarianceType::Gaussian: return "Gaussian";
        case CovarianceType::Spherical: return "Spherical";
        case CovarianceType::Linear: return "Linear";
        default: return "Unknown";
    }
}

std::string constitutiveModelToString(ConstitutiveModel model) {
    switch (model) {
        case ConstitutiveModel::VanGenuchten: return "Van Genuchten";
        case ConstitutiveModel::BrooksCorey: return "Brooks-Corey";
        case ConstitutiveModel::Gardner: return "Gardner";
        default: return "Unknown";
    }
}

} // namespace Model