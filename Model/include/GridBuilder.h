#pragma once

#include "ModelExport.h"
#include <vtkSmartPointer.h>
#include <vtkUnstructuredGrid.h>
#include <vector>

namespace Model {
/**
 * @brief Static utility class for building VTK grids
 * Part of DataLayer - generates grid data structures
 * Supports both uniform and variable spacing
 */
class MODEL_API GridBuilder {
 public:
  /**
     * @brief Build a structured hexahedral grid with uniform spacing
     * @param nx Number of cells in X direction
     * @param ny Number of cells in Y direction
     * @param nz Number of cells in Z direction
     * @param dx Cell spacing in X (meters)
     * @param dy Cell spacing in Y (meters)
     * @param dz Cell spacing in Z (meters)
     * @return vtkUnstructuredGrid containing hex cells
     */
  static vtkSmartPointer<vtkUnstructuredGrid> BuildStructuredHexGrid(
      int nx, int ny, int nz, double dx, double dy, double dz);

  /**
     * @brief Build a structured hexahedral grid with variable spacing
     * @param xSpacing Spacing for each cell in X direction
     * @param ySpacing Spacing for each cell in Y direction
     * @param zSpacing Spacing for each cell in Z direction
     * @param originX X coordinate of origin (default 0.0)
     * @param originY Y coordinate of origin (default 0.0)
     * @param originZ Z coordinate of origin (default 0.0)
     * @return vtkUnstructuredGrid containing hex cells
     */
  static vtkSmartPointer<vtkUnstructuredGrid> BuildVariableSpacingHexGrid(
      const std::vector<double>& xSpacing,
      const std::vector<double>& ySpacing,
      const std::vector<double>& zSpacing,
      double originX = 0.0,
      double originY = 0.0,
      double originZ = 0.0);

  /**
     * @brief Build refined grid with variable spacing and refinement levels
     * @param xSpacing Spacing for each base cell in X direction
     * @param ySpacing Spacing for each base cell in Y direction
     * @param zSpacing Spacing for each base cell in Z direction
     * @param xRefinement Refinement level for each X cell (0 = no refinement)
     * @param yRefinement Refinement level for each Y cell (0 = no refinement)
     * @param zRefinement Refinement level for each Z cell (0 = no refinement)
     * @param originX X coordinate of origin (default 0.0)
     * @param originY Y coordinate of origin (default 0.0)
     * @param originZ Z coordinate of origin (default 0.0)
     * @return vtkUnstructuredGrid containing hex cells with refinement
     */
  static vtkSmartPointer<vtkUnstructuredGrid> BuildRefinedHexGrid(
      const std::vector<double>& xSpacing,
      const std::vector<double>& ySpacing,
      const std::vector<double>& zSpacing,
      const std::vector<unsigned char>& xRefinement,
      const std::vector<unsigned char>& yRefinement,
      const std::vector<unsigned char>& zRefinement,
      double originX = 0.0,
      double originY = 0.0,
      double originZ = 0.0);

 private:
  GridBuilder() = delete;  // Static class, no instantiation

  // Helper: Compute node coordinates from spacing
  static void ComputeCoordinates(const std::vector<double>& spacing,
                                 double origin,
                                 std::vector<double>& coords);

  // Helper: Compute refined coordinates from spacing and refinement
  static void ComputeRefinedCoordinates(
      const std::vector<double>& spacing,
      const std::vector<unsigned char>& refinement,
      double origin,
      std::vector<double>& coords);
};
}  // namespace Model