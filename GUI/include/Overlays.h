#pragma once

#include <QColor>
#include <map>
#include <unordered_set>
#include <vector>
#include <vtkActor.h>
#include <vtkActor2D.h>
#include <vtkSmartPointer.h>

#include "SelectionController.h"

class vtkDataSet;
class vtkRenderer;

/**
 * @brief The marks drawn over the grid: picked cells, picked nodes, BC nodes and the polygon being drawn.
 *
 * Each `set...` call removes the old actor and adds a new one, or only removes it when there is
 * nothing to show. The renderer and grid come in on every call, and it never renders: the caller does.
 */
class Overlays {
public:
  /** Outlines the picked volume cells of `grid`. */
  void setCells(vtkRenderer* renderer, vtkDataSet* grid, const std::unordered_set<long>& cells);
  /** Yellow spheres at the picked nodes. */
  void setNodes(vtkRenderer* renderer, vtkDataSet* grid, const std::unordered_set<long long>& nodes);
  /**
   * Coloured spheres at the nodes holding a visible BC. `assignments` maps node id to BC id; null or empty
   * shows nothing. A BC missing from `visibility` is visible; one missing from `colors` is grey.
   */
  void setBCNodes(vtkRenderer* renderer, vtkDataSet* grid, const std::map<long, int>* assignments,
                  const std::map<int, QColor>& colors, const std::map<int, bool>& visibility);
  /** Draws the polygon outline in display coordinates; fewer than two points removes it. */
  void setPolygon(vtkRenderer* renderer, const std::vector<SelectionController::Point>& polygon);

  /** Forgets the cell outline without removing it, for after the renderer dropped every prop. */
  void forgetCells() { cells_ = nullptr; }

  vtkActor* bcNodeActor() const { return bcNodes_; }

private:
  vtkSmartPointer<vtkActor> cells_;
  vtkSmartPointer<vtkActor> nodes_;
  vtkSmartPointer<vtkActor> bcNodes_;
  vtkSmartPointer<vtkActor2D> polygon_;
};
