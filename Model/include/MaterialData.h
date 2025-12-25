#pragma once

#include "ModelExport.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include <QtGui/QColor>

namespace Model {

/**
 * @brief Constitutive model types for unsaturated flow
 */
enum class ConstitutiveModel {
    VanGenuchten = 0,
    Exponential = 1,
    GardnerRusso = 2,
    UserSpecified = 3
};

/**
 * @brief Material definition data structure
 * Pure data - no business logic
 * Includes comprehensive hydraulic properties for saturated and unsaturated flow
 */
struct MODEL_API MaterialDefinition {
    // Explicitly declare special members for proper DLL export
    MaterialDefinition();
    ~MaterialDefinition();
    MaterialDefinition(const MaterialDefinition&);
    MaterialDefinition& operator=(const MaterialDefinition&);
    MaterialDefinition(MaterialDefinition&&) noexcept;
    MaterialDefinition& operator=(MaterialDefinition&&) noexcept;
    
    // Basic identification
    int id{0};
    std::string name{"Unnamed Material"};
    
    // ========== Hydraulic Conductivity (Saturated) ========= =
    double Kx{1.0};      // First principal conductivity (m/day)
    double Ky{1.0};      // Second principal conductivity (m/day)
    double Kz{0.1};      // Third principal conductivity (m/day)
    
    // ========== Storage Properties =========
    double porosity{0.4};        // Effective porosity (dimensionless)
    double Ss{0.0001};           // Specific storage (1/m)
    
    // ========== Unsaturated Flow Parameters (K-equation) =========
    double alphaX{0.001};        // Alpha(x) in the hydraulic conductivity equation
    double betaX{0.1};           // Beta(x) in the hydraulic conductivity equation
    double alphaY{0.001};        // Alpha(y) in the hydraulic conductivity equation
    double betaY{0.1};           // Beta(y) in the hydraulic conductivity equation
    double alphaZ{0.001};        // Alpha(z) in the hydraulic conductivity equation
    double betaZ{0.1};           // Beta(z) in the hydraulic conductivity equation
    
    // ========== Moisture Content Parameters (theta-equation) =========
    double alphaM{0.001};        // Alpha in the moisture content equation
    double betaM{0.1};           // Beta in the moisture content equation
    double saturatedContent{0.4};    // Saturated water content (dimensionless)
    double residualContent{0.01};    // Residual water content (dimensionless)
    
    // ========== Dispersion/Transport Properties =========
    double longitudinalDispersivity{0.001};  // Longitudinal dispersivity (m)
    double transverseDispersivity{0.001};    // Transverse dispersivity (m)
    double molecularDiffusion{0.001};        // Apparent molecular diffusion (m²/day)
    double bulkDensity{1.4};                 // Bulk density (g/cm³)
    
    // ========== Constitutive Model =========
    ConstitutiveModel constitutiveModel{ConstitutiveModel::Exponential};
    
    // ========== Visualization =========
    QColor color{150, 150, 150};
    bool visible{true};
    
    // Validation
    bool isValid() const;
    std::string validationMessage() const;
    
    // Helper: Get property by name (for UI binding)
    double getProperty(const std::string& propertyName) const;
    void setProperty(const std::string& propertyName, double value);
    
    // Get all property names and descriptions
    static std::map<std::string, std::string> getPropertyDescriptions();
};

/**
 * @brief Container for material data
 */
class MODEL_API MaterialData {
public:
    MaterialData();
    ~MaterialData() = default;

    // Material management
    void addMaterial(const MaterialDefinition& material);
    void updateMaterial(int id, const MaterialDefinition& material);
    void removeMaterial(int id);
    
    const MaterialDefinition* getMaterial(int id) const;
    std::vector<MaterialDefinition>& getAllMaterials() { return materials_; }
    const std::vector<MaterialDefinition>& getAllMaterials() const { return materials_; }
    
    int getMaterialCount() const { return static_cast<int>(materials_.size()); }
    
    // Cell assignments (cellId -> materialId)
    void assignMaterialToCell(long cellId, int materialId);
    void assignMaterialToCells(const std::vector<long>& cellIds, int materialId);
    void clearCellAssignments();
    
    int getMaterialForCell(long cellId) const;
    std::vector<long> getCellsWithMaterial(int materialId) const;

    // Validation
    bool isValid() const;
    std::string validationMessage() const;

private:
    std::vector<MaterialDefinition> materials_;
    std::unordered_map<long, int> cellMaterialMap_;  // cellId -> materialId
    
    int nextMaterialId_{1};
};

// Helper functions for constitutive model
MODEL_API std::string constitutiveModelToString(ConstitutiveModel model);
MODEL_API ConstitutiveModel constitutiveModelFromString(const std::string& str);

} // namespace Model
