#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

namespace Model {

// The one rule for a layer's refinement level: the stored split count, or 1 (unsplit) when it is missing, 0 or 1.
inline int refinementLevel(const std::vector<unsigned char>& levels, const std::size_t layer) {
  return layer < levels.size() && levels[layer] > 1 ? levels[layer] : 1;
}

// The one place node coordinates along an axis are computed: GridBuilder builds from it and ProjectManager
// validates with it, so validation checks exactly the coordinates that get built. VTK-free, double.
//
// Every base-layer endpoint is origin + the widths added in order, exactly as an unrefined axis. A layer split
// into n parts keeps its endpoint and puts the interior points at start + (end - start) * (k / n), so refining
// never moves a base boundary. `subdivisions` is per layer (0 or 1 = unsplit), may be shorter than `spacing`.
// The coordinates must be bit-reproducible, and icx defaults to a fast FP model that rewrites expressions like
// k * (width / parts) into overflowing forms and may fuse multiply-add: precise mode for this function only.
#pragma float_control(precise, on, push)
inline std::vector<double> axisCoordinates(const double origin, const std::vector<double>& spacing,
                                           const std::vector<unsigned char>& subdivisions = {}) {
  std::vector<double> coords{origin};
  double start = origin;
  for (size_t layer = 0; layer < spacing.size(); ++layer) {
    const double end = start + spacing[layer];
    const int parts = refinementLevel(subdivisions, layer);
    // Each point is start + width * (k / parts): equivalent fractions (1/2, 3/6) give the same double, so a node
    // keeps its coordinate when the split changes. Half-values keep it finite when end - start overflows.
    const double width = end - start;
    const bool wide = !std::isfinite(width);
    for (int k = 1; k < parts; ++k) {
      const double fraction = static_cast<double>(k) / parts;
      coords.push_back(wide ? 2.0 * (start * 0.5 + (end * 0.5 - start * 0.5) * fraction) : start + width * fraction);
    }
    coords.push_back(end);
    start = end;
  }
  return coords;
}
#pragma float_control(pop)

// Finite and strictly increasing: a width lost to rounding would make a zero-width cell.
inline bool axisRepresentable(const std::vector<double>& coords) {
  if (coords.empty() || !std::isfinite(coords.front())) return false;
  for (size_t i = 1; i < coords.size(); ++i) {
    if (!std::isfinite(coords[i]) || !(coords[i] > coords[i - 1])) return false;
  }
  return true;
}

} // namespace Model
