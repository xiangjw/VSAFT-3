#pragma once

#include "DataLayerExport.h"
#include <vtkSmartPointer.h>
#include <vtkUnstructuredGrid.h>

namespace Model {
/**
 * @brief Static utility class for building VTK grids
 * Part of DataLayer - generates grid data structures
 */
class DATALAYER_API GridBuilder {
 public:
  /**
     * @brief Build a structured hexahedral grid
     * @param nx Number of cells in X direction
     * @param ny Number of cells in Y direction
     * @param nz Number of cells in Z direction
     * @param dx Cell spacing in X (meters)
     * @param dy Cell spacing in Y (meters)
     * @param dz Cell spacing in Z (meters)
     * @return vtkUnstructuredGrid containing hex cells
     */
  static vtkSmartPointer<vtkUnstructuredGrid> BuildStructuredHexGrid(int nx, int ny, int nz, double dx, double dy,
                                                                     double dz);

 private:
  GridBuilder() = delete;  // Static class, no instantiation
};
}  // namespace Model