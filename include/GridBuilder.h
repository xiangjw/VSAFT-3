
#pragma once
#include <vtkSmartPointer.h>
#include <vtkUnstructuredGrid.h>

struct GridBuilder {
  static vtkSmartPointer<vtkUnstructuredGrid> BuildStructuredHexGrid(int nx, int ny, int nz, double dx, double dy,
                                                                     double dz);
};
