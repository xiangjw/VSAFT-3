#pragma once

#include "Types.h"
#include <unordered_set>
#include <vector>

/**
 * @brief Layer propagation on a structured grid, with no VTK and no widgets.
 *
 * A layer is a slab of cells (or nodes) along one axis. The axis and the
 * direction come from the camera view: propagation always runs away from the
 * viewer, from the picked layer to the far side of the grid. Ids follow the
 * grid numbering: cell = i + j*nx + k*nx*ny, node = i + j*(nx+1) + k*(nx+1)*(ny+1).
 */
namespace GridLayers {

struct Dims {
  int nx, ny, nz;
};

struct Propagation {
  Axis axis;
  int maxCellLayers;  ///< Cell count along `axis`; node layers number one more.
  bool increasing;    ///< true: picked layer to the last layer; false: layer 1 to picked layer.
};

Propagation forView(ViewDirection view, Dims dims);

struct LayerRange {
  int min, max;
};

/** A visible layer range forced into [1, layerCount] with min <= max (a layerCount below 1 counts as 1). */
LayerRange clampRange(int min, int max, int layerCount);

/** The range to show on a replacement grid after a spacing/refine edit or its undo/redo. `wasFullRange` is whether
 *  the user chose every layer (not whether min/max happen to span the old count: undo can clamp a partial range to
 *  that). Full follows the new layer count; any other range is clamped to it. */
LayerRange rangeAfterEdit(int min, int max, bool wasFullRange, int newCount);

/** Where the camera sits and which way is up for a view: `offset` is a unit step from the focal point. */
struct Look {
  double offset[3];
  double up[3];
};
Look lookFor(ViewDirection view);

/** 1-based layer of a cell along `axis`. */
int cellLayer(long cellId, Axis axis, Dims dims);

/** 1-based layer of a node along `axis` (node layers number one more than cell layers). */
int nodeLayer(long long nodeId, Axis axis, Dims dims);

/** The cell layer nearest the viewer for a view: the only layer a polygon may pick. */
int frontCellLayer(ViewDirection view, Dims dims);

/** The node layer nearest the viewer for a view. */
int frontNodeLayer(ViewDirection view, Dims dims);

/** Every cell on the line through each picked cell, from the picked layer away from the viewer. */
std::vector<long> propagateCells(const std::unordered_set<long>& cells, ViewDirection view, Dims dims);

/** Same for nodes, over maxCellLayers + 1 node layers. */
std::unordered_set<long long> propagateNodes(const std::unordered_set<long long>& nodes, ViewDirection view,
                                             Dims dims);

}  // namespace GridLayers
