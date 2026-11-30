#include "SelectionAssign.h"
#include "VTKView.h"
#include "GridLayers.h"
#include "ProjectManager.h"
#include <QMessageBox>

namespace SelectionAssign {

Result material(VTKView* view, const int materialId, const bool allLayers, const int layerMin, const int layerMax) {
  if (allLayers) {
    if (!view->onAssignMaterialToSelectionAllLayers(materialId, layerMin, layerMax)) return {};
    return {QString("Assigned material to layers %1-%2").arg(layerMin).arg(layerMax), 3000};
  }
  if (!view->onAssignMaterialToSelection(materialId)) return {};
  return {"Assigned material to selected cells", 2000};
}

Result boundaryCondition(VTKView* view, const int bcId, const bool allLayers, QWidget* parent) {
  auto& pm = Module::ProjectManager::instance();
  if (!view->hasActiveStress()) {
    QMessageBox::warning(parent, "No Active Stress",
                         "Please create and activate a stress period before assigning boundary conditions.\n\n"
                         "Go to: Stress Panel → Add Stress");
    return {};
  }

  if (allLayers) {
    const auto& gridData = pm.gridData();
    const int maxLayer =
        GridLayers::forView(view->getCurrentViewDirection(),
                            {gridData.refinedNx(), gridData.refinedNy(), gridData.refinedNz()}).maxCellLayers;

    if (bcId == -1) {
      if (!view->onRemoveBCFromSelectionAllLayers(1, maxLayer)) return {};
      return {QString("Removed BC from all layers (1-%1)").arg(maxLayer), 3000};
    }
    if (!view->onAssignBCToSelectionAllLayers(bcId, 1, maxLayer)) return {};
    return {QString("BC assigned to all layers (1-%1)").arg(maxLayer), 3000};
  }

  if (bcId == -1) {
    if (!view->onRemoveBCFromSelection()) return {};
    return {"Removed BC from selected nodes", 2000};
  }
  if (!view->onAssignBCToSelection(bcId)) return {};
  return {"BC assigned to boundary nodes", 3000};
}

} // namespace SelectionAssign
