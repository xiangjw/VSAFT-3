
#pragma once
#include <vtkSmartPointer.h>
class vtkUnstructuredGrid;

struct GridBuilder {
    static vtkSmartPointer<vtkUnstructuredGrid>
    BuildStructuredHexGrid(int nx, int ny, int nz, double dx, double dy, double dz);
};
