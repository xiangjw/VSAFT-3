#include "SimulationMesh.h"
#include "MaterialData.h"
#include <unordered_set>
#include <vtkUnstructuredGrid.h>

namespace Model {

SimulationMesh::SimulationMesh(vtkUnstructuredGrid* grid, const MaterialData& materials) {
  if (!grid) return;
  std::unordered_set<int> materialIds;
  for (const auto& material : materials.getAllMaterials()) {
    if (material.id() != 0) materialIds.insert(material.id());
  }
  nodeNumbers_.resize(grid->GetNumberOfPoints());
  for (vtkIdType cell = 0; cell < grid->GetNumberOfCells(); ++cell) {
    if (!materialIds.contains(materials.getCellMaterialId(cell))) continue;
    cells_.push_back(cell);
    vtkIdType count;
    const vtkIdType* points;
    grid->GetCellPoints(cell, count, points);
    for (vtkIdType index = 0; index < count; ++index) nodeNumbers_[points[index]] = 1;
  }
  for (vtkIdType node = 0; node < static_cast<vtkIdType>(nodeNumbers_.size()); ++node) {
    if (nodeNumbers_[node] == 0) continue;
    nodes_.push_back(node);
    nodeNumbers_[node] = static_cast<vtkIdType>(nodes_.size());
  }
}

} // namespace Model
