#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace Module {

inline constexpr std::int64_t kInteractiveGridSizeLimit = 1000000;

inline std::optional<std::int64_t> checkedGridProduct(const std::array<std::int64_t, 3>& dimensions,
                                                      const std::int64_t limit) {
  std::int64_t product = 1;
  for (const auto dimension : dimensions) {
    if (dimension <= 0 || product > limit / dimension) return std::nullopt;
    product *= dimension;
  }
  return product;
}

struct GridCounts {
  std::int64_t cells;
  std::int64_t nodes;
};

inline std::optional<GridCounts> checkedRefinedGridCounts(
    const std::array<int, 3>& baseDimensions,
    const std::array<std::span<const unsigned char>, 3>& subdivisions,
    const std::int64_t limit) {
  std::array<std::int64_t, 3> refined{};
  for (std::size_t axis = 0; axis < refined.size(); ++axis) {
    const int base = baseDimensions[axis];
    if (base <= 0 || subdivisions[axis].size() > static_cast<std::size_t>(base)) return std::nullopt;
    // Every base layer contributes one cell, including those omitted from legacy arrays.
    refined[axis] = base;
    for (const auto split : subdivisions[axis]) {
      if (split > 1) refined[axis] += split - 1;
    }
  }
  const auto cells = checkedGridProduct(refined, limit);
  if (!cells) return std::nullopt;
  for (auto& axis : refined) ++axis;
  const auto nodes = checkedGridProduct(refined, limit);
  if (!nodes) return std::nullopt;
  return GridCounts{*cells, *nodes};
}

} // namespace Module
