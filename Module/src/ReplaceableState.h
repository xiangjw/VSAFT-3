#pragma once

#include "ProjectManager.h"
#include "MaterialData.h"
#include <optional>
#include <unordered_map>
#include <vector>

namespace Module {

// The one list of the Project's mesh-dependent members: what grid replace and grid-edit commit swap in, and what
// they hand back. Add a member here and in applyReplaceableState, and every path that goes through it carries it.
// Whole-Project replacement (load, New Project) is a different list: ProjectManager::replaceContents swaps every section.
// Geometry (spacing, refinement, mesh) is not part of it: the callers differ on how that is published.
struct ReplaceableState {
  std::vector<Model::HydroPropertySet> properties; // cell properties
  Model::CellPropertyMasks masks;                  // which properties are explicit overrides
  std::unordered_map<long, int> assignments;       // Material assignments
  NodeSnapshot nodes;                              // per-stress BC assignments and initial-condition overrides
  // Generated random fields. nullopt: leave the live fields alone. An empty RandomFieldState clears them.
  std::optional<Model::MaterialData::RandomFieldState> randomFields;
};

// Swaps `state` into the live Project; the cell and node members come back holding what the Project held. The
// random fields are only set. withCells false is a spacing edit, which keeps cell count, assignments, masks and
// node data: only the random fields and the cell properties they regenerate are swapped.
void applyReplaceableState(ProjectManager& manager, ReplaceableState& state, bool withCells) noexcept;

} // namespace Module
