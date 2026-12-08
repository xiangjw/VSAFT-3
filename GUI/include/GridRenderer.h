#pragma once

#include "GridLayers.h"
#include <vtkActor.h>
#include <vtkDataSet.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>
#include <map>
#include <unordered_map>

class vtkAlgorithmOutput;
class vtkDataSetMapper;
class vtkPolyDataMapper;

/**
 * @brief Owns the grid's display pipeline: the surface filter and the surface and volume actors.
 *
 * The grid and renderer come in on each call. Rebuilds replace the actors and may change the active
 * surface filter, so callers must re-read the accessors afterwards. The caller is responsible for rendering.
 */
class GridRenderer {
public:
  /**
   * Rebuilds the surface filter and both actors for `grid`, and adds the actors.
   * Honours the grid's "CellVisibility" and "LayerVisibility" arrays, as `rebuildWithVisibility` does.
   */
  void rebuild(vtkRenderer* renderer, vtkDataSet* grid);

  /** Shows only what `output` produces, e.g. a threshold over the layers. Replaces filter and actors. */
  void showFiltered(vtkRenderer* renderer, vtkAlgorithmOutput* output);
  /** As `showFiltered`, for a data set that exists already. */
  void showDataSet(vtkRenderer* renderer, vtkDataSet* data);

  /**
   * Rebuilds both actors from the grid, keeping only cells whose "CellVisibility" (material/legend)
   * and "LayerVisibility" (layer range) arrays are both 1; a missing array keeps everything. A filter
   * compacts ids, so the grid is tagged with "FullGridCellIds"/"FullGridPointIds" first and the surface
   * output carries the full-grid ids of what is drawn. The camera is left where it was.
   * Returns false, with the actors removed, if a filter produced nothing.
   */
  bool rebuildWithVisibility(vtkRenderer* renderer, vtkDataSet* grid);

  /**
   * Fills the "CellVisibility" array of `grid` from each cell's "MaterialId"; a material missing from
   * `visible` is shown. Returns false if the grid has no cell data or no "MaterialId" array. `changed`, when
   * given, tells whether the array was created or any cell's value differs, i.e. whether the actors are stale.
   */
  static bool setMaterialVisibility(vtkDataSet* grid, const std::unordered_map<int, bool>& visible,
                                    bool* changed = nullptr);

  /** Applies a resolved one-based Layer range. A full range removes the Layer visibility mask. */
  static void setLayerVisibility(vtkDataSet* grid, GridLayers::Dims dims, GridLayers::Propagation layers,
                                 GridLayers::LayerRange range);

  /** Removes both actors and forgets them. */
  void removeActors(vtkRenderer* renderer);

  /** Cell edges on both actors. */
  void setEdges(bool visible) const;

  vtkActor* surfaceActor() const { return surfaceActor_; }
  vtkActor* volumeActor() const { return volumeActor_; }
  vtkDataSetSurfaceFilter* surfaceFilter() const { return surfFilter_; }

private:
  void useFullSurface(vtkDataSet* grid);
  void installActors(vtkRenderer* renderer, vtkPolyDataMapper* surface, vtkDataSetMapper* volume);

  vtkSmartPointer<vtkDataSetSurfaceFilter> fullSurfaceFilter_;
  vtkSmartPointer<vtkDataSetSurfaceFilter> surfFilter_;
  vtkSmartPointer<vtkActor> surfaceActor_;
  vtkSmartPointer<vtkActor> volumeActor_;
};
