#pragma once

#include "ModelExport.h"
#include <vtkSmartPointer.h>
#include <vtkUnstructuredGrid.h>
#include <vector>
#include <unordered_map>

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

    // ========== Grid Dimensions (Base Grid) ==========
    int nx() const { return nx_; }
    int ny() const { return ny_; }
    int nz() const { return nz_; }
    
    void setDimensions(int nx, int ny, int nz);

    // ========== Origin ==========
    double originX() const { return originX_; }
    double originY() const { return originY_; }
    double originZ() const { return originZ_; }
    
    void setOrigin(double x, double y, double z);

    // ========== Variable Spacing (Cell Sizes) ==========
    // Get spacing arrays for each direction
    const std::vector<double>& xSpacing() const { return xSpacing_; }
    const std::vector<double>& ySpacing() const { return ySpacing_; }
    const std::vector<double>& zSpacing() const { return zSpacing_; }
    
    // Set uniform spacing (simple case)
    void setUniformSpacing(double dx, double dy, double dz);
    
    // Set variable spacing (advanced case)
    void setXSpacing(const std::vector<double>& spacing);
    void setYSpacing(const std::vector<double>& spacing);
    void setZSpacing(const std::vector<double>& spacing);
    
    // ========== Refinement Information ==========
    // Refinement levels for each cell (0 = no refinement, 1+ = refined)
    const std::vector<unsigned char>& xRefinement() const { return xRefinement_; }
    const std::vector<unsigned char>& yRefinement() const { return yRefinement_; }
    const std::vector<unsigned char>& zRefinement() const { return zRefinement_; }
    
    void refineCellsInDirection(char direction, int startLayer, int endLayer, unsigned char level);
    void clearRefinement();
    int getTotalCellsWithRefinement() const;
    
    // Get mapping from old cell IDs to new cell IDs after refinement
    std::unordered_map<long, std::vector<long>> calculateCellMapping() const;

    // Apply refinement to specific cells
    void refineCell(int i, int j, int k, unsigned char level);
    
    // ========== Computed Properties ==========
    // Get coordinate arrays (accumulated spacing from origin)
    std::vector<double> getXCoordinates() const;
    std::vector<double> getYCoordinates() const;
    std::vector<double> getZCoordinates() const;
    
    // Get spacing at specific index
    double getXSpacing(int i) const;
    double getYSpacing(int j) const;
    double getZSpacing(int k) const;
    
    // Get coordinate at specific index
    double getXCoordinate(int i) const;
    double getYCoordinate(int j) const;
    double getZCoordinate(int k) const;
    
    // Minimum spacing (for visualization scaling)
    double minSpacing() const;
    
    // Total domain extent
    double extentX() const;
    double extentY() const;
    double extentZ() const;

    // ========== VTK Grid ==========
    vtkUnstructuredGrid* grid() const { return grid_.Get(); }
    void setGrid(vtkSmartPointer<vtkUnstructuredGrid> grid);

    // ========== Bounds ==========
    void getBounds(double bounds[6]) const;

    // ========== Validation ==========
    bool isValid() const;
    std::string validationMessage() const;

    // ========== Statistics ==========
    int totalCells() const;
    int totalNodes() const;
    
    // Get total refined cells (considering refinement)
    int totalRefinedCells() const;
    int totalRefinedNodes() const;
    bool exportGridFile(const std::string& filepath, std::string& errorMessage) const;
    bool exportNodeFile(const std::string& filepath, std::string& errorMessage) const;
    // Get linear cell ID for the cell containing the given point (-1 if outside bounds)
    int getCellID(double x, double y, double z) const;

    // Get linear node ID for the closest node to the given point (-1 if grid invalid)
    int getNodeID(double x, double y, double z) const;
   private:
    // Base grid dimensions
    int nx_{0};
    int ny_{0};
    int nz_{0};
    
    // Origin
    double originX_{0.0};
    double originY_{0.0};
    double originZ_{0.0};
    
    // Variable spacing for each cell
    std::vector<double> xSpacing_;  // Size of each cell in X direction
    std::vector<double> ySpacing_;  // Size of each cell in Y direction
    std::vector<double> zSpacing_;  // Size of each cell in Z direction
    
    // Refinement levels (0 = no refinement)
    std::vector<unsigned char> xRefinement_;  // Refinement level for each X cell
    std::vector<unsigned char> yRefinement_;  // Refinement level for each Y cell
    std::vector<unsigned char> zRefinement_;  // Refinement level for each Z cell
    // ========== Spatial Queries ==========
   
    
    // VTK grid representation
    vtkSmartPointer<vtkUnstructuredGrid> grid_;
    double bounds_[6]{0,0,0,0,0,0};
    
    // Helper: Update spacing arrays to match dimensions
    void updateSpacingArrays();
    
    // Helper: Compute coordinates from spacing
    void computeCoordinates(const std::vector<double>& spacing, std::vector<double>& coords) const;
    
    void initializeRefinement();
    // Helper: Find index in a direction given a coordinate
    int findIndexInDirection(double coord, double origin, const std::vector<double>& spacing) const;
};

} // namespace Model
