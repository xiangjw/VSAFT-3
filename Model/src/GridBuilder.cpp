#include "GridBuilder.h"
#include <vtkUnstructuredGrid.h>
#include <vtkPoints.h>
#include <vtkHexahedron.h>
#include <vtkCellArray.h>
#include <vtkIntArray.h>
#include <vtkPointData.h>
#include <vtkCellData.h>
#include <vtkSmartPointer.h>
#include <numeric>

namespace Model {

// ========== Uniform Spacing Grid ==========

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildStructuredHexGrid(
    int nx, int ny, int nz, 
    double dx, double dy, double dz) {
    
    // Create uniform spacing vectors
    std::vector<double> xSpacing(nx, dx);
    std::vector<double> ySpacing(ny, dy);
    std::vector<double> zSpacing(nz, dz);
    
    return BuildVariableSpacingHexGrid(xSpacing, ySpacing, zSpacing, 0.0, 0.0, 0.0);
}

// ========== Variable Spacing Grid ==========

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildVariableSpacingHexGrid(
    const std::vector<double>& xSpacing,
    const std::vector<double>& ySpacing,
    const std::vector<double>& zSpacing,
    double originX,
    double originY,
    double originZ) {
    
    auto ug = vtkSmartPointer<vtkUnstructuredGrid>::New();
    auto pts = vtkSmartPointer<vtkPoints>::New();
    pts->SetDataType(VTK_DOUBLE);

    // Compute node coordinates
    std::vector<double> xCoords, yCoords, zCoords;
    ComputeCoordinates(xSpacing, originX, xCoords);
    ComputeCoordinates(ySpacing, originY, yCoords);
    ComputeCoordinates(zSpacing, originZ, zCoords);

    const int nx = static_cast<int>(xSpacing.size());
    const int ny = static_cast<int>(ySpacing.size());
    const int nz = static_cast<int>(zSpacing.size());
    const int px = nx + 1;
    const int py = ny + 1;
    const int pz = nz + 1;

    // Create points
    const vtkIdType nPoints = static_cast<vtkIdType>(px) * py * pz;
    pts->SetNumberOfPoints(nPoints);
    
    auto idx = [px, py](int i, int j, int k) -> vtkIdType {
        return static_cast<vtkIdType>(k * px * py + j * px + i);
    };

    for (int k = 0; k < pz; ++k) {
        for (int j = 0; j < py; ++j) {
            for (int i = 0; i < px; ++i) {
                pts->SetPoint(idx(i, j, k), xCoords[i], yCoords[j], zCoords[k]);
            }
        }
    }

    ug->SetPoints(pts);

    // Create cells
    for (int k = 0; k < nz; ++k) {
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                vtkIdType p0 = idx(i, j, k);
                vtkIdType p1 = idx(i + 1, j, k);
                vtkIdType p2 = idx(i + 1, j + 1, k);
                vtkIdType p3 = idx(i, j + 1, k);
                vtkIdType p4 = idx(i, j, k + 1);
                vtkIdType p5 = idx(i + 1, j, k + 1);
                vtkIdType p6 = idx(i + 1, j + 1, k + 1);
                vtkIdType p7 = idx(i, j + 1, k + 1);

                auto hex = vtkSmartPointer<vtkHexahedron>::New();
                hex->GetPointIds()->SetId(0, p0);
                hex->GetPointIds()->SetId(1, p1);
                hex->GetPointIds()->SetId(2, p2);
                hex->GetPointIds()->SetId(3, p3);
                hex->GetPointIds()->SetId(4, p4);
                hex->GetPointIds()->SetId(5, p5);
                hex->GetPointIds()->SetId(6, p6);
                hex->GetPointIds()->SetId(7, p7);

                ug->InsertNextCell(hex->GetCellType(), hex->GetPointIds());
            }
        }
    }

    // Add structured indices
    auto I = vtkSmartPointer<vtkIntArray>::New();
    I->SetName("I");
    auto J = vtkSmartPointer<vtkIntArray>::New();
    J->SetName("J");
    auto K = vtkSmartPointer<vtkIntArray>::New();
    K->SetName("K");
    
    vtkIdType cid = 0;
    I->SetNumberOfTuples(ug->GetNumberOfCells());
    J->SetNumberOfTuples(ug->GetNumberOfCells());
    K->SetNumberOfTuples(ug->GetNumberOfCells());
    
    for (int kk = 0; kk < nz; ++kk) {
        for (int jj = 0; jj < ny; ++jj) {
            for (int ii = 0; ii < nx; ++ii, ++cid) {
                I->SetValue(cid, ii);
                J->SetValue(cid, jj);
                K->SetValue(cid, kk);
            }
        }
    }
    
    ug->GetCellData()->AddArray(I);
    ug->GetCellData()->AddArray(J);
    ug->GetCellData()->AddArray(K);

    return ug;
}

