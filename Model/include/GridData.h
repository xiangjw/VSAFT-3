#pragma once

#include "ModelExport.h"
#include <vtkSmartPointer.h>
#include <vtkUnstructuredGrid.h>
#include <vector>
#include <unordered_map>
#include <map>

#include "HydroProperties.h"

namespace Model {

/**
 * @brief Pure data class for grid information
 * Contains only data, no business logic
 * Supports variable spacing and multi-level refinement
 */
class MODEL_EXPORT GridData {
public:
  GridData();
  ~GridData() = default;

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
  
  // Aliases for compatibility with PropertyAssignment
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

  // ========== Variable Spacing (Cell Sizes) ==========
  const std::vector<double>& xSpacing() const { return xSpacing_; }
  const std::vector<double>& ySpacing() const { return ySpacing_; }
  const std::vector<double>& zSpacing() const { return zSpacing_; }
  
  // Aliases for compatibility with PropertyAssignment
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

  void refineCellsInDirection(char direction, int startLayer, int endLayer, unsigned char level);
  void clearRefinement();
  int getTotalCellsWithRefinement() const;
  std::unordered_map<long, std::vector<long>> calculateCellMapping() const;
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

  // ========== Material Assignment ==========
  void setCellMaterial(int cellIndex, int materialId);
  int getCellMaterial(int cellIndex) const;
  const std::vector<int>& getCellMaterialAssignments() const { return cellMaterials_; }
  std::vector<int> getCellsWithMaterial(int materialId) const;

  // ========== Property Assignment ==========
  void setCellProperty(int cellIndex, HydroProperty property, double value);
  double getCellProperty(int cellIndex, HydroProperty property) const;
  HydroPropertySet getCellProperties(int cellIndex) const;
  void setCellProperties(int cellIndex, const HydroPropertySet& properties);
  
  // ========== Coordinate Conversion ==========
  int getIndex(int i, int j, int k) const;
  void getIJK(int cellIndex, int& i, int& j, int& k) const;

  // ========== VTK Grid ==========
  vtkUnstructuredGrid* grid() const { return grid_.Get(); }
  void setGrid(vtkSmartPointer<vtkUnstructuredGrid> grid);

  // ========== Bounds ==========
  void getBounds(double bounds[6]) const;

  // ========== Validation ==========
  bool isValid() const;
  std::string validationMessage() const;

  // ========== Statistics ==========
  int totalNodes() const;
  int totalRefinedCells() const;
  int totalRefinedNodes() const;

  // ========== Export ==========
  bool exportGridFile(const std::string& filepath, std::string& errorMessage) const;
  bool exportNodeFile(const std::string& filepath, std::string& errorMessage) const;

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

  // Cell data: material ID for each cell
  std::vector<int> cellMaterials_;

  // Cell data: hydraulic properties for each cell
  std::vector<HydroPropertySet> cellProperties_;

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
  double bounds_[6]{0, 0, 0, 0, 0, 0};

  // Cache: material ID -> list of cell indices
  mutable std::map<int, std::vector<int>> materialToCells_;
  mutable bool cacheValid_{false};

  // Helper methods
  void updateSpacingArrays();
  void computeCoordinates(const std::vector<double>& spacing, std::vector<double>& coords) const;
  void initializeRefinement();
  int findIndexInDirection(double coord, double origin, const std::vector<double>& spacing) const;
  
  void rebuildCache() const;
  void invalidateCache();
};

} // namespace Model