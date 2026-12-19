#pragma once

#include "ModelExport.h"
#include <vtkSmartPointer.h>
#include <vtkUnstructuredGrid.h>
#include <cassert>
#include <vector>
#include <unordered_map>
#include <map>
#include <bitset>
#include "HydroProperties.h"
#include "MaterialData.h"
#include "BaseCellMap.h"
#include "InitialConditionData.h"

namespace Model {

class SimulationMesh;

using CellPropertyMask = std::bitset<HYDRO_PROPERTY_COUNT>;
using CellPropertyMasks = std::unordered_map<long, CellPropertyMask>;

/**
 * @brief Pure data class for grid information
 * Contains only data, no business logic
 * Supports variable spacing and multi-level refinement
 */
class MODEL_EXPORT GridData : public QObject {
  Q_OBJECT

public:
  GridData();
  ~GridData() override = default;

  // ========== Initialization ==========
  void initialize(int nx, int ny, int nz, double dx, double dy, double dz);
  void initialize(int nx, int ny, int nz,
                  const std::vector<double>& dx,
                  const std::vector<double>& dy,
                  const std::vector<double>& dz);

  bool isInitialized() const { return initialized_; }
  void clear();

  // ========== Grid Dimensions (Base Grid) ==========
  int nx() const { return nx_; }
  int ny() const { return ny_; }
  int nz() const { return nz_; }
  int totalCells() const { return nx_ * ny_ * nz_; }

  // Short-name aliases
  int getNX() const { return nx_; }
  int getNY() const { return ny_; }
  int getNZ() const { return nz_; }
  int getTotalCells() const { return totalCells(); }

  void setDimensions(int nx, int ny, int nz);

  // ========== Origin ==========
  double originX() const { return originX_; }
  double originY() const { return originY_; }
  double originZ() const { return originZ_; }

  void setOrigin(double x, double y, double z);

  // ========== Per-axis access ==========
  // Axis index 0, 1, 2 is X, Y, Z. axisIndex turns a direction letter into it, or -1 for anything else.
  static int axisIndex(const char direction) { return direction == 'X' ? 0 : direction == 'Y' ? 1 : direction == 'Z' ? 2 : -1; }
  double origin(const int axis) const {
    assert(axis >= 0 && axis < 3);
    return axis == 0 ? originX_ : axis == 1 ? originY_ : originZ_;
  }
  const std::vector<double>& spacing(const int axis) const {
    assert(axis >= 0 && axis < 3);
    return axis == 0 ? xSpacing_ : axis == 1 ? ySpacing_ : zSpacing_;
  }
  const std::vector<unsigned char>& refinement(const int axis) const {
    assert(axis >= 0 && axis < 3);
    return axis == 0 ? xRefinement_ : axis == 1 ? yRefinement_ : zRefinement_;
  }

  // ========== Variable Spacing (Cell Sizes) ==========
  const std::vector<double>& xSpacing() const { return xSpacing_; }
  const std::vector<double>& ySpacing() const { return ySpacing_; }
  const std::vector<double>& zSpacing() const { return zSpacing_; }
  /** The base grid (ignoring refinement) as the random fields see it. */
  MaterialData::FieldGrid fieldGrid() const {
    return MaterialData::fieldGridFor(nx_, ny_, nz_, xSpacing_, ySpacing_, zSpacing_);
  }

  // Short-name aliases
  std::vector<double> getDX() const { return xSpacing_; }
  std::vector<double> getDY() const { return ySpacing_; }
  std::vector<double> getDZ() const { return zSpacing_; }

  void setUniformSpacing(double dx, double dy, double dz);
  void setXSpacing(const std::vector<double>& spacing);
  void setYSpacing(const std::vector<double>& spacing);
  void setZSpacing(const std::vector<double>& spacing);

  // ========== Refinement Information ==========
  const std::vector<unsigned char>& xRefinement() const { return xRefinement_; }
  const std::vector<unsigned char>& yRefinement() const { return yRefinement_; }
  const std::vector<unsigned char>& zRefinement() const { return zRefinement_; }
  // Maps a cell of the current (refined) grid to its base cell. Built per call from the refinement levels.
  BaseCellMap baseCellMap() const;

  void refineCellsInDirection(char direction, int startLayer, int endLayer, unsigned char level);
  void clearRefinement();
  int getTotalCellsWithRefinement() const;
  // Cell counts of the built (refined) grid along each axis; equal nx/ny/nz when nothing is refined.
  int refinedNx() const;
  int refinedNy() const;
  int refinedNz() const;
  static std::unordered_map<long, std::vector<long>> calculateCellMapping();
  void refineCell(int i, int j, int k, unsigned char level);


  void updateSpacing(char direction, const std::vector<double>& spacing);

  // ========== Computed Properties ==========
  std::vector<double> getXCoordinates() const;
  std::vector<double> getYCoordinates() const;
  std::vector<double> getZCoordinates() const;

