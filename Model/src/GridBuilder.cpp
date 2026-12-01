#include "GridBuilder.h"
#include "AxisCoordinates.h"
#include <vtkCellData.h>
#include <vtkHexahedron.h>
#include <vtkIntArray.h>
#include <vtkPoints.h>

namespace Model {

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildHexGridFromCoordinates(
    const std::vector<double>& xCoords,
    const std::vector<double>& yCoords,
    const std::vector<double>& zCoords) {
  auto grid = vtkSmartPointer<vtkUnstructuredGrid>::New();
  auto points = vtkSmartPointer<vtkPoints>::New();
  points->SetDataTypeToDouble();
  for (double z : zCoords) {
    for (double y : yCoords) {
      for (double x : xCoords) {
        points->InsertNextPoint(x, y, z);
      }
    }
  }
  grid->SetPoints(points);

  const auto rowStride = static_cast<vtkIdType>(xCoords.size());
  const auto layerStride = rowStride * static_cast<vtkIdType>(yCoords.size());
  const auto nx = rowStride - 1;
  const auto ny = static_cast<vtkIdType>(yCoords.size()) - 1;
  const auto nz = static_cast<vtkIdType>(zCoords.size()) - 1;
  for (vtkIdType layer = 0; layer < nz; ++layer) {
    for (vtkIdType row = 0; row < ny; ++row) {
      for (vtkIdType column = 0; column < nx; ++column) {
        const auto lower = column + row * rowStride + layer * layerStride;
        const auto upper = lower + layerStride;
        const vtkIdType corners[] = {
            lower, lower + 1, lower + rowStride + 1, lower + rowStride,
            upper, upper + 1, upper + rowStride + 1, upper + rowStride,
        };
        grid->InsertNextCell(VTK_HEXAHEDRON, 8, corners);
      }
    }
  }

  auto materials = vtkSmartPointer<vtkIntArray>::New();
  materials->SetName("MaterialId");
  materials->SetNumberOfComponents(1);
  materials->SetNumberOfTuples(grid->GetNumberOfCells());
  materials->FillValue(0);
  grid->GetCellData()->AddArray(materials);
  return grid;
}

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildStructuredHexGrid(
    const int nx, const int ny, const int nz, const double dx, const double dy, const double dz) {
  return BuildHexGridFromCoordinates(axisCoordinates(0.0, std::vector<double>(nx, dx)),
                                     axisCoordinates(0.0, std::vector<double>(ny, dy)),
                                     axisCoordinates(0.0, std::vector<double>(nz, dz)));
}

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildVariableSpacingHexGrid(
    const std::vector<double>& xSpacing,
    const std::vector<double>& ySpacing,
    const std::vector<double>& zSpacing,
    const double originX, const double originY, const double originZ) {
  return BuildHexGridFromCoordinates(axisCoordinates(originX, xSpacing), axisCoordinates(originY, ySpacing),
                                     axisCoordinates(originZ, zSpacing));
}

vtkSmartPointer<vtkUnstructuredGrid> GridBuilder::BuildRefinedGrid(
    const std::vector<double>& xSpacing,
    const std::vector<double>& ySpacing,
    const std::vector<double>& zSpacing,
    const std::vector<unsigned char>& xRefinement,
    const std::vector<unsigned char>& yRefinement,
    const std::vector<unsigned char>& zRefinement,
    const double originX, const double originY, const double originZ) {
  return BuildHexGridFromCoordinates(axisCoordinates(originX, xSpacing, xRefinement),
                                     axisCoordinates(originY, ySpacing, yRefinement),
                                     axisCoordinates(originZ, zSpacing, zRefinement));
}

} // namespace Model
