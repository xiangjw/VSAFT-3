#pragma once

#include <array>
#include <map>
#include <optional>
#include "PickingService.h"
#include "SelectionController.h"
#include "Types.h"

class vtkActor;
class vtkDataSet;
namespace Model {
class Stress;
}

/**
 * @brief What a press, a right click or a double click does in the picking modes.
 *
 * Holds the picking mode and the polygon target, and changes the picked sets in `SelectionController`.
 * It draws nothing and emits nothing: each call returns an `Event`, and the view redraws and emits
 * (ADR 002, step 3.5h). It uses VTK through `PickingService`, so it is not plain C++.
 */
class PointerTool {
public:
  /** What changed, so the view knows what to redraw and which signal to emit. */
  enum class Event {
    None,
    NodeToggled,        ///< `Result::id` is the node, `pos` the pick
    CellToggled,        ///< `Result::id` is the volume cell, `pos` the pick
    PolygonPointAdded,  ///< redraw the polygon feedback
    PolygonPointRemoved,  ///< redraw the polygon feedback, or clear it when no point is left
    PolygonCompleted    ///< the polygon picked its nodes or cells and the mode is back to node or cell
  };

  struct Result {
    Event event{Event::None};
    long long id{-1};
    std::array<double, 3> pos{};
  };

  /** The things a press can pick from. A null member means that pick is not possible. */
  struct Scene {
    vtkDataSet* grid;
    vtkDataSet* surfaceOutput;  ///< surface filter output: the drawn surface, with the full-grid node and cell ids
    vtkActor* surfaceActor;
    vtkActor* volumeActor;
    vtkActor* bcNodeActor;  ///< the BC node spheres, or null
    std::optional<ViewDirection> view{ViewDirection::Top};  ///< polygon picks only the layer nearest this view; none = free camera
    GridLayers::Dims dims{};                 ///< project grid size
  };

  /** What the mouse is over, nearest first: a BC node, a volume cell or a surface cell. */
  struct HoverTarget {
    enum class Kind { None, BCNode, Cell };
    Kind kind{Kind::None};
    long long id{-1};  ///< node id for BCNode, cell id for Cell
    int bcId{-1};
    std::array<double, 3> pos{};
  };

  PointerTool(PickingService& picking, SelectionController& picks);

  SelectionMode mode() const { return mode_; }
  bool polygonTargetsNodes() const { return polygonSelectsNodes_; }

  void enterNodeMode();
  void enterCellMode();
  /** Starts a polygon that picks the targets of the current node or cell mode. False, and no change, in any other mode. */
  bool enterPolygonMode();
  /** Sets the mode as is. Used to turn picking off and to restore a mode after a grid rebuild. */
  void setMode(SelectionMode mode) { mode_ = mode; }

  Result leftPress(int x, int y, const Scene& scene);
  Result rightPress();
  Result doubleClick(const Scene& scene);
  /** Picks for hover. Wells are checked by the view first, since it owns their names. */
  HoverTarget hoverAt(int x, int y, const Scene& scene, const Model::Stress* stress,
                      const std::map<int, bool>& bcVisibility);

private:
  Result completePolygon(const Scene& scene);
  void selectNodesInPolygon(const Scene& scene);
  void selectCellsInPolygon(const Scene& scene);

  PickingService& picking_;
  SelectionController& picks_;
  SelectionMode mode_{SelectionMode::None};
  bool polygonSelectsNodes_{false};  ///< true: the polygon picks nodes, false: cells
};
