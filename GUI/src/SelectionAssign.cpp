#include "SelectionAssign.h"
#include "VTKView.h"
#include "SelectionEdit.h"
#include <QMessageBox>

namespace SelectionAssign {

Result material(VTKView* view, const int materialId, const bool allLayers, QWidget* parent) {
  const auto edit = view->editPickedMaterial(materialId, allLayers);
  using Outcome = SelectionEdit::Outcome;
  switch (edit.outcome) {
    case Outcome::NothingPicked:
      QMessageBox::information(parent, "Assign Material", "No cells selected.");
      return {};
    case Outcome::Rejected:
      QMessageBox::warning(parent, "Assign Material", "Could not assign material to the selected cells.");
      return {};
    case Outcome::Unchanged:
    case Outcome::NoActiveStress:
    case Outcome::NoBoundaryNodes:
      return {};
    case Outcome::Changed:
      break;
  }
  return {edit.count == 1 ? QString("Assigned material to 1 cell")
                          : QString("Assigned material to %1 cells").arg(edit.count),
          3000};
}

Result boundaryCondition(VTKView* view, const int bcId, const bool allLayers, QWidget* parent) {
  const auto edit = view->editPickedBoundaryCondition(bcId, allLayers);
  using Outcome = SelectionEdit::Outcome;
  switch (edit.outcome) {
    case Outcome::NoActiveStress:
      QMessageBox::warning(parent, "No Active Stress",
                           "Please create and activate a stress period before assigning boundary conditions.\n\n"
                           "Go to: Stress Panel → Add Stress");
      return {};
    case Outcome::Rejected:
      if (bcId != -1)
        QMessageBox::warning(parent, "Assign Boundary Condition",
                             "Could not assign the boundary condition to the selected nodes.");
      return {};
    case Outcome::NothingPicked:
    case Outcome::NoBoundaryNodes:
    case Outcome::Unchanged:
      return {};
    case Outcome::Changed:
      break;
  }
  const int count = edit.count;
  if (bcId == -1) {
    return {count == 1 ? QString("Removed boundary condition from 1 node")
                       : QString("Removed boundary condition from %1 nodes").arg(count),
            2000};
  }
  return {count == 1 ? QString("Assigned boundary condition to 1 node")
                     : QString("Assigned boundary condition to %1 nodes").arg(count),
          3000};
}

} // namespace SelectionAssign
