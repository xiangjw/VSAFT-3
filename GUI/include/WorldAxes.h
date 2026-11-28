#pragma once

#include <vtkAxesActor.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkSmartPointer.h>

class vtkRenderer;
class vtkRenderWindowInteractor;

/**
 * @brief The two coordinate axes of the scene: an orientation marker and the model axes
 * that sit at the model's minimum corner.
 *
 * Until `create` is called, `fitTo` and `show` do nothing.
 */
class WorldAxes {
public:
  /** Builds both axes and enables the orientation marker. */
  void create(vtkRenderWindowInteractor* interactor);
  /** Sizes and positions the model axes relative to `bounds`. */
  void fitTo(const double bounds[6]) const;
  /** Adds the fitted model axes to `renderer`, including after its props are rebuilt. */
  void show(vtkRenderer* renderer) const;

private:
  vtkSmartPointer<vtkAxesActor> axes_;
  vtkSmartPointer<vtkOrientationMarkerWidget> marker_;
};
