#pragma once

#include "ModelExport.h"
#include <vector>

namespace Model {

class GridData;
class SimulationMesh;
class WellDefinition;

// The one rule for which solver node a well sits on: the nearest node of the refined grid (a tie goes to the lower
// coordinate), numbered as the SimulationMesh numbers it (X changing fastest, 1-based).
// Holds a reference to `mesh`: it must not outlive it.
class MODEL_EXPORT WellNodeMap {
public:
  WellNodeMap(const GridData& grid, const SimulationMesh& mesh);

  // 0 when the well lies outside the grid on any axis, or its node is not part of the mesh.
  long long solverNode(const WellDefinition& well) const;

private:
  std::vector<double> xs_, ys_, zs_;
  const SimulationMesh& mesh_;
};

} // namespace Model
