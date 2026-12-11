#pragma once

#include <QString>

class QWidget;
class VTKView;

/// Applies a material or boundary condition to the current VTKView selection.
/// Each call returns the status-bar message to show and for how long.
namespace SelectionAssign {

struct Result {
  QString message;
  int timeoutMs{0};
};

/// Warns when nothing is picked or the write is rejected.
Result material(VTKView* view, int materialId, bool allLayers, QWidget* parent);

/// bcId -1 removes the BC. Warns and returns an empty message when no stress is active.
Result boundaryCondition(VTKView* view, int bcId, bool allLayers, QWidget* parent);

} // namespace SelectionAssign
