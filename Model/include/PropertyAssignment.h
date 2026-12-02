#pragma once

#include "ModelExport.h"
#include "HydroProperties.h"
#include <vector>
#include <map>

namespace Model {

class MaterialDefinition; // Forward declaration
class GridData; // Forward declaration
class MaterialData; // Forward declaration

/**
 * @brief Manages assignment of hydraulic properties to grid cells
 * 
 * Logic:
 * 1. Homogeneous material: All cells get same values
 *    - Deterministic property: use fixed value
 *    - Random property (inverse + estimated): use mean value
 *    - Random property (other cases): use mean value (homogeneous)
 * 
 * 2. Non-Homogeneous material: Cells can vary
 *    - Deterministic property: use fixed value
 *    - Random property (inverse + estimated): use mean value
 *    - Random property (forward or not estimated): generate random field
 */
class MODEL_EXPORT PropertyAssignment {
public:
  /**
   * @brief Assign properties to all cells based on their material assignments
   * @param gridData Grid structure
   * @param materialData Owner of the cell-to-material assignments
   * @param materials Map of material ID to MaterialDefinition
   * @param isInverseProblem Whether this is an inverse problem
   * @param estimatedProperties Properties to be estimated (only for inverse)
   */
  static void assignPropertiesToCells(
      GridData& gridData,
      const MaterialData& materialData,
      const std::map<int, MaterialDefinition>& materials,
      bool isInverseProblem,
      const std::vector<HydroProperty>& estimatedProperties
      );

  /**
   * @brief Generate random field for a specific property and material
   * @param gridData Grid structure
   * @param materialId Material ID
   * @param property Property to generate
   * @param randomValue Random field parameters (includes property)
   * @return Vector of property values for each cell with this material
   */
  static std::vector<double> generateRandomField(
      const GridData& gridData,
      const MaterialData& materialData,
      int materialId,
      HydroProperty property,
      const RandomValue& randomValue
      );
};

} // namespace Model