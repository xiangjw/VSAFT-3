#pragma once

#include "ModuleExport.h"
#include <cstddef>
#include <memory>
#include <QUndoStack>

namespace Module {

class GridEditCommand;
class ProjectManager;
struct PreparedGridEdit;

class MODULE_API ProjectUndoStack : public QUndoStack {
  Q_OBJECT

public slots:
  bool undo();
  bool redo();

private:
  friend class ProjectManager;
  void recordGridEdit(std::unique_ptr<GridEditCommand> command, PreparedGridEdit& edit, size_t byteBudget);
  // Publish Qt's stack notifications after the model and history have both committed. Each one goes through
  // `invoke`, so a caller can isolate a failing listener.
  template <class Invoke>
  void publishState(const bool wasClean, const Invoke& invoke) {
    invoke([&] { emit indexChanged(index()); });
    invoke([&] { emit canUndoChanged(canUndo()); });
    invoke([&] { emit undoTextChanged(undoText()); });
    invoke([&] { emit canRedoChanged(canRedo()); });
    invoke([&] { emit redoTextChanged(redoText()); });
    if (isClean() != wasClean) invoke([&] { emit cleanChanged(isClean()); });
  }
  // A grid step publishes the stack signals, then tells the manager the grid changed.
  void publishGridStep(ProjectManager& manager, bool withCells, bool wasClean);
  bool step(bool forward);
  using QUndoStack::setIndex;
};

} // namespace Module
