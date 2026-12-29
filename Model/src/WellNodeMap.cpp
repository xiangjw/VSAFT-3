#include "WellNodeMap.h"
#include "AxisCoordinates.h"
#include "GridData.h"
#include "SimulationMesh.h"
#include "WellDefinition.h"
#include <algorithm>

namespace Model {

namespace {

// Index of the coordinate nearest `value`, or -1 when `value` is outside [front, back].
qsizetype nearest(const std::vector<double>& coords, const double value) {
  if (!(value >= coords.front() && value <= coords.back())) return -1;
  const auto hi = std::lower_bound(coords.begin(), coords.end(), value);
  if (hi != coords.begin() && value - *(hi - 1) <= *hi - value) return hi - coords.begin() - 1;
  return hi - coords.begin();
}

} // namespace

WellNodeMap::WellNodeMap(const GridData& grid, const SimulationMesh& mesh)
    : xs_(axisCoordinates(grid.originX(), grid.xSpacing(), grid.xRefinement())),
      ys_(axisCoordinates(grid.originY(), grid.ySpacing(), grid.yRefinement())),
      zs_(axisCoordinates(grid.originZ(), grid.zSpacing(), grid.zRefinement())), mesh_(mesh) {}

long long WellNodeMap::solverNode(const WellDefinition& well) const {
  const auto i = nearest(xs_, well.x());
  const auto j = nearest(ys_, well.y());
  const auto k = nearest(zs_, well.z());
  if (i < 0 || j < 0 || k < 0) return 0;
  return mesh_.nodeNumber(i + std::ssize(xs_) * (j + std::ssize(ys_) * k));
}

} // namespace Model
