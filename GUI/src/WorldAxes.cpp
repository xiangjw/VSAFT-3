#include "WorldAxes.h"

#include <algorithm>
#include <vtkCaptionActor2D.h>
#include <vtkRenderer.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>
#include <vtkTransform.h>

void WorldAxes::create(vtkRenderer* renderer, vtkRenderWindowInteractor* interactor) {
  // Small orientation marker widget (corner indicator)
  auto orientationAxes = vtkSmartPointer<vtkAxesActor>::New();
  marker_ = vtkSmartPointer<vtkOrientationMarkerWidget>::New();
  marker_->SetOrientationMarker(orientationAxes);
  marker_->SetInteractor(interactor);
  marker_->SetViewport(0.0, 0.0, 0.2, 0.2);  // bottom-left corner, 20% size
  marker_->SetEnabled(1);
  marker_->SetInteractive(0);

  axes_ = vtkSmartPointer<vtkAxesActor>::New();
  axes_->SetTotalLength(100.0, 100.0, 100.0);  // resized by fitTo once there is a grid
  axes_->SetShaftTypeToLine();
  axes_->SetAxisLabels(1);
  axes_->SetCylinderRadius(0.02);

  vtkCaptionActor2D* captions[3] = {axes_->GetXAxisCaptionActor2D(), axes_->GetYAxisCaptionActor2D(),
                                    axes_->GetZAxisCaptionActor2D()};
  const double colors[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};  // X red, Y green, Z blue
  for (int i = 0; i < 3; ++i) {
    auto* text = captions[i]->GetCaptionTextProperty();
    text->SetColor(colors[i]);
    text->SetFontSize(10);
    text->BoldOn();
    text->ShadowOff();
    text->ItalicOff();
    text->SetFontFamilyToArial();
    captions[i]->GetTextActor()->SetTextScaleModeToNone();
    captions[i]->SetHeight(0.05);  // fraction of the viewport
  }

  renderer->AddActor(axes_);
}

void WorldAxes::fitTo(const double bounds[6]) const {
  if (!axes_) return;
  const double maxDim = std::max({bounds[1] - bounds[0], bounds[3] - bounds[2], bounds[5] - bounds[4]});
  const double length = maxDim * 0.25;
  axes_->SetTotalLength(length, length, length);

  // Offset the axes away from the model corner by 10% of the largest dimension
  auto transform = vtkSmartPointer<vtkTransform>::New();
  const double offset = maxDim * 0.10;
  transform->Translate(bounds[0] - offset, bounds[2] - offset, bounds[4] - offset);
  axes_->SetUserTransform(transform);
}

void WorldAxes::show(vtkRenderer* renderer) const {
  if (axes_) renderer->AddActor(axes_);
}
