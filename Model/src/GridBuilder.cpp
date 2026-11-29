#include "GridBuilder.h"
#include "AxisCoordinates.h"
#include <vtkPoints.h>
#include <vtkCellArray.h>
#include <vtkHexahedron.h>
#include <vtkCellData.h>
#include <vtkIntArray.h>

namespace Model {

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildStructuredHexGrid(
    const int nx, const int ny, const int nz, const double dx, const double dy, const double dz) {

  auto grid = vtkSmartPointer<vtkUnstructuredGrid>::New();
  auto points = vtkSmartPointer<vtkPoints>::New();
  points->SetDataTypeToDouble(); // the coordinates are accumulated in double: single precision would merge close layers

  const auto xCoords = axisCoordinates(0.0, std::vector<double>(nx, dx));
  const auto yCoords = axisCoordinates(0.0, std::vector<double>(ny, dy));
  const auto zCoords = axisCoordinates(0.0, std::vector<double>(nz, dz));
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
    matId->SetValue(i, 0); // Set to "Not Used" material
  }

  cd->AddArray(matId);

  return grid;
}

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildVariableSpacingHexGrid(
    const std::vector<double>& xSpacing,
    const std::vector<double>& ySpacing,
    const std::vector<double>& zSpacing,
    const double originX, const double originY, const double originZ) {

  auto grid = vtkSmartPointer<vtkUnstructuredGrid>::New();
  auto points = vtkSmartPointer<vtkPoints>::New();
  points->SetDataTypeToDouble(); // the coordinates are accumulated in double: single precision would merge close layers

  const auto xCoords = axisCoordinates(originX, xSpacing);
  const auto yCoords = axisCoordinates(originY, ySpacing);
  const auto zCoords = axisCoordinates(originZ, zSpacing);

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
    matId->SetValue(i, 0); // Set to "Not Used" material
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
    const double originX, const double originY, const double originZ) {

  auto grid = vtkSmartPointer<vtkUnstructuredGrid>::New();
  auto points = vtkSmartPointer<vtkPoints>::New();
  points->SetDataTypeToDouble(); // the coordinates are accumulated in double: single precision would merge close layers

  const auto xCoords = axisCoordinates(originX, xSpacing, xRefinement);
  const auto yCoords = axisCoordinates(originY, ySpacing, yRefinement);
  const auto zCoords = axisCoordinates(originZ, zSpacing, zRefinement);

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
    matId->SetValue(i, 0); // Set to "Not Used" material
  }

  cd->AddArray(matId);

  return grid;
}

} // namespace Model