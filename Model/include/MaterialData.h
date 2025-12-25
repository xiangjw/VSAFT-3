#pragma once

#include "DataLayerExport.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <QtGui/QColor>

namespace Model {

/**
 * @brief Material definition data structure
 * Pure data - no business logic
 */
struct DATALAYER_API MaterialDefinition {
    // Explicitly declare special members for proper DLL export
    MaterialDefinition();
    ~MaterialDefinition();
    MaterialDefinition(const MaterialDefinition&);
    MaterialDefinition& operator=(const MaterialDefinition&);
    MaterialDefinition(MaterialDefinition&&) noexcept;
    MaterialDefinition& operator=(MaterialDefinition&&) noexcept;
    
    int id{0};
    std::string name{"Unnamed Material"};
    
    // Hydraulic properties
    double Kx{1.0};      // m/day
    double Ky{1.0};      // m/day
    double Kz{0.1};      // m/day
    double Ss{0.0001};   // 1/m
    double porosity{0.3};
    
    // Visualization
    QColor color{150, 150, 150};
    bool visible{true};
    
    // Validation
    bool isValid() const;
    std::string validationMessage() const;
};

/**
 * @brief Container for material data
 */
class DATALAYER_API MaterialData {
public:
    MaterialData();
    ~MaterialData() = default;

    // Material management
    void addMaterial(const MaterialDefinition& material);
    void updateMaterial(int id, const MaterialDefinition& material);
    void removeMaterial(int id);
    
    const MaterialDefinition* getMaterial(int id) const;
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

} // namespace Model
