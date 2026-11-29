#pragma once

#include <cmath>
#include <vector>

namespace Model {

// The one place node coordinates along an axis are computed: GridBuilder builds from it and ProjectManager
// validates with it, so validation checks exactly the coordinates that get built. VTK-free, double.
//
// Every base-layer endpoint is origin + the widths added in order, exactly as an unrefined axis. A layer split
// into n parts keeps its endpoint and puts the interior points at start + (end - start) * (k / n), so refining
// never moves a base boundary. `subdivisions` is per layer (0 or 1 = unsplit), may be shorter than `spacing`.
inline std::vector<double> axisCoordinates(const double origin, const std::vector<double>& spacing,
                                           const std::vector<unsigned char>& subdivisions = {}) {
  std::vector<double> coords{origin};
  double start = origin;
  for (size_t layer = 0; layer < spacing.size(); ++layer) {
    const double end = start + spacing[layer];
    const int parts = layer < subdivisions.size() && subdivisions[layer] > 1 ? subdivisions[layer] : 1;
    // Half-values: halving is exact and end/2 - start/2 cannot overflow, even when end - start does. Steps are
    // accumulated, not k * step: icx (fast FP model) rewrites k * (width / parts) as (k * width) / parts, which
    // overflows for width 8e307 and k = 3.
    const double half = start * 0.5;
    const double step = (end * 0.5 - half) / parts;
    double point = half;
    for (int k = 1; k < parts; ++k) {
      point += step;
      coords.push_back(2.0 * point);
    }
    coords.push_back(end);
    start = end;
  }
  return coords;
}

// Finite and strictly increasing: a width lost to rounding would make a zero-width cell.
inline bool axisRepresentable(const std::vector<double>& coords) {
  if (coords.empty() || !std::isfinite(coords.front())) return false;
  for (size_t i = 1; i < coords.size(); ++i) {
    if (!std::isfinite(coords[i]) || !(coords[i] > coords[i - 1])) return false;
  }
  return true;
}

} // namespace Model
