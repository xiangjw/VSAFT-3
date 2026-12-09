#pragma once

#include "AxisCoordinates.h"
#include <algorithm>
#include <cstddef>
#include <vector>

namespace Model {

class BaseCellMap {
  using Subdivisions = std::vector<unsigned char>;

public:
  explicit BaseCellMap(const Subdivisions (&refinement)[3])
      : BaseCellMap(refinement[0], refinement[1], refinement[2]) {}

  BaseCellMap(const Subdivisions& x, const Subdivisions& y, const Subdivisions& z) {
    if (x.empty() || y.empty() || z.empty()) return;

    const Subdivisions* axes[]{&x, &y, &z};
    for (int axis = 0; axis < 3; ++axis) {
      const auto& levels = *axes[axis];
      baseCount_[axis] = static_cast<long>(levels.size());
      for (std::size_t layer = 0; layer < levels.size(); ++layer) {
        const int level = refinementLevel(levels, layer);
        identity_ = identity_ && level == 1;
        base_[axis].insert(base_[axis].end(), level, static_cast<long>(layer));
      }
    }
  }

  bool contains(long cellId) const {
    return cellId >= 0 && !base_[0].empty() &&
           static_cast<std::size_t>(cellId) / base_[0].size() / base_[1].size() < base_[2].size();
  }

  // Callers with validated IDs use this directly. Missing subdivisions retain the identity fallback.
  long operator()(long cellId) const {
    if (identity_) return cellId;
    const auto index = static_cast<std::size_t>(cellId);
    const auto nx = base_[0].size();
    const auto ny = base_[1].size();
    return base_[0][index % nx] +
           baseCount_[0] * (base_[1][index / nx % ny] + baseCount_[1] * base_[2][index / nx / ny]);
  }

private:
  bool identity_{true};
  std::vector<long> base_[3];
  long baseCount_[3]{};
};

} // namespace Model
