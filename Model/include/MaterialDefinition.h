#pragma once

#include "ModelExport.h"
#include <QString>
#include <QColor>
#include <string>
#include <map>

namespace Model {

/**
 * @brief Constitutive models for unsaturated flow
 */
enum class ConstitutiveModel {
    VanGenuchten,
    Exponential,
    GardnerRusso,
    UserSpecified
};

/**
 * @brief Complete material definition with hydraulic properties
 * Based on old HydroProperties and Zone classes
 */
struct MODEL_EXPORT MaterialDefinition {
    // Identification
    int id{0};
    QString name{"Material"};
    QColor color{QColor(200, 200, 200)};
    
    // Hydraulic Conductivity (m/day)
    double Kx{1e-5};   // First principal conductivity
    double Ky{1e-5};   // Second principal conductivity
    double Kz{1e-6};   // Third principal conductivity
    
    // Storage properties
    double porosity{0.3};           // Effective porosity
    double Ss{1e-5};                // Specific storage (1/m)
    
    // K-equation parameters
    double alphaX{0.0};  // Alpha(x) in the K-equation
    double betaX{0.0};   // Beta(x) in the K-equation
    double alphaY{0.0};  // Alpha(y) in the K-equation
    double betaY{0.0};   // Beta(y) in the K-equation
    double alphaZ{0.0};  // Alpha(z) in the K-equation
    double betaZ{0.0};   // Beta(z) in the K-equation
    
    // Theta-equation parameters
    double alphaM{0.0};  // Alpha in the theta-equation
    double betaM{0.0};   // Beta in the theta-equation
    
    // Water content
    double saturatedContent{0.45};   // Saturated water content
    double residualContent{0.05};    // Residual water content
    
    // Transport properties
    double longitudinalDispersivity{0.1};    // Longitudinal dispersivity (m)
    double transverseDispersivity{0.01};     // Transverse dispersivity (m)
    double molecularDiffusion{0.0};          // Apparent molecular diffusion (m²/day)
    double bulkDensity{1.5};                 // Bulk density (g/cm³)
    
    // Constitutive model
    ConstitutiveModel constitutiveModel{ConstitutiveModel::Exponential};
    
    // Constructors
    MaterialDefinition();
    ~MaterialDefinition();
    MaterialDefinition(const MaterialDefinition&);
    MaterialDefinition& operator=(const MaterialDefinition&);
    MaterialDefinition(MaterialDefinition&&) noexcept;
    MaterialDefinition& operator=(MaterialDefinition&&) noexcept;
    
    // Validation
    bool isValid() const;
    std::string validationMessage() const;
    
    // Property access by name (for generic UI)
    double getProperty(const std::string& propertyName) const;
    void setProperty(const std::string& propertyName, double value);
    
    // Get property descriptions for UI
    static std::map<std::string, std::string> getPropertyDescriptions();
};

// Helper functions
MODEL_EXPORT std::string constitutiveModelToString(ConstitutiveModel model);
MODEL_EXPORT ConstitutiveModel constitutiveModelFromString(const std::string& str);

} // namespace Model