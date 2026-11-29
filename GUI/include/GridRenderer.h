#pragma once

#include <vtkActor.h>
#include <vtkClipDataSet.h>
#include <vtkDataSet.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkPlane.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>
#include <map>
#include <unordered_map>

class vtkAlgorithmOutput;
class vtkDataSetMapper;
class vtkPolyDataMapper;

/**
 * @brief Owns the grid's display pipeline: clip planes, clip filters, the surface filter and the
 * surface and volume actors.
 *
 * The grid and renderer come in on each call. Every rebuild replaces the filters and actors, so
 * callers must re-read the accessors afterwards. It never renders: the caller does.
 */
class GridRenderer {
public:
  /** Clip settings per axis (x, y, z). Change them, then call `rebuild`. */
  struct Clip {
    bool enabled[3] = {false, false, false};
    double norm01[3] = {0.5, 0.5, 0.5};  ///< Plane position between the grid's min and max.
    bool fromMin[3] = {true, true, true};
  };
  Clip clip;

  /**
   * Rebuilds the clip chain, the surface filter and both actors for `grid`, and adds the actors.
   * Honours the grid's "CellVisibility" and "LayerVisibility" arrays, as `rebuildWithVisibility` does.
   */
  void rebuild(vtkRenderer* renderer, vtkDataSet* grid);

  /** Shows only what `output` produces, e.g. a threshold over the layers. Replaces filter and actors. */
  void showFiltered(vtkRenderer* renderer, vtkAlgorithmOutput* output);
  /** As `showFiltered`, for a data set that exists already. */
  void showDataSet(vtkRenderer* renderer, vtkDataSet* data);

  /**
   * Rebuilds both actors from the clipped grid, keeping only cells whose "CellVisibility" (material/legend)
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

  /** Removes both actors and forgets them. */
  void removeActors(vtkRenderer* renderer);

  /** Cell edges on both actors. */
  void setEdges(bool visible) const;

  vtkActor* surfaceActor() const { return surfaceActor_; }
  vtkActor* volumeActor() const { return volumeActor_; }
  vtkDataSetSurfaceFilter* surfaceFilter() const { return surfFilter_; }
  vtkClipDataSet* clipX() const { return clipX_; }
  vtkClipDataSet* clipY() const { return clipY_; }
  vtkClipDataSet* clipZ() const { return clipZ_; }
  /** The last filter of the clip chain, or null when no clip is enabled. */
  vtkClipDataSet* lastClip() const { return clipZ_ ? clipZ_ : clipY_ ? clipY_ : clipX_; }

private:
  bool clipOn() const { return clip.enabled[0] || clip.enabled[1] || clip.enabled[2]; }
  void rebuildClipChain(vtkDataSet* grid);
  void installActors(vtkRenderer* renderer, vtkPolyDataMapper* surface, vtkDataSetMapper* volume);

  vtkSmartPointer<vtkPlane> planeX_, planeY_, planeZ_;
  vtkSmartPointer<vtkClipDataSet> clipX_, clipY_, clipZ_;
  vtkSmartPointer<vtkDataSetSurfaceFilter> surfFilter_;
  vtkSmartPointer<vtkActor> surfaceActor_;
  vtkSmartPointer<vtkActor> volumeActor_;
};
