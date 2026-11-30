#pragma once

#include <numeric>
#include <vtkCellData.h>
#include <vtkDataSet.h>
#include <vtkIdTypeArray.h>
#include <vtkPointData.h>
#include <vtkSmartPointer.h>

namespace VisibleGridIdentity {

inline bool hasVisibility(vtkDataSet* grid, const char* name) {
  auto* array = grid->GetCellData()->GetArray(name);
  return array && array->GetNumberOfTuples() == grid->GetNumberOfCells();
}

class CellVisibility {
public:
  explicit CellVisibility(vtkDataSet* grid)
      : material_(hasVisibility(grid, "CellVisibility") ? grid->GetCellData()->GetArray("CellVisibility") : nullptr),
        layer_(hasVisibility(grid, "LayerVisibility") ? grid->GetCellData()->GetArray("LayerVisibility") : nullptr) {}

  bool contains(vtkIdType cellId) const {
    return (!material_ || material_->GetComponent(cellId, 0) == 1) &&
           (!layer_ || layer_->GetComponent(cellId, 0) == 1);
  }

private:
  vtkDataArray* material_;
  vtkDataArray* layer_;
};

inline void tag(vtkDataSet* grid) {
  auto fill = [](vtkDataSetAttributes* attributes, const char* name, vtkIdType count) {
    auto* existing = attributes->GetArray(name);
    if (existing && existing->GetNumberOfTuples() == count) return;
    auto ids = vtkSmartPointer<vtkIdTypeArray>::New();
    ids->SetName(name);
    ids->SetNumberOfTuples(count);
    if (count > 0) std::iota(ids->GetPointer(0), ids->GetPointer(0) + count, vtkIdType{0});
    attributes->AddArray(ids);
  };
  fill(grid->GetCellData(), "FullGridCellIds", grid->GetNumberOfCells());
  fill(grid->GetPointData(), "FullGridPointIds", grid->GetNumberOfPoints());
}

inline void untag(vtkDataSet* grid) {
  grid->GetCellData()->RemoveArray("FullGridCellIds");
  grid->GetPointData()->RemoveArray("FullGridPointIds");
}

inline vtkIdTypeArray* pointIds(vtkDataSet* surface) {
  if (!surface) return nullptr;
  auto* points = surface->GetPointData();
  auto* full = vtkIdTypeArray::SafeDownCast(points->GetArray("FullGridPointIds"));
  return full ? full : vtkIdTypeArray::SafeDownCast(points->GetArray("vtkOriginalPointIds"));
}

inline long cellId(vtkDataSet* surface, long surfaceCellId) {
  if (!surface) return surfaceCellId;
  auto* cells = surface->GetCellData();
  auto* ids = cells->GetArray("FullGridCellIds");
  if (!ids) ids = cells->GetArray("vtkOriginalCellIds");
  return ids ? static_cast<long>(ids->GetComponent(surfaceCellId, 0)) : surfaceCellId;
}

}
