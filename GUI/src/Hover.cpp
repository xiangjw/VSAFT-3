#include "Hover.h"

#include <limits>
#include <vtkDataSet.h>

#include "BoundaryConditionData.h"
#include "Stress.h"

namespace Hover {

QString wellTypeLabel(const Model::Stress* stress, const int wellId) {
  if (!stress) return "No Active Stress";

  const Model::WellStressAssignment* assignment = stress->getWellAssignment(wellId);
  if (!assignment || !assignment->isActive()) return "Not Assigned";
  if (assignment->hasPumping() && assignment->isMonitoring()) return "Pumping & Monitoring";
  if (assignment->hasPumping()) return "Pumping";
  if (assignment->isMonitoring()) return "Monitoring";
  return "Inactive";
}

QString bcTypeLabel(const Model::BoundaryCondition* bc) {
  if (!bc) return "Unknown";
  switch (bc->getType()) {
    case Model::BCType::Head: return "Head";
    case Model::BCType::Flux: return "Flux";
    case Model::BCType::Concentration: return "Concentration";
    case Model::BCType::ConcFlux: return "Concentration Flux";
    case Model::BCType::HeadConc: return "Head & Concentration";
    case Model::BCType::FluxConc: return "Flux & Concentration";
    default: return "Unknown";
  }
}

std::optional<BCNodeHit> closestBCNode(const std::map<long, int>& assignments, vtkDataSet* grid, const double pos[3],
                                       const std::map<int, bool>& visibility) {
  std::optional<BCNodeHit> best;
  double minDist = std::numeric_limits<double>::max();

  for (const auto& [nodeId, bcId] : assignments) {
    const auto visIt = visibility.find(bcId);
    if (visIt != visibility.end() && !visIt->second) continue;  // hidden BC
    if (nodeId >= grid->GetNumberOfPoints()) continue;

    double p[3];
    grid->GetPoint(nodeId, p);
    const double dx = p[0] - pos[0], dy = p[1] - pos[1], dz = p[2] - pos[2];
    const double dist = dx * dx + dy * dy + dz * dz;
    if (dist < minDist) {
      minDist = dist;
      best = BCNodeHit{nodeId, bcId};
    }
  }
  return best;
}

}  // namespace Hover
