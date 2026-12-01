#include "ViewStateIO.h"
#include "LegendPanel.h"
#include "VTKView.h"
#include "ViewPanel.h"
#include <QSignalBlocker>

namespace ViewStateIO {

ProjectViewState capture(const VTKView* view, const ViewPanel* viewPanel, const LegendPanel* legend) {
  ProjectViewState state;
  state.viewDirection = static_cast<qint32>(view ? view->getCurrentViewDirection() : ViewDirection::Top);
  state.minLayer = viewPanel ? viewPanel->getMinLayer() : 1;
  state.maxLayer = viewPanel ? viewPanel->getMaxLayer() : 1;
  state.showEdges = viewPanel ? (viewPanel->getShowCellBoundaries() ? 1 : 0) : 0;
  if (view) {
    view->getCameraProperties(state.camPos, state.focalPt, state.viewUp, state.camDistance);
  }
  if (legend) {
    state.materialVisibility = legend->getMaterialVisibilityStates();
    state.bcVisibility = legend->getBCVisibilityStates();
    state.wellTypeVisibility = legend->getWellTypeVisibilityStates();
  }
  return state;
}

void apply(VTKView* view, ViewPanel* viewPanel, LegendPanel* legend, const ProjectViewState& state) {
  if (view) {
    view->setView(static_cast<ViewDirection>(state.viewDirection));
    if (state.camDistance > 0.0 && state.camPos != state.focalPt)
      view->setCameraProperties(state.camPos, state.focalPt, state.viewUp, state.camDistance);
    view->setVisibleLayerRange(state.minLayer, state.maxLayer);
    view->onToggleCellBoundaries(state.showEdges != 0);
  }
  if (legend) {
    if (!state.materialVisibility.isEmpty())
      legend->setMaterialVisibilityStates(state.materialVisibility);
    if (!state.bcVisibility.isEmpty())
      legend->setBCVisibilityStates(state.bcVisibility);
    if (!state.wellTypeVisibility.isEmpty())
      legend->setWellTypeVisibilityStates(state.wellTypeVisibility);
  }
  if (viewPanel) {
    if (view && !view->cameraMatchesNamedView())
      viewPanel->showCustomView();
    else
      viewPanel->setViewDirection(static_cast<ViewDirection>(state.viewDirection));
    {
      const QSignalBlocker blocker(viewPanel);
      if (view)
        viewPanel->setLayerRange(state.minLayer, state.maxLayer, view->maxLayerCount());
      else
        viewPanel->setLayerRange(state.minLayer, state.maxLayer);
    }
    viewPanel->setShowCellBoundaries(state.showEdges != 0);
  }
}

} // namespace ViewStateIO
