#include "GridData.h"
#include <QLocale>
#include <vtkCellData.h>
#include <vtkPoints.h>
#include <vtkCellArray.h>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <stdexcept>
#include <QFile>
#include <QTextStream>
#include <QString>

namespace Model {

// ========== Constructor ==========

GridData::GridData() {
  grid_ = vtkSmartPointer<vtkUnstructuredGrid>::New();
}

// ========== Initialization ==========

void GridData::initialize(const int nx, const int ny, const int nz, const double dx, const double dy, const double dz) {
  if (nx <= 0 || ny <= 0 || nz <= 0) {
    throw std::invalid_argument("Grid dimensions must be positive");
  }
  if (dx <= 0.0 || dy <= 0.0 || dz <= 0.0) {
    throw std::invalid_argument("Spacing must be positive");
  }

  nx_ = nx;
  ny_ = ny;
  nz_ = nz;

  xSpacing_.assign(nx, dx);
  ySpacing_.assign(ny, dy);
  zSpacing_.assign(nz, dz);

  // Initialize cell data
  int totalCells = nx * ny * nz;
  cellMaterials_.assign(totalCells, -1); // -1 = unassigned
  cellProperties_.resize(totalCells);
  cellPropertyMasks_.clear();

  initializeRefinement();
  initialized_ = true;
  invalidateCache();
}

void GridData::initialize(const int nx, const int ny, const int nz,
                          const std::vector<double>& dx,
                          const std::vector<double>& dy,
                          const std::vector<double>& dz) {
  if (nx <= 0 || ny <= 0 || nz <= 0) {
    throw std::invalid_argument("Grid dimensions must be positive");
  }
  if (dx.size() != static_cast<size_t>(nx) ||
      dy.size() != static_cast<size_t>(ny) ||
      dz.size() != static_cast<size_t>(nz)) {
    throw std::invalid_argument("Spacing array size must match dimensions");
  }

  nx_ = nx;
  ny_ = ny;
  nz_ = nz;

  xSpacing_ = dx;
  ySpacing_ = dy;
  zSpacing_ = dz;

  // Initialize cell data
  int totalCells = nx * ny * nz;
  cellMaterials_.assign(totalCells, -1);
  cellProperties_.resize(totalCells);
  cellPropertyMasks_.clear();

  initializeRefinement();
  initialized_ = true;
  invalidateCache();
}

// ========== Clear ==========

void GridData::clear() {
  initialized_ = false;
  nx_ = ny_ = nz_ = 0;
  xSpacing_.clear();
  ySpacing_.clear();
  zSpacing_.clear();
  cellMaterials_.clear();
  cellProperties_.clear();
  cellPropertyMasks_.clear();
  xRefinement_.clear();
  yRefinement_.clear();
  zRefinement_.clear();
  originX_ = originY_ = originZ_ = 0.0;
  grid_ = vtkSmartPointer<vtkUnstructuredGrid>::New();
  invalidateCache();
}

// ========== Grid Dimensions (legacy compatibility) ==========

void GridData::setDimensions(const int nx, const int ny, const int nz) {
  if (nx <= 0 || ny <= 0 || nz <= 0) {
    throw std::invalid_argument("Grid dimensions must be positive");
  }

  nx_ = nx;
  ny_ = ny;
  nz_ = nz;

  // Initialize cell data
  int totalCells = nx * ny * nz;
  cellMaterials_.assign(totalCells, -1);
  cellProperties_.resize(totalCells);
  cellPropertyMasks_.clear();

  initializeRefinement();
  initialized_ = true;
  invalidateCache();
}

// ========== Origin ==========

void GridData::setOrigin(const double x, const double y, const double z) {
  originX_ = x;
  originY_ = y;
  originZ_ = z;
}

// ========== Spacing ==========

void GridData::setUniformSpacing(const double dx, const double dy, const double dz) {
  if (dx <= 0.0 || dy <= 0.0 || dz <= 0.0) {
    throw std::invalid_argument("Spacing must be positive");
  }

  xSpacing_.assign(nx_, dx);
  ySpacing_.assign(ny_, dy);
  zSpacing_.assign(nz_, dz);
}

void GridData::setXSpacing(const std::vector<double>& spacing) {
  if (spacing.size() != static_cast<size_t>(nx_)) {
    throw std::invalid_argument("X spacing size must match nx");
  }
  xSpacing_ = spacing;
}

void GridData::setYSpacing(const std::vector<double>& spacing) {
  if (spacing.size() != static_cast<size_t>(ny_)) {
    throw std::invalid_argument("Y spacing size must match ny");
  }
  ySpacing_ = spacing;
}

void GridData::setZSpacing(const std::vector<double>& spacing) {
  if (spacing.size() != static_cast<size_t>(nz_)) {
    throw std::invalid_argument("Z spacing size must match nz");
  }
  zSpacing_ = spacing;
}

// ========== Material Assignment ==========

void GridData::setCellMaterial(const int cellIndex, const int materialId) {
  if (cellIndex < 0 || cellIndex >= static_cast<int>(cellMaterials_.size())) {
    throw std::out_of_range("Cell index out of range");
  }
  cellMaterials_[cellIndex] = materialId;
  invalidateCache();
}

int GridData::getCellMaterial(const int cellIndex) const {
  if (cellIndex < 0 || cellIndex >= static_cast<int>(cellMaterials_.size())) {
    throw std::out_of_range("Cell index out of range");
  }
  return cellMaterials_[cellIndex];
}

std::vector<int> GridData::getCellsWithMaterial(const int materialId) const {
  if (!cacheValid_) {
    rebuildCache();
  }

  auto it = materialToCells_.find(materialId);
  if (it != materialToCells_.end()) {
    return it->second;
  }
  return {};
}

// ========== Property Assignment ==========

void GridData::setCellProperty(const int cellIndex, const HydroProperty property, const double value) {
  if (cellIndex < 0 || cellIndex >= cellPropertyCount()) {
    throw std::out_of_range("Cell index out of range");
  }
  cellProperties_[cellIndex].setValue(property, value);
}

double GridData::getCellProperty(const int cellIndex, const HydroProperty property) const {
  if (cellIndex < 0 || cellIndex >= cellPropertyCount()) {
    throw std::out_of_range("Cell index out of range");
  }
  return cellProperties_[cellIndex].getValue(property);
}

HydroPropertySet GridData::getCellProperties(const int cellIndex) const {
  if (cellIndex < 0 || cellIndex >= cellPropertyCount()) {
    throw std::out_of_range("Cell index out of range");
  }
  return cellProperties_[cellIndex];
}

void GridData::setCellProperties(const int cellIndex, const HydroPropertySet& properties) {
  if (cellIndex < 0 || cellIndex >= cellPropertyCount()) {
    throw std::out_of_range("Cell index out of range");
  }
  cellProperties_[cellIndex] = properties;
}

// ========== Coordinate Conversion ==========

int GridData::getIndex(const int i, const int j, const int k) const {
  if (i < 0 || i >= nx_ || j < 0 || j >= ny_ || k < 0 || k >= nz_) {
    return -1;
  }
  return k * (nx_ * ny_) + j * nx_ + i;
}

void GridData::getIJK(const int cellIndex, int& i, int& j, int& k) const {
  if (cellIndex < 0 || cellIndex >= nx_ * ny_ * nz_) {
    i = j = k = -1;
    return;
  }

  int nxy = nx_ * ny_;
  k = cellIndex / nxy;
  int remainder = cellIndex % nxy;
  j = remainder / nx_;
  i = remainder % nx_;
}

// ========== Grid Refinement ==========


void GridData::updateSpacing(const char direction, const std::vector<double>& spacing) {
  switch (direction) {
    case 'X':
    case 'x':
      setXSpacing(spacing);
      break;
    case 'Y':
    case 'y':
      setYSpacing(spacing);
      break;
    case 'Z':
    case 'z':
      setZSpacing(spacing);
      break;
    default:
      throw std::invalid_argument("Invalid direction. Use 'X', 'Y', or 'Z'");
  }
}

void GridData::refineCellsInDirection(const char direction, const int startLayer, const int endLayer,
                                      const unsigned char level) {
  switch (direction) {
    case 'X':
    case 'x':
      for (int i = startLayer; i <= endLayer && i < nx_; ++i) {
        xRefinement_[i] = level;
      }
      break;
    case 'Y':
    case 'y':
      for (int j = startLayer; j <= endLayer && j < ny_; ++j) {
        yRefinement_[j] = level;
      }
      break;
    case 'Z':
    case 'z':
      for (int k = startLayer; k <= endLayer && k < nz_; ++k) {
        zRefinement_[k] = level;
      }
      break;
  }
}

void GridData::clearRefinement() {
  xRefinement_.assign(nx_, 0);
  yRefinement_.assign(ny_, 0);
  zRefinement_.assign(nz_, 0);
}

namespace {
int refinedCount(const std::vector<unsigned char>& levels) {
  int total = 0;
  for (const unsigned char level : levels) total += level == 0 ? 1 : level;
  return total;
}
}  // namespace

int GridData::refinedNx() const { return refinedCount(xRefinement_); }
int GridData::refinedNy() const { return refinedCount(yRefinement_); }
int GridData::refinedNz() const { return refinedCount(zRefinement_); }

int GridData::getTotalCellsWithRefinement() const {
  int totalX = 0, totalY = 0, totalZ = 0;

  for (unsigned char level : xRefinement_) {
    totalX += level == 0 ? 1 : level;
  }

  for (unsigned char level : yRefinement_) {
    totalY += level == 0 ? 1 : level;
  }

  for (unsigned char level : zRefinement_) {
    totalZ += level == 0 ? 1 : level;
  }

  return totalX * totalY * totalZ;
}

std::unordered_map<long, std::vector<long>> GridData::calculateCellMapping() {
  std::unordered_map<long, std::vector<long>> mapping;
  // TODO: Implement cell mapping calculation
  return mapping;
}

void GridData::refineCell(const int i, const int j, const int k, const unsigned char level) {
  if (i >= 0 && i < nx_)
    xRefinement_[i] = level;
  if (j >= 0 && j < ny_)
    yRefinement_[j] = level;
  if (k >= 0 && k < nz_)
    zRefinement_[k] = level;
}

// ========== Computed Properties ==========

std::vector<double> GridData::getXCoordinates() const {
  std::vector<double> coords;
  computeCoordinates(xSpacing_, coords);
  return coords;
}

std::vector<double> GridData::getYCoordinates() const {
  std::vector<double> coords;
  computeCoordinates(ySpacing_, coords);
  return coords;
}

std::vector<double> GridData::getZCoordinates() const {
  std::vector<double> coords;
  computeCoordinates(zSpacing_, coords);
  return coords;
}

double GridData::getXSpacing(const int i) const {
  if (i < 0 || i >= static_cast<int>(xSpacing_.size()))
    return 0.0;
  return xSpacing_[i];
}

double GridData::getYSpacing(const int j) const {
  if (j < 0 || j >= static_cast<int>(ySpacing_.size()))
    return 0.0;
  return ySpacing_[j];
}

double GridData::getZSpacing(const int k) const {
  if (k < 0 || k >= static_cast<int>(zSpacing_.size()))
    return 0.0;
  return zSpacing_[k];
}

double GridData::getXCoordinate(const int i) const {
  if (i < 0 || i > static_cast<int>(xSpacing_.size()))
    return originX_;
  double coord = originX_;
  for (int idx = 0; idx < i; ++idx) {
    coord += xSpacing_[idx];
  }
  return coord;
}

double GridData::getYCoordinate(const int j) const {
  if (j < 0 || j > static_cast<int>(ySpacing_.size()))
    return originY_;
  double coord = originY_;
  for (int idx = 0; idx < j; ++idx) {
    coord += ySpacing_[idx];
  }
  return coord;
}

double GridData::getZCoordinate(const int k) const {
  if (k < 0 || k > static_cast<int>(zSpacing_.size()))
    return originZ_;
  double coord = originZ_;
  for (int idx = 0; idx < k; ++idx) {
    coord += zSpacing_[idx];
  }
  return coord;
}

double GridData::minSpacing() const {
  double minX = xSpacing_.empty() ? 0.0 : *std::min_element(xSpacing_.begin(), xSpacing_.end());
  double minY = ySpacing_.empty() ? 0.0 : *std::min_element(ySpacing_.begin(), ySpacing_.end());
  double minZ = zSpacing_.empty() ? 0.0 : *std::min_element(zSpacing_.begin(), zSpacing_.end());

  return std::min({minX, minY, minZ});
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

// ========== Spatial Queries ==========

int GridData::getCellID(const double x, const double y, const double z) const {
  if (nx_ <= 0 || ny_ <= 0 || nz_ <= 0) {
    return -1;
  }

  int i = findIndexInDirection(x, originX_, xSpacing_);
  int j = findIndexInDirection(y, originY_, ySpacing_);
  int k = findIndexInDirection(z, originZ_, zSpacing_);

  if (i < 0 || i >= nx_ || j < 0 || j >= ny_ || k < 0 || k >= nz_) {
    return -1;
  }

  return k * (nx_ * ny_) + j * nx_ + i;
}

int GridData::getNodeID(const double x, const double y, const double z) const {
  if (nx_ <= 0 || ny_ <= 0 || nz_ <= 0) {
    return -1;
  }

  int cellI = findIndexInDirection(x, originX_, xSpacing_);
  int cellJ = findIndexInDirection(y, originY_, ySpacing_);
  int cellK = findIndexInDirection(z, originZ_, zSpacing_);

  cellI = std::clamp(cellI, 0, nx_ - 1);
  cellJ = std::clamp(cellJ, 0, ny_ - 1);
  cellK = std::clamp(cellK, 0, nz_ - 1);

  double x0 = getXCoordinate(cellI);
  double x1 = getXCoordinate(cellI + 1);
  double y0 = getYCoordinate(cellJ);
  double y1 = getYCoordinate(cellJ + 1);
  double z0 = getZCoordinate(cellK);
  double z1 = getZCoordinate(cellK + 1);

  int i = std::abs(x - x0) <= std::abs(x - x1) ? cellI : cellI + 1;
  int j = std::abs(y - y0) <= std::abs(y - y1) ? cellJ : cellJ + 1;
  int k = std::abs(z - z0) <= std::abs(z - z1) ? cellK : cellK + 1;

  i = std::clamp(i, 0, nx_);
  j = std::clamp(j, 0, ny_);
  k = std::clamp(k, 0, nz_);

  return k * ((nx_ + 1) * (ny_ + 1)) + j * (nx_ + 1) + i;
}

// ========== VTK Grid ==========

void GridData::setGrid(const vtkSmartPointer<vtkUnstructuredGrid>& grid) {
  grid_ = grid;
}

void GridData::swapData(GridData& other) noexcept {
  using std::swap;
  swap(initialized_, other.initialized_);
  swap(nx_, other.nx_); swap(ny_, other.ny_); swap(nz_, other.nz_);
  swap(originX_, other.originX_); swap(originY_, other.originY_); swap(originZ_, other.originZ_);
  cellMaterials_.swap(other.cellMaterials_);
  cellProperties_.swap(other.cellProperties_);
  cellPropertyMasks_.swap(other.cellPropertyMasks_);
  xSpacing_.swap(other.xSpacing_); ySpacing_.swap(other.ySpacing_); zSpacing_.swap(other.zSpacing_);
  xRefinement_.swap(other.xRefinement_); yRefinement_.swap(other.yRefinement_); zRefinement_.swap(other.zRefinement_);
  swap(grid_, other.grid_);
  materialToCells_.swap(other.materialToCells_);
  swap(cacheValid_, other.cacheValid_);
}

void GridData::applyGridGeometry(std::vector<double> spacing[3], std::vector<unsigned char> refinement[3],
                                 const vtkSmartPointer<vtkUnstructuredGrid>& grid) noexcept {
  xSpacing_.swap(spacing[0]);
  ySpacing_.swap(spacing[1]);
  zSpacing_.swap(spacing[2]);
  xRefinement_.swap(refinement[0]);
  yRefinement_.swap(refinement[1]);
  zRefinement_.swap(refinement[2]);
  grid_ = grid;
}

// ========== Bounds ==========

void GridData::getBounds(double bounds[6]) const {
  if (grid_ && grid_->GetNumberOfPoints() > 0) {
    grid_->GetBounds(bounds);
  } else {
    bounds[0] = originX_;
    bounds[1] = originX_ + extentX();
    bounds[2] = originY_;
    bounds[3] = originY_ + extentY();
    bounds[4] = originZ_;
    bounds[5] = originZ_ + extentZ();
  }
}

// ========== Validation ==========

bool GridData::isValid() const {
  if (nx_ <= 0 || ny_ <= 0 || nz_ <= 0) {
    return false;
  }

  if (xSpacing_.size() != static_cast<size_t>(nx_) ||
      ySpacing_.size() != static_cast<size_t>(ny_) ||
      zSpacing_.size() != static_cast<size_t>(nz_)) {
    return false;
  }

  for (double dx : xSpacing_) {
    if (dx <= 0.0)
      return false;
  }
  for (double dy : ySpacing_) {
    if (dy <= 0.0)
      return false;
  }
  for (double dz : zSpacing_) {
    if (dz <= 0.0)
      return false;
  }

  return true;
}

std::string GridData::validationMessage() const {
  if (nx_ <= 0 || ny_ <= 0 || nz_ <= 0) {
    return "Grid dimensions must be positive";
  }

  if (xSpacing_.size() != static_cast<size_t>(nx_) ||
      ySpacing_.size() != static_cast<size_t>(ny_) ||
      zSpacing_.size() != static_cast<size_t>(nz_)) {
    return "Spacing array size mismatch with dimensions";
  }

  for (double dx : xSpacing_) {
    if (dx <= 0.0)
      return "X spacing must be positive";
  }
  for (double dy : ySpacing_) {
    if (dy <= 0.0)
      return "Y spacing must be positive";
  }
  for (double dz : zSpacing_) {
    if (dz <= 0.0)
      return "Z spacing must be positive";
  }

  return "Valid";
}

// ========== Statistics ==========

int GridData::totalNodes() const {
  return (nx_ + 1) * (ny_ + 1) * (nz_ + 1);
}

int GridData::totalRefinedCells() const {
  return getTotalCellsWithRefinement();
}

int GridData::totalRefinedNodes() const {
  return (refinedNx() + 1) * (refinedNy() + 1) * (refinedNz() + 1);
}

// ========== Private Helpers ==========

void GridData::updateSpacingArrays() {
  xSpacing_.assign(nx_, 1.0);
  ySpacing_.assign(ny_, 1.0);
  zSpacing_.assign(nz_, 1.0);
}

void GridData::computeCoordinates(const std::vector<double>& spacing, std::vector<double>& coords) {
  coords.clear();
  coords.reserve(spacing.size() + 1);

  double coord = 0.0;
  coords.push_back(coord);

  for (double s : spacing) {
    coord += s;
    coords.push_back(coord);
  }
}

void GridData::initializeRefinement() {
  xRefinement_.assign(nx_, 0);
  yRefinement_.assign(ny_, 0);
  zRefinement_.assign(nz_, 0);
}

void GridData::rebuildCache() const {
  materialToCells_.clear();

  for (size_t i = 0; i < cellMaterials_.size(); ++i) {
    int materialId = cellMaterials_[i];
    if (materialId >= 0) {
      materialToCells_[materialId].push_back(static_cast<int>(i));
    }
  }

  cacheValid_ = true;
}

void GridData::invalidateCache() const {
  cacheValid_ = false;
}

// ========== Export ==========

bool GridData::exportGridFile(const std::string& filepath, std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create grid.dat";
    return false;
  }

  QTextStream out(&file);
  out << (grid_ ? grid_->GetNumberOfCells() : 0) << "\n";
  out << (grid_ ? grid_->GetNumberOfPoints() : 0) << "\n";

  return true;
}

bool GridData::exportNodeFile(const std::string& filepath, const InitialConditionData& initial,
                              std::string& errorMessage) const {
  if (!grid_) {
    errorMessage = "Grid not initialized";
    return false;
  }

  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create node.dat";
    return false;
  }

