#include "GridBuilder.h"
#include <vtkPoints.h>
#include <vtkCellArray.h>
#include <vtkHexahedron.h>
#include <vtkCellData.h>
#include <vtkIntArray.h>

namespace Model {

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildStructuredHexGrid(
    int nx, int ny, int nz, double dx, double dy, double dz) {
    
    auto grid = vtkSmartPointer<vtkUnstructuredGrid>::New();
    auto points = vtkSmartPointer<vtkPoints>::New();

    // Create points
    for (int k = 0; k <= nz; ++k) {
        for (int j = 0; j <= ny; ++j) {
            for (int i = 0; i <= nx; ++i) {
                points->InsertNextPoint(i * dx, j * dy, k * dz);
            }
        }
    }
    grid->SetPoints(points);

    // Create cells
    for (int k = 0; k < nz; ++k) {
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                auto hex = vtkSmartPointer<vtkHexahedron>::New();
                
                int n0 = i + j * (nx + 1) + k * (nx + 1) * (ny + 1);
                int n1 = n0 + 1;
                int n2 = n0 + (nx + 1);
                int n3 = n2 + 1;
                int n4 = n0 + (nx + 1) * (ny + 1);
                int n5 = n4 + 1;
                int n6 = n4 + (nx + 1);
                int n7 = n6 + 1;

                hex->GetPointIds()->SetId(0, n0);
                hex->GetPointIds()->SetId(1, n1);
                hex->GetPointIds()->SetId(2, n3);
                hex->GetPointIds()->SetId(3, n2);
                hex->GetPointIds()->SetId(4, n4);
                hex->GetPointIds()->SetId(5, n5);
                hex->GetPointIds()->SetId(6, n7);
                hex->GetPointIds()->SetId(7, n6);

                grid->InsertNextCell(hex->GetCellType(), hex->GetPointIds());
            }
        }
    }

    // Initialize all cells with "Not Used" material (ID 0)
    auto cd = grid->GetCellData();
    auto matId = vtkSmartPointer<vtkIntArray>::New();
    matId->SetName("MaterialId");
    matId->SetNumberOfComponents(1);
    matId->SetNumberOfTuples(grid->GetNumberOfCells());
    
    for (vtkIdType i = 0; i < grid->GetNumberOfCells(); ++i) {
        matId->SetValue(i, 0);  // Set to "Not Used" material
    }
    
    cd->AddArray(matId);

    return grid;
}

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildVariableSpacingHexGrid(
    const std::vector<double>& xSpacing,
    const std::vector<double>& ySpacing,
    const std::vector<double>& zSpacing,
    double originX, double originY, double originZ) {
    
    auto grid = vtkSmartPointer<vtkUnstructuredGrid>::New();
    auto points = vtkSmartPointer<vtkPoints>::New();

    // Calculate cumulative coordinates
    std::vector<double> xCoords, yCoords, zCoords;
    
    double x = originX;
    xCoords.push_back(x);
    for (double dx : xSpacing) {
        x += dx;
        xCoords.push_back(x);
    }
    
    double y = originY;
    yCoords.push_back(y);
    for (double dy : ySpacing) {
        y += dy;
        yCoords.push_back(y);
    }
    
    double z = originZ;
    zCoords.push_back(z);
    for (double dz : zSpacing) {
        z += dz;
        zCoords.push_back(z);
    }
    
    int nx = static_cast<int>(xSpacing.size());
    int ny = static_cast<int>(ySpacing.size());
    int nz = static_cast<int>(zSpacing.size());

    // Create points
    for (int k = 0; k <= nz; ++k) {
        for (int j = 0; j <= ny; ++j) {
            for (int i = 0; i <= nx; ++i) {
                points->InsertNextPoint(xCoords[i], yCoords[j], zCoords[k]);
            }
        }
    }
    grid->SetPoints(points);

    // Create cells
    for (int k = 0; k < nz; ++k) {
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                auto hex = vtkSmartPointer<vtkHexahedron>::New();
                
                int n0 = i + j * (nx + 1) + k * (nx + 1) * (ny + 1);
                int n1 = n0 + 1;
                int n2 = n0 + (nx + 1);
                int n3 = n2 + 1;
                int n4 = n0 + (nx + 1) * (ny + 1);
                int n5 = n4 + 1;
                int n6 = n4 + (nx + 1);
                int n7 = n6 + 1;

                hex->GetPointIds()->SetId(0, n0);
                hex->GetPointIds()->SetId(1, n1);
                hex->GetPointIds()->SetId(2, n3);
                hex->GetPointIds()->SetId(3, n2);
                hex->GetPointIds()->SetId(4, n4);
                hex->GetPointIds()->SetId(5, n5);
                hex->GetPointIds()->SetId(6, n7);
                hex->GetPointIds()->SetId(7, n6);

                grid->InsertNextCell(hex->GetCellType(), hex->GetPointIds());
            }
        }
    }

    // Initialize all cells with "Not Used" material (ID 0)
    auto cd = grid->GetCellData();
    auto matId = vtkSmartPointer<vtkIntArray>::New();
    matId->SetName("MaterialId");
    matId->SetNumberOfComponents(1);
    matId->SetNumberOfTuples(grid->GetNumberOfCells());
    
    for (vtkIdType i = 0; i < grid->GetNumberOfCells(); ++i) {
        matId->SetValue(i, 0);  // Set to "Not Used" material
    }
    
    cd->AddArray(matId);

    return grid;
}

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildRefinedGrid(
    const std::vector<double>& xSpacing,
    const std::vector<double>& ySpacing,
    const std::vector<double>& zSpacing,
    const std::vector<unsigned char>& xRefinement,
    const std::vector<unsigned char>& yRefinement,
    const std::vector<unsigned char>& zRefinement,
    double originX, double originY, double originZ) {
    
    auto grid = vtkSmartPointer<vtkUnstructuredGrid>::New();
    auto points = vtkSmartPointer<vtkPoints>::New();
    
    // Calculate refined coordinates for each direction
    std::vector<double> xCoords, yCoords, zCoords;
    
    // X direction with refinement
    double x = originX;
    xCoords.push_back(x);
    for (size_t i = 0; i < xSpacing.size(); ++i) {
        unsigned char level = xRefinement[i];
        int subdivisions = (level == 0) ? 1 : level;  // ✅ Direct subdivision count
        double subDx = xSpacing[i] / subdivisions;
        
        for (int sub = 0; sub < subdivisions; ++sub) {
            x += subDx;
            xCoords.push_back(x);
        }
    }
    
    // Y direction with refinement
    double y = originY;
    yCoords.push_back(y);
    for (size_t j = 0; j < ySpacing.size(); ++j) {
        unsigned char level = yRefinement[j];
        int subdivisions = (level == 0) ? 1 : level;  // ✅ Direct subdivision count
        double subDy = ySpacing[j] / subdivisions;
        
        for (int sub = 0; sub < subdivisions; ++sub) {
            y += subDy;
            yCoords.push_back(y);
        }
    }
    
    // Z direction with refinement
    double z = originZ;
    zCoords.push_back(z);
    for (size_t k = 0; k < zSpacing.size(); ++k) {
        unsigned char level = zRefinement[k];
        int subdivisions = (level == 0) ? 1 : level;  // ✅ Direct subdivision count
        double subDz = zSpacing[k] / subdivisions;
        
        for (int sub = 0; sub < subdivisions; ++sub) {
            z += subDz;
            zCoords.push_back(z);
        }
    }
    
    int nx = static_cast<int>(xCoords.size()) - 1;
    int ny = static_cast<int>(yCoords.size()) - 1;
    int nz = static_cast<int>(zCoords.size()) - 1;
    
    // Create points
    for (int k = 0; k <= nz; ++k) {
        for (int j = 0; j <= ny; ++j) {
            for (int i = 0; i <= nx; ++i) {
                points->InsertNextPoint(xCoords[i], yCoords[j], zCoords[k]);
            }
        }
    }
    grid->SetPoints(points);
    
    // Create cells
    for (int k = 0; k < nz; ++k) {
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                auto hex = vtkSmartPointer<vtkHexahedron>::New();
                
                int n0 = i + j * (nx + 1) + k * (nx + 1) * (ny + 1);
                int n1 = n0 + 1;
                int n2 = n0 + (nx + 1);
                int n3 = n2 + 1;
                int n4 = n0 + (nx + 1) * (ny + 1);
                int n5 = n4 + 1;
                int n6 = n4 + (nx + 1);
                int n7 = n6 + 1;

                hex->GetPointIds()->SetId(0, n0);
                hex->GetPointIds()->SetId(1, n1);
                hex->GetPointIds()->SetId(2, n3);
                hex->GetPointIds()->SetId(3, n2);
                hex->GetPointIds()->SetId(4, n4);
                hex->GetPointIds()->SetId(5, n5);
                hex->GetPointIds()->SetId(6, n7);
                hex->GetPointIds()->SetId(7, n6);

                grid->InsertNextCell(hex->GetCellType(), hex->GetPointIds());
            }
        }
    }
    
    // Initialize all cells with "Not Used" material (ID 0)
    auto cd = grid->GetCellData();
    auto matId = vtkSmartPointer<vtkIntArray>::New();
    matId->SetName("MaterialId");
    matId->SetNumberOfComponents(1);
    matId->SetNumberOfTuples(grid->GetNumberOfCells());
    
    for (vtkIdType i = 0; i < grid->GetNumberOfCells(); ++i) {
        matId->SetValue(i, 0);  // Set to "Not Used" material
    }
    
    cd->AddArray(matId);
    
    return grid;
}

} // namespace Model