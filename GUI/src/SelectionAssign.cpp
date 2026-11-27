#include "SelectionAssign.h"
#include "VTKView.h"
#include "ProjectManager.h"
#include <QMessageBox>

namespace SelectionAssign {

Result material(VTKView* view, const int materialId, const bool allLayers, const int layerMin, const int layerMax) {
  if (allLayers) {
    view->onAssignMaterialToSelectionAllLayers(materialId, layerMin, layerMax);
    return {QString("Assigned material to layers %1-%2").arg(layerMin).arg(layerMax), 3000};
  }
  view->onAssignMaterialToSelection(materialId);
  return {"Assigned material to selected cells", 2000};
}

Result boundaryCondition(VTKView* view, const int bcId, const bool allLayers, QWidget* parent) {
  auto& pm = Module::ProjectManager::instance();
  if (!pm.stressData().getCurrentStress()) {
    QMessageBox::warning(parent, "No Active Stress",
                         "Please create and activate a stress period before assigning boundary conditions.\n\n"
                         "Go to: Stress Panel → Add Stress");
    return {};
  }

  if (allLayers) {
    const auto& gridData = pm.gridData();
    int maxLayer = 0;
    switch (view->getCurrentViewDirection()) {
      case ViewDirection::Top:
      case ViewDirection::Bottom:
        maxLayer = gridData.nz();
        break;
      case ViewDirection::Front:
      case ViewDirection::Back:
        maxLayer = gridData.ny();
        break;
      case ViewDirection::Left:
      case ViewDirection::Right:
        maxLayer = gridData.nx();
        break;
    }

    if (bcId == -1) {
      view->onRemoveBCFromSelectionAllLayers(1, maxLayer);
      return {QString("Removed BC from all layers (1-%1)").arg(maxLayer), 3000};
    }
    view->onAssignBCToSelectionAllLayers(bcId, 1, maxLayer);
    return {QString("BC assigned to all layers (1-%1)").arg(maxLayer), 3000};
  }

  if (bcId == -1) {
    view->onRemoveBCFromSelection();
    return {"Removed BC from selected nodes", 2000};
  }
  view->onAssignBCToSelection(bcId);
  return {"BC assigned to boundary nodes", 3000};
}

} // namespace SelectionAssign
