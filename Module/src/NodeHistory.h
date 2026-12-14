#pragma once

// Where node-indexed data goes when the grid refines or coarsens. Needs no project, so it tests directly.

#include "AxisMap.h"
#include "ProjectManager.h"

namespace Module {

struct NodeTransfer {
  NodeSnapshot moved;   // entries that follow their node to its new id, plus restored entries that have no match
  NodeSnapshot dropped; // entries whose node has no counterpart in the new grid
};

// `current` is the node data of the grid being left; `restore` holds entries a former step dropped, which come back
// when their node has no counterpart in `current`'s numbering. `axes` map the old grid to the new one.
inline NodeTransfer transferNodeHistory(const NodeSnapshot& current, const NodeSnapshot& restore,
                                        const AxisMap axes[3]) {
  const NodeMap newId(axes);
  NodeTransfer result;
  for (const auto& [stressId, nodes] : current.bc) {
    for (const auto& [nodeId, bcId] : nodes) {
      if (const long id = newId(nodeId); id >= 0) {
        result.moved.bc[stressId][id] = bcId;
      } else {
        result.dropped.bc[stressId][nodeId] = bcId;
      }
    }
  }
  for (const auto& [nodeId, state] : current.overrides) {
    if (const long id = newId(nodeId); id >= 0) {
      result.moved.overrides[id] = state;
    } else {
      result.dropped.overrides[nodeId] = state;
    }
  }
  if (!restore.bc.empty() || !restore.overrides.empty()) {
    AxisMap back[3];
    for (int axis = 0; axis < 3; ++axis) back[axis] = reverseNodeMap(axes[axis]);
    const NodeMap backId(back);
    for (const auto& [stressId, nodes] : restore.bc) {
      for (const auto& [nodeId, bcId] : nodes) {
        if (backId(nodeId) < 0) {
          result.moved.bc[stressId][nodeId] = bcId;
        }
      }
    }
    for (const auto& [nodeId, state] : restore.overrides) {
      if (backId(nodeId) < 0) {
        result.moved.overrides[nodeId] = state;
      }
    }
  }
  return result;
}

} // namespace Module
