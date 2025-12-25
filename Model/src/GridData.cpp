#include "GridData.h"
#include <vtkUnstructuredGrid.h>
#include <algorithm>
#include <numeric>
#include <cmath>

namespace Model {

GridData::GridData() {
    grid_ = vtkSmartPointer<vtkUnstructuredGrid>::New();
}

void GridData::setDimensions(int nx, int ny, int nz) {
    nx_ = nx;
    ny_ = ny;
    nz_ = nz;
    updateSpacingArrays();
}

void GridData::setOrigin(double x, double y, double z) {
    originX_ = x;
    originY_ = y;
    originZ_ = z;
}

void GridData::setUniformSpacing(double dx, double dy, double dz) {
    xSpacing_.assign(nx_, dx);
    ySpacing_.assign(ny_, dy);
    zSpacing_.assign(nz_, dz);
    
    // Clear refinement
    xRefinement_.assign(nx_, 0);
    yRefinement_.assign(ny_, 0);
    zRefinement_.assign(nz_, 0);
}

void GridData::setXSpacing(const std::vector<double>& spacing) {
    if (spacing.size() != static_cast<size_t>(nx_)) {
        return;  // Invalid size
    }
    xSpacing_ = spacing;
}

void GridData::setYSpacing(const std::vector<double>& spacing) {
    if (spacing.size() != static_cast<size_t>(ny_)) {
        return;  // Invalid size
    }
    ySpacing_ = spacing;
}

void GridData::setZSpacing(const std::vector<double>& spacing) {
    if (spacing.size() != static_cast<size_t>(nz_)) {
        return;  // Invalid size
    }
    zSpacing_ = spacing;
}

void GridData::setXRefinement(const std::vector<unsigned char>& refinement) {
    if (refinement.size() == static_cast<size_t>(nx_)) {
        xRefinement_ = refinement;
    }
}

void GridData::setYRefinement(const std::vector<unsigned char>& refinement) {
    if (refinement.size() == static_cast<size_t>(ny_)) {
        yRefinement_ = refinement;
    }
}

void GridData::setZRefinement(const std::vector<unsigned char>& refinement) {
    if (refinement.size() == static_cast<size_t>(nz_)) {
        zRefinement_ = refinement;
    }
}

void GridData::refineCell(int i, int j, int k, unsigned char level) {
    if (i >= 0 && i < nx_) xRefinement_[i] = level;
    if (j >= 0 && j < ny_) yRefinement_[j] = level;
    if (k >= 0 && k < nz_) zRefinement_[k] = level;
}

void GridData::refineCellsInDirection(char direction, int start, int end, unsigned char level) {
    std::vector<unsigned char>* refinement = nullptr;
    int maxIndex = 0;
    
    switch (direction) {
        case 'X':
        case 'x':
            refinement = &xRefinement_;
            maxIndex = nx_;
            break;
        case 'Y':
        case 'y':
            refinement = &yRefinement_;
            maxIndex = ny_;
            break;
        case 'Z':
        case 'z':
            refinement = &zRefinement_;
            maxIndex = nz_;
            break;
        default:
            return;
    }
    
    start = std::max(0, start);
    end = std::min(maxIndex, end);
    
    for (int i = start; i < end; ++i) {
        (*refinement)[i] = level;
    }
}

std::vector<double> GridData::getXCoordinates() const {
    std::vector<double> coords;
    computeCoordinates(xSpacing_, coords);
    
    // Add origin offset
    for (double& coord : coords) {
        coord += originX_;
    }
    
    return coords;
}

std::vector<double> GridData::getYCoordinates() const {
    std::vector<double> coords;
    computeCoordinates(ySpacing_, coords);
    
    // Add origin offset
    for (double& coord : coords) {
        coord += originY_;
    }
    
    return coords;
}

std::vector<double> GridData::getZCoordinates() const {
    std::vector<double> coords;
    computeCoordinates(zSpacing_, coords);
    
    // Add origin offset
    for (double& coord : coords) {
        coord += originZ_;
    }
    
    return coords;
}

double GridData::getXSpacing(int i) const {
    if (i >= 0 && i < static_cast<int>(xSpacing_.size())) {
        return xSpacing_[i];
    }
    return 0.0;
}

double GridData::getYSpacing(int j) const {
    if (j >= 0 && j < static_cast<int>(ySpacing_.size())) {
        return ySpacing_[j];
    }
    return 0.0;
}

double GridData::getZSpacing(int k) const {
    if (k >= 0 && k < static_cast<int>(zSpacing_.size())) {
        return zSpacing_[k];
    }
    return 0.0;
}

double GridData::getXCoordinate(int i) const {
    if (i < 0 || i > nx_) return originX_;
    
    double coord = originX_;
    for (int idx = 0; idx < i; ++idx) {
        coord += xSpacing_[idx];
    }
    return coord;
}

double GridData::getYCoordinate(int j) const {
    if (j < 0 || j > ny_) return originY_;
    
    double coord = originY_;
    for (int idx = 0; idx < j; ++idx) {
        coord += ySpacing_[idx];
    }
    return coord;
}

double GridData::getZCoordinate(int k) const {
    if (k < 0 || k > nz_) return originZ_;
    
    double coord = originZ_;
    for (int idx = 0; idx < k; ++idx) {
        coord += zSpacing_[idx];
    }
    return coord;
}

double GridData::minSpacing() const {
    double minSpace = std::numeric_limits<double>::max();
    
    if (!xSpacing_.empty()) {
        minSpace = std::min(minSpace, *std::min_element(xSpacing_.begin(), xSpacing_.end()));
    }
    if (!ySpacing_.empty()) {
        minSpace = std::min(minSpace, *std::min_element(ySpacing_.begin(), ySpacing_.end()));
    }
    if (!zSpacing_.empty()) {
        minSpace = std::min(minSpace, *std::min_element(zSpacing_.begin(), zSpacing_.end()));
    }
    
    return (minSpace == std::numeric_limits<double>::max()) ? 0.0 : minSpace;
}

double GridData::extentX() const {
    return std::accumulate(xSpacing_.begin(), xSpacing_.end(), 0.0);
}

double GridData::extentY() const {
    return std::accumulate(ySpacing_.begin(), ySpacing_.end(), 0.0);
}

double GridData::extentZ() const {
    return std::accumulate(zSpacing_.begin(), zSpacing_.end(), 0.0);
}

void GridData::setGrid(vtkSmartPointer<vtkUnstructuredGrid> grid) {
    grid_ = grid;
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
           xSpacing_.size() == static_cast<size_t>(nx_) &&
           ySpacing_.size() == static_cast<size_t>(ny_) &&
           zSpacing_.size() == static_cast<size_t>(nz_) &&
           grid_ != nullptr &&
           grid_->GetNumberOfCells() > 0;
}

std::string GridData::validationMessage() const {
    if (nx_ <= 0 || ny_ <= 0 || nz_ <= 0) {
        return "Grid dimensions must be positive";
    }
    
    if (xSpacing_.size() != static_cast<size_t>(nx_)) {
        return "X spacing array size doesn't match nx";
    }
    
    if (ySpacing_.size() != static_cast<size_t>(ny_)) {
        return "Y spacing array size doesn't match ny";
    }
    
    if (zSpacing_.size() != static_cast<size_t>(nz_)) {
        return "Z spacing array size doesn't match nz";
    }
    
    // Check for non-positive spacing
    for (double dx : xSpacing_) {
        if (dx <= 0.0) return "All X spacing values must be positive";
    }
    for (double dy : ySpacing_) {
        if (dy <= 0.0) return "All Y spacing values must be positive";
    }
    for (double dz : zSpacing_) {
        if (dz <= 0.0) return "All Z spacing values must be positive";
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

int GridData::totalRefinedCells() const {
    // Calculate total cells considering refinement
    // Each refinement level multiplies the cell count
    int totalX = 0;
    for (size_t i = 0; i < xRefinement_.size(); ++i) {
        totalX += (1 << xRefinement_[i]);  // 2^refinement_level
    }
    
    int totalY = 0;
    for (size_t j = 0; j < yRefinement_.size(); ++j) {
        totalY += (1 << yRefinement_[j]);
    }
    
    int totalZ = 0;
    for (size_t k = 0; k < zRefinement_.size(); ++k) {
        totalZ += (1 << zRefinement_[k]);
    }
    
    return totalX * totalY * totalZ;
}

int GridData::totalRefinedNodes() const {
    return (totalRefinedCells() > 0) ? totalRefinedCells() + 1 : 0;
}

void GridData::updateSpacingArrays() {
    xSpacing_.resize(nx_, 1.0);
    ySpacing_.resize(ny_, 1.0);
    zSpacing_.resize(nz_, 1.0);
    
    xRefinement_.resize(nx_, 0);
    yRefinement_.resize(ny_, 0);
    zRefinement_.resize(nz_, 0);
}

void GridData::computeCoordinates(const std::vector<double>& spacing, std::vector<double>& coords) const {
    coords.clear();
    coords.reserve(spacing.size() + 1);
    
    double cumulative = 0.0;
    coords.push_back(cumulative);
    
    for (double space : spacing) {
        cumulative += space;
        coords.push_back(cumulative);
    }
}

} // namespace Model
