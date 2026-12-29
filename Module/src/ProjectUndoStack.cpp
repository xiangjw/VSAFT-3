#include "ProjectUndoStack.h"
#include "GridEditLifecycle.h"
#include "ProjectManager.h"
#include <QSignalBlocker>

namespace Module {

bool ProjectUndoStack::undo() {
  return step(false);
}

bool ProjectUndoStack::redo() {
  return step(true);
}

void ProjectUndoStack::publishGridStep(ProjectManager& manager, const bool withCells, const bool wasClean) {
  publishState(wasClean, [](const auto& emitSignal) { emitSignal(); });
  manager.notifyGridEdit(withCells);
}

bool ProjectUndoStack::step(const bool forward) {
  if (forward ? !canRedo() : !canUndo()) {
    return true;
  }
  const auto* grid = dynamic_cast<const GridEditCommand*>(command(index() - (forward ? 0 : 1)));
  const bool wasClean = isClean();
  // Qt advances even when a command's void undo/redo fails. Prepare and restore the grid before that call.
  try {
    const QSignalBlocker quiet(grid ? this : nullptr);
    if (grid) {
      const_cast<GridEditCommand*>(grid)->restore(forward);
    }
    if (forward) {
      QUndoStack::redo();
    } else {
      QUndoStack::undo();
    }
  } catch (...) {
    return false;
  }
  if (grid) {
    publishGridStep(*grid->manager_, grid->before_.withCells, wasClean);
  }
  return true;
}

} // namespace Module