// ========== Refined Grid ==========

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildRefinedHexGrid(
    const std::vector<double>& xSpacing,
    const std::vector<double>& ySpacing,
    const std::vector<double>& zSpacing,
    const std::vector<unsigned char>& xRefinement,
    const std::vector<unsigned char>& yRefinement,
    const std::vector<unsigned char>& zRefinement,
    double originX,
    double originY,
    double originZ) {
    
    auto ug = vtkSmartPointer<vtkUnstructuredGrid>::New();
    auto pts = vtkSmartPointer<vtkPoints>::New();
    pts->SetDataType(VTK_DOUBLE);

    // Compute refined node coordinates
    std::vector<double> xCoords, yCoords, zCoords;
    ComputeRefinedCoordinates(xSpacing, xRefinement, originX, xCoords);
    ComputeRefinedCoordinates(ySpacing, yRefinement, originY, yCoords);
    ComputeRefinedCoordinates(zSpacing, zRefinement, originZ, zCoords);

    const int px = static_cast<int>(xCoords.size());
    const int py = static_cast<int>(yCoords.size());
    const int pz = static_cast<int>(zCoords.size());
    const int nx = px - 1;
    const int ny = py - 1;
    const int nz = pz - 1;

    // Create points
    const vtkIdType nPoints = static_cast<vtkIdType>(px) * py * pz;
    pts->SetNumberOfPoints(nPoints);
    
    auto idx = [px, py](int i, int j, int k) -> vtkIdType {
        return static_cast<vtkIdType>(k * px * py + j * px + i);
    };

    for (int k = 0; k < pz; ++k) {
        for (int j = 0; j < py; ++j) {
            for (int i = 0; i < px; ++i) {
                pts->SetPoint(idx(i, j, k), xCoords[i], yCoords[j], zCoords[k]);
            }
        }
    }

    ug->SetPoints(pts);

    // Create cells
    for (int k = 0; k < nz; ++k) {
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                vtkIdType p0 = idx(i, j, k);
                vtkIdType p1 = idx(i + 1, j, k);
                vtkIdType p2 = idx(i + 1, j + 1, k);
                vtkIdType p3 = idx(i, j + 1, k);
                vtkIdType p4 = idx(i, j, k + 1);
                vtkIdType p5 = idx(i + 1, j, k + 1);
                vtkIdType p6 = idx(i + 1, j + 1, k + 1);
                vtkIdType p7 = idx(i, j + 1, k + 1);

                auto hex = vtkSmartPointer<vtkHexahedron>::New();
                hex->GetPointIds()->SetId(0, p0);
                hex->GetPointIds()->SetId(1, p1);
                hex->GetPointIds()->SetId(2, p2);
                hex->GetPointIds()->SetId(3, p3);
                hex->GetPointIds()->SetId(4, p4);
                hex->GetPointIds()->SetId(5, p5);
                hex->GetPointIds()->SetId(6, p6);
                hex->GetPointIds()->SetId(7, p7);

                ug->InsertNextCell(hex->GetCellType(), hex->GetPointIds());
            }
        }
    }

    // Add structured indices (for refined cells)
    auto I = vtkSmartPointer<vtkIntArray>::New();
    I->SetName("I");
    auto J = vtkSmartPointer<vtkIntArray>::New();
    J->SetName("J");
    auto K = vtkSmartPointer<vtkIntArray>::New();
    K->SetName("K");
    
    vtkIdType cid = 0;
    I->SetNumberOfTuples(ug->GetNumberOfCells());
    J->SetNumberOfTuples(ug->GetNumberOfCells());
    K->SetNumberOfTuples(ug->GetNumberOfCells());
    
    for (int kk = 0; kk < nz; ++kk) {
        for (int jj = 0; jj < ny; ++jj) {
            for (int ii = 0; ii < nx; ++ii, ++cid) {
                I->SetValue(cid, ii);
                J->SetValue(cid, jj);
                K->SetValue(cid, kk);
            }
        }
    }
    
    ug->GetCellData()->AddArray(I);
    ug->GetCellData()->AddArray(J);
    ug->GetCellData()->AddArray(K);

    return ug;
}

// ========== Helper Functions ==========

void GridBuilder::ComputeCoordinates(
    const std::vector<double>& spacing,
    double origin,
    std::vector<double>& coords) {
    
    coords.clear();
    coords.reserve(spacing.size() + 1);
    
    double cumulative = origin;
    coords.push_back(cumulative);
    
    for (double space : spacing) {
        cumulative += space;
        coords.push_back(cumulative);
    }
}

void GridBuilder::ComputeRefinedCoordinates(
    const std::vector<double>& spacing,
    const std::vector<unsigned char>& refinement,
    double origin,
    std::vector<double>& coords) {
    
    coords.clear();
    
    if (spacing.size() != refinement.size()) {
        // Fallback: no refinement
        ComputeCoordinates(spacing, origin, coords);
        return;
    }
    
    double cumulative = origin;
    coords.push_back(cumulative);
    
    for (size_t i = 0; i < spacing.size(); ++i) {
        unsigned char level = refinement[i];
        int subdivisions = (1 << level);  // 2^level subdivisions
        double subSpacing = spacing[i] / subdivisions;
        
        for (int sub = 0; sub < subdivisions; ++sub) {
            cumulative += subSpacing;
            coords.push_back(cumulative);
        }
    }
}

}  // namespace Model