#include "WorldAxes.h"

#include <algorithm>
#include <vtkAnnotatedCubeActor.h>
#include <vtkCaptionActor2D.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>
#include <vtkTransform.h>

void WorldAxes::create(vtkRenderWindowInteractor* interactor) {
  // Small orientation marker widget (corner indicator)
  auto cube = vtkSmartPointer<vtkAnnotatedCubeActor>::New();
  cube->SetXPlusFaceText("+X");
  cube->SetXMinusFaceText("-X");
  cube->SetYPlusFaceText("+Y");
  cube->SetYMinusFaceText("-Y");
  cube->SetZPlusFaceText("+Z");
  cube->SetZMinusFaceText("-Z");
  cube->SetFaceTextScale(0.5);
  cube->SetTextEdgesVisibility(0);
  cube->GetCubeProperty()->SetColor(0.20, 0.25, 0.34);
  for (auto* face : {cube->GetXPlusFaceProperty(), cube->GetXMinusFaceProperty(),
                     cube->GetYPlusFaceProperty(), cube->GetYMinusFaceProperty(),
                     cube->GetZPlusFaceProperty(), cube->GetZMinusFaceProperty()}) {
    face->SetColor(0.70, 0.76, 0.87);
  }
  marker_ = vtkSmartPointer<vtkOrientationMarkerWidget>::New();
  marker_->SetOrientationMarker(cube);
  marker_->SetInteractor(interactor);
  marker_->SetViewport(0.895, 0.02, 0.985, 0.11);
  // Leave the marker disabled until show() adds the axes to the scene.

  axes_ = vtkSmartPointer<vtkAxesActor>::New();
  axes_->SetShaftTypeToLine();
  axes_->SetAxisLabels(1);
  axes_->SetNormalizedShaftLength(0.82, 0.82, 0.82);
  axes_->SetNormalizedTipLength(0.18, 0.18, 0.18);
  axes_->SetConeRadius(0.25);
  axes_->SetNormalizedLabelPosition(1.3, 1.1, 2.0);  // Z label well above the tip: in oblique views Y and Z project to nearly the same spot

  vtkCaptionActor2D* captions[3] = {axes_->GetXAxisCaptionActor2D(), axes_->GetYAxisCaptionActor2D(),
                                    axes_->GetZAxisCaptionActor2D()};
  vtkProperty* shafts[3] = {axes_->GetXAxisShaftProperty(), axes_->GetYAxisShaftProperty(),
                            axes_->GetZAxisShaftProperty()};
  vtkProperty* tips[3] = {axes_->GetXAxisTipProperty(), axes_->GetYAxisTipProperty(),
                          axes_->GetZAxisTipProperty()};
  const double colors[3][3] = {{0.68, 0.38, 0.38}, {0.37, 0.57, 0.45}, {0.38, 0.50, 0.67}};
  for (int i = 0; i < 3; ++i) {
    const auto [r, g, b] = colors[i];
    shafts[i]->SetColor(r, g, b);
    shafts[i]->SetLineWidth(1.0);
    tips[i]->SetColor(r, g, b);
    auto* text = captions[i]->GetCaptionTextProperty();
    text->SetColor(std::min(r + 0.3, 1.0), std::min(g + 0.3, 1.0), std::min(b + 0.3, 1.0));  // lighter than the shaft so it reads on the dark viewport
    text->SetFontSize(13);
    text->BoldOn();
    text->ShadowOff();
    text->ItalicOff();
    text->SetFontFamilyToArial();
    captions[i]->GetTextActor()->SetTextScaleModeToNone();
    captions[i]->SetHeight(0.05);  // fraction of the viewport
  }
}

void WorldAxes::fitTo(const double bounds[6]) const {
  if (!axes_) return;
  const double maxDim = std::max({bounds[1] - bounds[0], bounds[3] - bounds[2], bounds[5] - bounds[4]});
  const double length = maxDim * 0.12;
  axes_->SetTotalLength(length, length, length);

  // Keep the axes and their labels clear of the model corner: at 5% the labels drew over the edge cells.
  auto transform = vtkSmartPointer<vtkTransform>::New();
  const double offset = maxDim * 0.12;
  transform->Translate(bounds[0] - offset, bounds[2] - offset, bounds[4] - offset);
  axes_->SetUserTransform(transform);
}

void WorldAxes::show(vtkRenderer* renderer) const {
  if (!axes_) return;
  renderer->AddActor(axes_);
  marker_->SetEnabled(1);
  marker_->SetInteractive(0);
}
