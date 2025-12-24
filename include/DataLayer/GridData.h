#pragma once

#include "DataLayerExport.h"
#include <vtkSmartPointer.h>
#include <string>
#include <memory>

class vtkUnstructuredGrid;

namespace DataLayer {

/**
 * @brief Pure data class for grid information
 * Contains only data, no business logic or presentation
 */
class DATALAYER_API GridData {
public:
    GridData();
    ~GridData() = default;

    // Grid dimensions
    int nx() const { return nx_; }
    int ny() const { return ny_; }
    int nz() const { return nz_; }
    
    void setDimensions(int nx, int ny, int nz);

    // Cell spacing
    double dx() const { return dx_; }
    double dy() const { return dy_; }
    double dz() const { return dz_; }
    
    void setSpacing(double dx, double dy, double dz);

    // VTK grid data - FIXED: Return proper type directly
    vtkUnstructuredGrid* grid() const { return grid_.Get(); }  // ✅ Use .Get() instead of static_cast
    void setGrid(vtkSmartPointer<vtkUnstructuredGrid> grid);

    // Bounds
    void getBounds(double bounds[6]) const;

    // Validation
    bool isValid() const;
    std::string validationMessage() const;

    // Total cells/nodes
    int totalCells() const;
    int totalNodes() const;

private:
    int nx_{0};
    int ny_{0};
    int nz_{0};
    double dx_{1.0};
    double dy_{1.0};
    double dz_{1.0};
    
    vtkSmartPointer<vtkUnstructuredGrid> grid_;  // ✅ Already correct type
    double bounds_[6]{0,0,0,0,0,0};
};

} // namespace DataLayer
