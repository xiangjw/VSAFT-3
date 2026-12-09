#include "GridLayers.h"

#include <algorithm>

namespace GridLayers {

Propagation forView(const ViewDirection view, const Dims dims) {
  switch (view) {
    case ViewDirection::Top:    return {Axis::Z, dims.nz, false};
    case ViewDirection::Bottom: return {Axis::Z, dims.nz, true};
    case ViewDirection::Front:  return {Axis::Y, dims.ny, true};
    case ViewDirection::Back:   return {Axis::Y, dims.ny, false};
    case ViewDirection::Left:   return {Axis::X, dims.nx, true};
    case ViewDirection::Right:  return {Axis::X, dims.nx, false};
  }
  return {Axis::Z, dims.nz, false};
}

LayerRange clampRange(const int min, const int max, const int layerCount) {
  const int hi = std::clamp(max, 1, std::max(layerCount, 1));
  return {std::clamp(min, 1, hi), hi};
}

LayerRange rangeAfterEdit(const int min, const int max, const bool wasFullRange, const int newCount) {
  if (wasFullRange) return clampRange(1, newCount, newCount);
  return clampRange(min, max, newCount);
}

Look lookFor(const ViewDirection view) {
  switch (view) {
    case ViewDirection::Top:    return {{0, 0, 1}, {0, 1, 0}};
    case ViewDirection::Bottom: return {{0, 0, -1}, {0, -1, 0}};
    case ViewDirection::Front:  return {{0, -1, 0}, {0, 0, 1}};
    case ViewDirection::Back:   return {{0, 1, 0}, {0, 0, 1}};
    case ViewDirection::Left:   return {{-1, 0, 0}, {0, 0, 1}};
    case ViewDirection::Right:  return {{1, 0, 0}, {0, 0, 1}};
  }
  return {{0, 0, 1}, {0, 1, 0}};
}

int cellLayer(const long cellId, const Axis axis, const Dims dims) {
  if (dims.nx <= 0 || dims.ny <= 0 || dims.nz <= 0) return 0;
  switch (axis) {
    case Axis::X: return static_cast<int>(cellId % dims.nx) + 1;
    case Axis::Y: return static_cast<int>(cellId % (static_cast<long>(dims.nx) * dims.ny) / dims.nx) + 1;
    case Axis::Z: return static_cast<int>(cellId / (static_cast<long>(dims.nx) * dims.ny)) + 1;
  }
  return 1;
}

int nodeLayer(const long long nodeId, const Axis axis, const Dims dims) {
  if (dims.nx <= 0 || dims.ny <= 0 || dims.nz <= 0) return 0;
  const long long sx = dims.nx + 1, sy = dims.ny + 1;
  switch (axis) {
    case Axis::X: return static_cast<int>(nodeId % sx) + 1;
    case Axis::Y: return static_cast<int>(nodeId % (sx * sy) / sx) + 1;
    case Axis::Z: return static_cast<int>(nodeId / (sx * sy)) + 1;
  }
  return 1;
}

// Propagation runs away from the viewer, so the viewer's side is layer 1 when it runs upward and the last layer
// when it runs downward.
int frontCellLayer(const ViewDirection view, const Dims dims) {
  const auto p = forView(view, dims);
  return p.increasing ? 1 : p.maxCellLayers;
}

int frontNodeLayer(const ViewDirection view, const Dims dims) {
  const auto p = forView(view, dims);
  return p.increasing ? 1 : p.maxCellLayers + 1;
}

namespace {

// The same walk serves cells and nodes: `sx` is the number of ids along x
// (nx for cells, nx+1 for nodes), `sy` along y, and `layers` the count along
// the propagation axis.
template <typename Id, typename Visit>
void walk(const Id id, const Propagation& p, const int sx, const int sy, const int layers, const Id total,
          Visit visit) {
  const Id perLayer = static_cast<Id>(sx) * sy;
  const int k = static_cast<int>(id / perLayer);
  const int j = static_cast<int>(id % perLayer / sx);
  const int i = static_cast<int>(id % sx);

  int picked = 0;
  switch (p.axis) {
    case Axis::X: picked = i + 1; break;
    case Axis::Y: picked = j + 1; break;
    case Axis::Z: picked = k + 1; break;
  }
  const int first = p.increasing ? picked : 1;
  const int last = p.increasing ? layers : picked;

  for (int layer = first; layer <= last; ++layer) {
    if (layer < 1 || layer > layers) continue;
    Id target = 0;
    switch (p.axis) {
      case Axis::X: target = layer - 1 + static_cast<Id>(j) * sx + static_cast<Id>(k) * perLayer; break;
      case Axis::Y: target = i + static_cast<Id>(layer - 1) * sx + static_cast<Id>(k) * perLayer; break;
      case Axis::Z: target = i + static_cast<Id>(j) * sx + static_cast<Id>(layer - 1) * perLayer; break;
    }
    if (target >= 0 && target < total) visit(target);
  }
}

}  // namespace

std::vector<long> propagateCells(const std::unordered_set<long>& cells, const ViewDirection view,
                                 const Dims dims) {
  const auto p = forView(view, dims);
  const long total = static_cast<long>(dims.nx) * dims.ny * dims.nz;
  std::vector<long> result;
  for (const long cell : cells) {
    walk<long>(cell, p, dims.nx, dims.ny, p.maxCellLayers, total, [&](long id) { result.push_back(id); });
  }
  std::sort(result.begin(), result.end());
  result.erase(std::unique(result.begin(), result.end()), result.end());
  return result;
}

std::unordered_set<long long> propagateNodes(const std::unordered_set<long long>& nodes, const ViewDirection view,
                                             const Dims dims) {
  const auto p = forView(view, dims);
  const long long total = static_cast<long long>(dims.nx + 1) * (dims.ny + 1) * (dims.nz + 1);
  std::unordered_set<long long> result;
  for (const long long node : nodes) {
    walk<long long>(node, p, dims.nx + 1, dims.ny + 1, p.maxCellLayers + 1, total,
                    [&](long long id) { result.insert(id); });
  }
  return result;
}

}  // namespace GridLayers
