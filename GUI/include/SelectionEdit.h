#pragma once

#include "GridLayers.h"
#include <functional>
#include <unordered_set>

namespace Module { class ProjectManager; }

// Pick-to-write rules for boundary conditions and materials: stress guard, layer propagation, boundary filter, write.
namespace SelectionEdit {

enum class Outcome { NoActiveStress, NothingPicked, NoBoundaryNodes, Rejected, Unchanged, Changed };

struct Result {
  Outcome outcome{Outcome::NothingPicked};
  int count{0};
  // Changed and Unchanged consume the picks; the others leave them for the user to correct.
  bool clearsPicks() const { return outcome == Outcome::Changed || outcome == Outcome::Unchanged; }
};

// bcId -1 removes. isBoundary decides which targets an assignment may touch; removal ignores it.
Result editBoundaryCondition(Module::ProjectManager& pm, const std::unordered_set<long long>& picks, int bcId,
                             bool allLayers, ViewDirection view, GridLayers::Dims dims,
                             const std::function<bool(long long)>& isBoundary);

// Assigns a material to the picked cells (materialId 0 is "Not Used"). Only NothingPicked, Rejected,
// Unchanged and Changed occur.
Result assignMaterial(Module::ProjectManager& pm, const std::unordered_set<long>& picks, int materialId,
                      bool allLayers, ViewDirection view, GridLayers::Dims dims);

} // namespace SelectionEdit
