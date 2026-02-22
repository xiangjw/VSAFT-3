#include "PropertyAssignment.h"
#include "MaterialDefinition.h"
#include "GridData.h"
#include "HydroProperties.h"
#include <stdexcept>
#include <algorithm>

namespace Model {

void PropertyAssignment::assignPropertiesToCells(
    GridData& gridData,
    const std::map<int, MaterialDefinition>& materials,
    const bool isInverseProblem,
    const std::vector<HydroProperty>& estimatedProperties) {

  if (!gridData.isInitialized()) {
    throw std::runtime_error("Grid data not initialized");
  }

  // Get cell material assignments
  const auto& cellMaterials = gridData.getCellMaterialAssignments();

  // For each material
  for (const auto& [materialId, material] : materials) {

    // For each of the 20 hydraulic properties
    for (int propIdx = 0; propIdx < HYDRO_PROPERTY_COUNT; ++propIdx) {
      auto prop = static_cast<HydroProperty>(propIdx);
      const RandomValue& rv = material.getProperty(prop);

      // Check if property is estimated in inverse problem
      bool isEstimated = isInverseProblem &&
                         std::find(estimatedProperties.begin(),
                                   estimatedProperties.end(),
                                   prop) != estimatedProperties.end();

      // Determine if we need to generate random field
      bool generateRandom = false;

      if (material.isHomogeneous()) {
        // Homogeneous: Always use mean value
        generateRandom = false;
      } else {
        // Non-homogeneous
        if (rv.isRandom) {
          if (isEstimated) {
            // Random + Estimated in inverse: use mean
            generateRandom = false;
          } else {
            // Random + (forward or not estimated): generate field
            generateRandom = true;
          }
        } else {
          // Deterministic: use fixed value
          generateRandom = false;
        }
      }

      if (generateRandom && rv.needsRandomField()) {
        // Generate random field for this property
        auto fieldValues = generateRandomField(gridData, materialId, prop, rv);

        // Assign to cells
        int cellIndex = 0;
        for (size_t i = 0; i < cellMaterials.size(); ++i) {
          if (cellMaterials[i] == materialId) {
            gridData.setCellProperty(static_cast<int>(i), prop, fieldValues[cellIndex]);
            cellIndex++;
          }
        }
      } else {
        // Use mean value for all cells with this material
        double value = rv.getValue();
        for (size_t i = 0; i < cellMaterials.size(); ++i) {
          if (cellMaterials[i] == materialId) {
            gridData.setCellProperty(static_cast<int>(i), prop, value);
          }
        }
      }
    }
  }
}

std::vector<double> PropertyAssignment::generateRandomField(const GridData& gridData, const int materialId,
                                                            const HydroProperty property,
                                                            const RandomValue& randomValue) {

  if (!randomValue.needsRandomField()) {
    throw std::runtime_error("RandomValue does not need random field generation");
  }

  // Get BASE grid dimensions (ignoring refinement)
  int nx = gridData.getNX();
  int ny = gridData.getNY();
  int nz = gridData.getNZ();

  // Get BASE grid spacing vectors
  std::vector<double> dx = gridData.getDX();
  std::vector<double> dy = gridData.getDY();
  std::vector<double> dz = gridData.getDZ();

  // ✅ Extract uniform spacing from BASE grid
  // TODO: Later will enforce uniform spacing requirement for base grid
  // For now, use first element as representative uniform spacing
  double uniformDx = dx.empty() ? 1.0 : dx[0];
  double uniformDy = dy.empty() ? 1.0 : dy[0];
  double uniformDz = dz.empty() ? 1.0 : dz[0];

  // Create RandomValue with property set
  RandomValue rvWithProperty = randomValue;
  rvWithProperty.setProperty(property);

  // ✅ Call the random field generator with uniform spacing values
  std::vector<double> fullField = generateRandomField3D(nx, ny, nz, uniformDx, uniformDy, uniformDz, rvWithProperty);

  // Extract values only for cells belonging to this material
  const auto& cellMaterials = gridData.getCellMaterialAssignments();
  std::vector<double> materialValues;
  materialValues.reserve(std::count(cellMaterials.begin(), cellMaterials.end(), materialId));

  for (size_t i = 0; i < cellMaterials.size(); ++i) {
    if (cellMaterials[i] == materialId) {
      materialValues.push_back(fullField[i]);
    }
  }

  return materialValues;
}
} // namespace Model