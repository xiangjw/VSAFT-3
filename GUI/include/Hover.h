#pragma once

#include <QString>
#include <map>
#include <optional>

class vtkDataSet;

namespace Model {
class Stress;
class BoundaryCondition;
}  // namespace Model

/** What the status line says about the thing under the mouse. No widgets, no picking. */
namespace Hover {

/** "Pumping", "Monitoring", ... for a well in `stress`; "No Active Stress" when `stress` is null. */
QString wellTypeLabel(const Model::Stress* stress, int wellId);

/** "Head", "Flux", ... for a BC; "Unknown" when `bc` is null. */
QString bcTypeLabel(const Model::BoundaryCondition* bc);

struct BCNodeHit {
  long nodeId;
  int bcId;
};

/**
 * The BC node of `assignments` (node id to BC id) nearest to `pos`, skipping BCs hidden in `visibility`
 * and node ids outside `grid`. Empty when none qualifies.
 */
std::optional<BCNodeHit> closestBCNode(const std::map<long, int>& assignments, vtkDataSet* grid, const double pos[3],
                                       const std::map<int, bool>& visibility);

}  // namespace Hover