  double getXSpacing(int i) const;
  double getYSpacing(int j) const;
  double getZSpacing(int k) const;

  double getXCoordinate(int i) const;
  double getYCoordinate(int j) const;
  double getZCoordinate(int k) const;

  double minSpacing() const;

  double extentX() const;
  double extentY() const;
  double extentZ() const;

  // ========== Property Assignment ==========
  void setCellProperty(int cellIndex, HydroProperty property, double value);
  double getCellProperty(int cellIndex, HydroProperty property) const;
  HydroPropertySet getCellProperties(int cellIndex) const;
  void setCellProperties(int cellIndex, const HydroPropertySet& properties);
  // Writes a cell's values and its explicit-override mask together; the mask is only written once the values are.
  void setCell(int cellIndex, const HydroPropertySet& properties, CellPropertyMask mask);
  CellPropertyMask cellPropertyMask(long cellIndex) const {
    const auto found = cellPropertyMasks_.find(cellIndex);
    return found == cellPropertyMasks_.end() ? CellPropertyMask{} : found->second;
  }
  void setCellPropertyMask(long cellIndex, CellPropertyMask mask) {
    if (mask.any()) cellPropertyMasks_[cellIndex] = mask;
    else cellPropertyMasks_.erase(cellIndex);
  }
  const CellPropertyMasks& cellPropertyMasks() const { return cellPropertyMasks_; }
  void swapCellPropertyMasks(CellPropertyMasks& masks) noexcept { cellPropertyMasks_.swap(masks); }
  // Property storage holds one entry per cell of the built grid (refined count, not the base nx*ny*nz).
  int cellPropertyCount() const { return static_cast<int>(cellProperties_.size()); }
  // Keeps the leading entries; new entries are default-valued.
  void resizeCellProperties(int count) { cellProperties_.resize(count); }
  const std::vector<HydroPropertySet>& cellProperties() const { return cellProperties_; }
  void swapCellProperties(std::vector<HydroPropertySet>& properties) noexcept {
    cellProperties_.swap(properties);
  }

  // ========== Coordinate Conversion ==========
  int getIndex(int i, int j, int k) const;
  void getIJK(int cellIndex, int& i, int& j, int& k) const;

  // ========== VTK Grid ==========
  vtkUnstructuredGrid* grid() const { return grid_.Get(); }
  void setGrid(const vtkSmartPointer<vtkUnstructuredGrid>& grid);
  // Commits geometry already built and validated by the caller.
  void applyGridGeometry(std::vector<double> spacing[3], std::vector<unsigned char> refinement[3],
                         const vtkSmartPointer<vtkUnstructuredGrid>& grid) noexcept;
  void swapData(GridData& other) noexcept;

  // ========== Bounds ==========
  void getBounds(double bounds[6]) const;

  // ========== Validation ==========
  bool isValid() const;
  std::string validationMessage() const;

  // ========== Statistics ==========
  int totalNodes() const; // base grid, before refinement
  int totalRefinedCells() const;
  int totalRefinedNodes() const; // nodes of the refined grid: the ids node-indexed data (BC, IC) can use

  // ========== Export ==========
  bool exportGridFile(const std::string& filepath, std::string& errorMessage,
                      const SimulationMesh* mesh = nullptr) const;
  // One row per node: id x y z initialHead initialConcentration 0 (the solver's node.dat).
  bool exportNodeFile(const std::string& filepath, const InitialConditionData& initial,
                      std::string& errorMessage, const SimulationMesh* mesh = nullptr) const;

  // ========== Spatial Queries ==========
  int getCellID(double x, double y, double z) const;
  int getNodeID(double x, double y, double z) const;

private:
  // Initialization state
  bool initialized_{false};

  // Base grid dimensions
  int nx_{0};
  int ny_{0};
  int nz_{0};

  // Origin
  double originX_{0.0};
  double originY_{0.0};
  double originZ_{0.0};

  // Cell data: hydraulic properties for each cell
  std::vector<HydroPropertySet> cellProperties_;
  CellPropertyMasks cellPropertyMasks_;

  // Variable spacing for each cell
  std::vector<double> xSpacing_;
  std::vector<double> ySpacing_;
  std::vector<double> zSpacing_;

  // Refinement levels
  std::vector<unsigned char> xRefinement_;
  std::vector<unsigned char> yRefinement_;
  std::vector<unsigned char> zRefinement_;

  // VTK grid representation
  vtkSmartPointer<vtkUnstructuredGrid> grid_;

  // Helper methods
  void updateSpacingArrays();
  static void computeCoordinates(const std::vector<double>& spacing, std::vector<double>& coords);
  void initializeRefinement();
  static int findIndexInDirection(double coord, double origin, const std::vector<double>& spacing);

signals:
  void cellPropertiesChanged();
};

} // namespace Model