  QTextStream out(&file);
  vtkPoints* points = grid_->GetPoints();

  for (vtkIdType i = 0; i < points->GetNumberOfPoints(); ++i) {
    double p[3];
    points->GetPoint(i, p);
    out << QString::number(i + 1).rightJustified(12);
    const auto field = [&out](const double number) {
      const QString value = QString::number(number, 'G', QLocale::FloatingPointShortest);
      out << (value.size() >= 15 ? " " + value : value.rightJustified(15));
    };
    for (const double coordinate : p) field(coordinate);
    field(initial.getNodeHead(i));
    field(initial.getNodeConcentration(i));
    field(0.0);
    out << "\n";
  }

  return true;
}

int GridData::findIndexInDirection(const double coord, const double origin, const std::vector<double>& spacing) {
  double relativeCoord = coord - origin;

  if (relativeCoord < 0.0) {
    return -1;
  }

  double accumulated = 0.0;
  for (size_t i = 0; i < spacing.size(); ++i) {
    accumulated += spacing[i];
    if (relativeCoord < accumulated) {
      return static_cast<int>(i);
    }
  }

  return static_cast<int>(spacing.size());
}

// ========== CellView Implementation ==========

int CellView::materialId() const {
  return grid_->getCellMaterial(cellId_);
}

