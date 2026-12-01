#include "SelectionAssign.h"
#include "VTKView.h"
#include <QMessageBox>

namespace SelectionAssign {

Result material(VTKView* view, const int materialId, const bool allLayers) {
  const int count = view->onAssignMaterialToSelection(materialId, allLayers);
  if (count == 0) return {};
  return {count == 1 ? QString("Assigned material to 1 cell")
                     : QString("Assigned material to %1 cells").arg(count),
          3000};
}

Result boundaryCondition(VTKView* view, const int bcId, const bool allLayers, QWidget* parent) {
  if (!view->hasActiveStress()) {
    QMessageBox::warning(parent, "No Active Stress",
                         "Please create and activate a stress period before assigning boundary conditions.\n\n"
                         "Go to: Stress Panel → Add Stress");
    return {};
  }

  if (bcId == -1) {
    const int count = allLayers ? view->onRemoveBCFromSelectionAllLayers() : view->onRemoveBCFromSelection();
    if (count == 0) return {};
    return {count == 1 ? QString("Removed boundary condition from 1 node")
                       : QString("Removed boundary condition from %1 nodes").arg(count),
            2000};
  }
  const int count = allLayers ? view->onAssignBCToSelectionAllLayers(bcId) : view->onAssignBCToSelection(bcId);
  if (count == 0) return {};
  return {count == 1 ? QString("Assigned boundary condition to 1 node")
                     : QString("Assigned boundary condition to %1 nodes").arg(count),
          3000};
}

} // namespace SelectionAssign
