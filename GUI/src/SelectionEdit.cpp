#include "SelectionEdit.h"
#include "ProjectManager.h"
#include <vector>

namespace SelectionEdit {

namespace {

Outcome fromEdit(const Module::BCEditResult result) {
  switch (result) {
    case Module::BCEditResult::Changed: return Outcome::Changed;
    case Module::BCEditResult::Unchanged: return Outcome::Unchanged;
    case Module::BCEditResult::Rejected: break;
  }
  return Outcome::Rejected;
}

} // namespace

Result editBoundaryCondition(Module::ProjectManager& pm, const std::unordered_set<long long>& picks, const int bcId,
                             const bool allLayers, const ViewDirection view, const GridLayers::Dims dims,
                             const std::function<bool(long long)>& isBoundary) {
  if (!pm.stressData().getCurrentStress()) return {Outcome::NoActiveStress, 0};
  if (picks.empty()) return {Outcome::NothingPicked, 0};

  const auto propagated = allLayers ? GridLayers::propagateNodes(picks, view, dims)
                                    : std::unordered_set<long long>{};
  const auto& targets = allLayers ? propagated : picks;
  if (targets.empty()) return {Outcome::NothingPicked, 0};

  int changedCount = 0;
  if (bcId == -1) {
    // Removal ignores the boundary test: a stale assignment on any node must stay clearable.
    const std::vector<long> nodeIds(targets.begin(), targets.end());
    const auto result = fromEdit(pm.removeNodeAssignments(nodeIds, &changedCount));
    return {result, changedCount};
  }

  std::vector<long> boundaryNodes;
  for (const auto node : targets)
    if (isBoundary(node)) boundaryNodes.push_back(static_cast<long>(node));
  if (boundaryNodes.empty()) return {Outcome::NoBoundaryNodes, 0};

  const auto result = fromEdit(pm.assignBCToNodes(bcId, boundaryNodes, &changedCount));
  return {result, changedCount};
}

Result assignMaterial(Module::ProjectManager& pm, const std::unordered_set<long>& picks, const int materialId,
                      const bool allLayers, const ViewDirection view, const GridLayers::Dims dims) {
  if (picks.empty()) return {Outcome::NothingPicked, 0};
  const auto targets = allLayers ? GridLayers::propagateCells(picks, view, dims)
                                 : std::vector<long>(picks.begin(), picks.end());
  int changedCount = 0;
  if (!pm.assignMaterialToCells(targets, materialId, &changedCount)) return {Outcome::Rejected, 0};
  return {changedCount > 0 ? Outcome::Changed : Outcome::Unchanged, changedCount};
}

} // namespace SelectionEdit
