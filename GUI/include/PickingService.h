#pragma once

#include <array>
#include <optional>
#include <unordered_set>
#include <vector>
#include <vtkActor.h>
#include <vtkCellPicker.h>
#include <vtkDataSet.h>
#include <vtkPointPicker.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include "GridLayers.h"
#include "Types.h"

class SelectionController;
namespace Model {
class MaterialData;
}

/**
 * @brief Turns mouse pixels into ids in the grid. No Qt signals, no selection state.
 *
 * Owns the VTK pickers. Everything it reads (actors, grid, surface output) comes in on
 * each call, because the view replaces them whenever it rebuilds the pipeline.
 */
class PickingService {
public:
  struct Hit {
    long long id;                 ///< Cell id of the picked actor's data set, or volume node id.
    std::array<double, 3> pos;    ///< World position of the pick.
  };

  explicit PickingService(vtkRenderer* renderer);

  /** Cell of `actor` under the pixel. The id is in the actor's own data set (surface or volume). */
  std::optional<Hit> pickCell(int x, int y, vtkActor* actor);

  /** Volume node nearest to the pick point on `surfaceActor`, found through the surface output's original point ids. */
  std::optional<Hit> pickSurfaceNode(int x, int y, vtkActor* surfaceActor, vtkDataSet* surfaceOutput, vtkDataSet* grid);

  /** Any actor under the pixel, or nullptr. */
  vtkActor* pickAnyActor(int x, int y);

  /** World position of the point-picker hit on `actor`, if any. */
  std::optional<std::array<double, 3>> pickPoint(int x, int y, vtkActor* actor);

  /** Volume cell behind a surface cell, through the surface output's original cell ids. Identity when they are missing. */
  static long volumeCellOf(vtkDataSet* surfaceOutput, long surfaceCellId);

  /** Volume nodes whose screen position is inside the polygon: drawn surface nodes on the layer nearest the viewer
   *  (for `view`), none when the surface has no ids. No `view` (free camera): every drawn node. */
  std::vector<long long> nodesInPolygon(const SelectionController& polygon, vtkDataSet* surfaceOutput,
                                        std::optional<ViewDirection> view, GridLayers::Dims dims);

  /** Volume cells whose centre is inside the polygon, on the one layer nearest the viewer (for `view`).
   *  No `view` (free camera): every drawn cell. */
  std::vector<long> cellsInPolygon(const SelectionController& polygon, vtkDataSet* grid,
                                   std::optional<ViewDirection> view, GridLayers::Dims dims);

  /** Volume node ids that appear in the surface output (its original point ids). Build once per loop. */
  static std::unordered_set<vtkIdType> surfaceNodeIds(vtkDataSet* surfaceOutput);

  /**
   * True if the node is in `surfaceNodes` (on the model surface), or touches both an active cell
   * and a Not_Used one (material 0). Constant time in the surface size.
   */
  static bool isNodeOnBoundary(vtkIdType nodeId, vtkDataSet* grid, const std::unordered_set<vtkIdType>& surfaceNodes,
                               const Model::MaterialData& materials);

private:
  std::array<int, 2> toDisplay(double x, double y, double z) const;

  vtkSmartPointer<vtkRenderer> renderer_;
  vtkSmartPointer<vtkCellPicker> cellPicker_;
  vtkSmartPointer<vtkPointPicker> pointPicker_;
};