void CellView::setMaterialId(const int id) const {
  grid_->setCellMaterial(cellId_, id);
}

double CellView::property(const HydroProperty prop) const {
  return grid_->getCellProperty(cellId_, prop);
}

void CellView::setProperty(const HydroProperty prop, const double value) const {
  grid_->setCellProperty(cellId_, prop, value);
}

HydroPropertySet CellView::properties() const {
  return grid_->getCellProperties(cellId_);
}

void CellView::setProperties(const HydroPropertySet& props) const {
  grid_->setCellProperties(cellId_, props);
}

void CellView::getIJK(int& i, int& j, int& k) const {
  grid_->getIJK(cellId_, i, j, k);
}

// ========== GridData CellView Methods ==========

CellRange GridData::cellsWithMaterial(const int materialId) {
  // Build a filtered range (this is a simplified version)
  // For performance, you might want to cache this or use a different approach
  auto cells = getCellsWithMaterial(materialId);

  // Note: This returns a basic range. For a filtered range, you'd need
  // a custom iterator that skips non-matching cells
  // For now, this is a placeholder - you can iterate manually:
  // for (int cellId : gridData.getCellsWithMaterial(matId)) {
  //   auto cell = gridData.cell(cellId);
  // }

  return CellRange(this, 0, totalCells()); // Simplified
}


