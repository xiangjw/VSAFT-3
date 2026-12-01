#pragma once

#include "ModelExport.h"
#include <vtkType.h>
#include <vector>

class vtkUnstructuredGrid;

namespace Model {

class MaterialData;

class MODEL_EXPORT SimulationMesh {
public:
  SimulationMesh(vtkUnstructuredGrid* grid, const MaterialData& materials);

  const std::vector<vtkIdType>& cells() const { return cells_; }
  const std::vector<vtkIdType>& nodes() const { return nodes_; }
  vtkIdType nodeNumber(vtkIdType originalId) const {
    return originalId >= 0 && originalId < static_cast<vtkIdType>(nodeNumbers_.size())
        ? nodeNumbers_[originalId] : 0;
  }

private:
  std::vector<vtkIdType> cells_, nodes_, nodeNumbers_;
};

} // namespace Model
