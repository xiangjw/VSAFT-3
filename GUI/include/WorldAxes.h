#pragma once

#include <vtkAxesActor.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkSmartPointer.h>

class vtkRenderer;
class vtkRenderWindowInteractor;

/**
 * @brief The two coordinate axes of the scene: a small marker in the corner and the large axes
 * that sit at the model's minimum corner.
 *
 * Until `create` is called, `fitTo` and `show` do nothing.
 */
class WorldAxes {
public:
  /** Builds both axes and adds the large one to `renderer`. */
  void create(vtkRenderer* renderer, vtkRenderWindowInteractor* interactor);
  /** Sizes the large axes to 25% of the largest dimension of `bounds` and moves them off the min corner. */
  void fitTo(const double bounds[6]) const;
  /** Adds the large axes to `renderer`; call after the renderer dropped its props. */
  void show(vtkRenderer* renderer) const;

private:
  vtkSmartPointer<vtkAxesActor> axes_;
  vtkSmartPointer<vtkOrientationMarkerWidget> marker_;
};