void GridData::updateMaterialProperties(const std::vector<long>& cellIds, const int materialId,
                                        const MaterialData& materialData, const bool isInverseProblem) {
  const auto baseIndices = [](const std::vector<unsigned char>& refinement) {
    std::vector<int> indices;
    for (size_t layer = 0; layer < refinement.size(); ++layer)
      indices.insert(indices.end(), std::max<int>(1, refinement[layer]), static_cast<int>(layer));
    return indices;
  };
  const auto x = baseIndices(xRefinement_);
  const auto y = baseIndices(yRefinement_);
  const auto z = baseIndices(zRefinement_);
  for (long cellId : cellIds) {
    if (cellId < 0 || cellId >= cellPropertyCount() || x.empty() || y.empty() || z.empty())
      throw std::out_of_range("Cell index out of range");
    const auto index = static_cast<size_t>(cellId);
    const size_t plane = x.size() * y.size();
    if (index / plane >= z.size()) throw std::out_of_range("Cell index out of range");
    const int baseId = x[index % x.size()] + nx_ * (y[index / x.size() % y.size()] + ny_ * z[index / plane]);
    HydroPropertySet props = materialData.getCellProperties(baseId, materialId, isInverseProblem);
    setCellProperties(static_cast<int>(cellId), props);
  }

  // ✅ Emit signal from GridData - it owns the VTK data
  emit cellPropertiesChanged();
}

} // namespace Model
