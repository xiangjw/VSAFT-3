#pragma once

// Index maps between a grid and its refinement along each axis. Plain data and indices only, so they test without
// a project.

#include <algorithm>
#include <cstddef>
#include <vector>

namespace Module {

// Subdivisions per base layer along one axis (refinement level 0 means unrefined).
inline std::vector<int> layerCounts(const std::vector<unsigned char>& refinement) {
  std::vector<int> counts;
  for (const unsigned char level : refinement) {
    counts.push_back(level == 0 ? 1 : level);
  }
  return counts;
}

// Index map along one axis between the grid before and after a refinement.
struct AxisMap {
  std::vector<int> cell; // target cell -> source cell
  std::vector<int> node; // new node -> old node at the same position, or -1 for a new node
  int oldCells{0};
  int newCells() const { return static_cast<int>(cell.size()); }
};

inline AxisMap makeAxisMap(const std::vector<int>& before, const std::vector<int>& after) {
  AxisMap map;
  for (size_t layer = 0; layer < before.size(); ++layer) {
    const int oldCount = before[layer];
    const int newCount = after[layer];
    for (int sub = 0; sub < newCount; ++sub) {
      map.cell.push_back(map.oldCells + sub * oldCount / newCount);
      map.node.push_back(sub * oldCount % newCount == 0 ? map.oldCells + sub * oldCount / newCount : -1);
    }
    map.oldCells += oldCount;
  }
  map.node.push_back(map.oldCells);
  return map;
}

inline AxisMap reverseNodeMap(const AxisMap& forward) {
  AxisMap reverse;
  reverse.oldCells = forward.newCells();
  reverse.cell.resize(forward.oldCells);
  reverse.node.assign(static_cast<size_t>(forward.oldCells) + 1, -1);
  for (size_t node = 0; node < forward.node.size(); ++node) {
    if (forward.node[node] >= 0) reverse.node[forward.node[node]] = static_cast<int>(node);
  }
  return reverse;
}

// Decided per base layer: a layer whose two endpoints keep their exact coordinate pairs its nodes by generated
// coordinate, so a node that coincides with another after rounding (1e16 + 2 in a 3- and a 4-split) still follows,
// whatever happens to the other layers. A layer whose endpoints moved pairs by subdivision fraction instead.
inline AxisMap makeRefinementNodeMap(const std::vector<double>& oldCoords, const std::vector<double>& newCoords,
                                     const std::vector<unsigned char>& from,
                                     const std::vector<unsigned char>& to) {
  const auto oldCounts = layerCounts(from);
  const auto newCounts = layerCounts(to);
  AxisMap map = makeAxisMap(oldCounts, newCounts);
  if (oldCoords.size() != static_cast<size_t>(map.oldCells) + 1 || newCoords.size() != map.node.size()) {
    return map;
  }
  size_t oldFirst = 0;
  size_t newFirst = 0;
  for (size_t layer = 0; layer < oldCounts.size(); ++layer) {
    const size_t oldLast = oldFirst + oldCounts[layer];
    const size_t newLast = newFirst + newCounts[layer];
    if (oldCoords[oldFirst] == newCoords[newFirst] && oldCoords[oldLast] == newCoords[newLast]) {
      for (size_t node = newFirst; node < newLast; ++node) { // the layer's last node is the next layer's first
        const auto begin = oldCoords.begin() + oldFirst;
        const auto end = oldCoords.begin() + oldLast + 1;
        const auto it = std::lower_bound(begin, end, newCoords[node]);
        map.node[node] = it != end && *it == newCoords[node] ? static_cast<int>(it - oldCoords.begin()) : -1;
      }
    }
    oldFirst = oldLast;
    newFirst = newLast;
  }
  return map;
}

// Visit target cells in X-fastest order, using the directional maps to find their sources.
template <typename Visit>
void forEachMappedCell(const AxisMap (&axes)[3], Visit visit) {
  const long sourceNx = axes[0].oldCells;
  const long sourceNy = axes[1].oldCells;
  long targetId = 0;
  for (int z = 0; z < axes[2].newCells(); ++z) {
    for (int y = 0; y < axes[1].newCells(); ++y) {
      for (int x = 0; x < axes[0].newCells(); ++x, ++targetId) {
        const long sourceId = axes[0].cell[x] + sourceNx * (axes[1].cell[y] + sourceNy * axes[2].cell[z]);
        visit(targetId, sourceId);
      }
    }
  }
}

// Node-indexed data (BC assignments of every stress, initial-condition overrides) follows its node to the new
// id; a node with no counterpart is dropped. One map serves them all, so they cannot diverge.
class NodeMap {
public:
  explicit NodeMap(const AxisMap axes[3]) {
    for (int axis = 0; axis < 3; ++axis) {
      moved_[axis].assign(axes[axis].oldCells + 1, -1);
      for (size_t node = 0; node < axes[axis].node.size(); ++node) {
        if (axes[axis].node[node] >= 0) {
          moved_[axis][axes[axis].node[node]] = static_cast<int>(node);
        }
      }
      oldCells_[axis] = axes[axis].oldCells;
      newCells_[axis] = axes[axis].newCells();
    }
  }
  // New id of an old node, or -1 if it has no counterpart.
  long operator()(const long nodeId) const {
    const long oldNx = oldCells_[0] + 1;
    const long oldNy = oldCells_[1] + 1;
    const long k = nodeId / (oldNx * oldNy);
    if (nodeId < 0 || k > oldCells_[2]) {
      return -1;
    }
    const int i = moved_[0][nodeId % oldNx];
    const int j = moved_[1][nodeId / oldNx % oldNy];
    if (i < 0 || j < 0 || moved_[2][k] < 0) {
      return -1;
    }
    const long newNx = newCells_[0] + 1;
    const long newNy = newCells_[1] + 1;
    return i + newNx * (j + newNy * moved_[2][k]);
  }

private:
  std::vector<int> moved_[3]; // old node index -> new node index
  int oldCells_[3]{};
  int newCells_[3]{};
};

} // namespace Module
