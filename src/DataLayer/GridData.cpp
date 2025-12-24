#include "DataLayer/GridData.h"
#include <vtkUnstructuredGrid.h>  // ✅ MUST include concrete type
#include <vtkSmartPointer.h>      // ✅ After concrete type

namespace DataLayer {

GridData::GridData() {
    grid_ = vtkSmartPointer<vtkUnstructuredGrid>::New();
}

void GridData::setDimensions(int nx, int ny, int nz) {
    nx_ = nx;
    ny_ = ny;
    nz_ = nz;
}

void GridData::setSpacing(double dx, double dy, double dz) {
    dx_ = dx;
    dy_ = dy;
    dz_ = dz;
}

void GridData::setGrid(vtkSmartPointer<vtkUnstructuredGrid> grid) {
    grid_ = grid;  // Assignment works because same type
    if (grid_) {
        grid_->GetBounds(bounds_);
    }
}

void GridData::getBounds(double bounds[6]) const {
    for (int i = 0; i < 6; ++i) {
        bounds[i] = bounds_[i];
    }
}

bool GridData::isValid() const {
    return nx_ > 0 && ny_ > 0 && nz_ > 0 &&
           dx_ > 0 && dy_ > 0 && dz_ > 0 &&
           grid_ != nullptr &&
           grid_->GetNumberOfCells() > 0;
}

std::string GridData::validationMessage() const {
    if (nx_ <= 0 || ny_ <= 0 || nz_ <= 0) {
        return "Grid dimensions must be positive";
    }
    if (dx_ <= 0 || dy_ <= 0 || dz_ <= 0) {
        return "Cell spacing must be positive";
    }
    if (!grid_ || grid_->GetNumberOfCells() == 0) {
        return "Grid data is empty or invalid";
    }
    return "Valid";
}

int GridData::totalCells() const {
    return grid_ ? static_cast<int>(grid_->GetNumberOfCells()) : 0;
}

int GridData::totalNodes() const {
    return grid_ ? static_cast<int>(grid_->GetNumberOfPoints()) : 0;
}

} // namespace DataLayer
