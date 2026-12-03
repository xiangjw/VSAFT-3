#pragma once

// Test-only shorthands over the one production grid-axis edit, ProjectManager::applyDisplayedAxisEdit.
// Here a level of 1 means "leave the layer as it is", which the displayed editor expresses as the layer's
// current subdivision count.

#include "ProjectManager.h"
#include <algorithm>
#include <vector>

namespace GridAxisEdit {

inline bool apply(Module::ProjectManager& pm, const char direction, const std::vector<double>& spacing,
                  const std::vector<unsigned char>& levels) {
  const auto& grid = pm.gridData();
  if (!grid.isInitialized() || (direction != 'X' && direction != 'Y' && direction != 'Z')) return false;
  const auto& stored = direction == 'X' ? grid.xRefinement() : direction == 'Y' ? grid.yRefinement() : grid.zRefinement();
  std::vector<int> subdivisions(levels.begin(), levels.end());
  for (size_t layer = 0; layer < subdivisions.size() && layer < stored.size(); ++layer) {
    if (subdivisions[layer] == 1) subdivisions[layer] = std::max<int>(1, stored[layer]);
  }
  return pm.applyDisplayedAxisEdit(direction, spacing, subdivisions).accepted();
}

inline bool setSpacing(Module::ProjectManager& pm, const char direction, const std::vector<double>& spacing) {
  return apply(pm, direction, spacing, std::vector<unsigned char>(spacing.size(), 1));
}

inline bool refine(Module::ProjectManager& pm, const char direction, const int start, const int end,
                   const unsigned char level) {
  const auto& grid = pm.gridData();
  if (!grid.isInitialized() || (direction != 'X' && direction != 'Y' && direction != 'Z')) return false;
  const auto& spacing = direction == 'X' ? grid.xSpacing() : direction == 'Y' ? grid.ySpacing() : grid.zSpacing();
  if (level < 2 || level > Module::ProjectManager::kMaxRefinementLevel || start < 0 ||
      end >= static_cast<int>(spacing.size()) || start > end) {
    return false;
  }
  std::vector<unsigned char> levels(spacing.size(), 1);
  std::fill(levels.begin() + start, levels.begin() + end + 1, level);
  return apply(pm, direction, spacing, levels);
}

} // namespace GridAxisEdit
