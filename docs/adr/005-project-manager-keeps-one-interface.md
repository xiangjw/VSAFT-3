# ADR 005: ProjectManager keeps one interface

Status: Accepted (2026-12-03). Found by an architecture review of `main` at 18ebe1d.

## Context

`ProjectManager.h` declares about 130 public members across materials, boundary conditions, wells, stresses,
hard data, initial conditions and undo. The review asked whether per-domain facades (wells and stresses, hard
data) reached through `instance()` would shrink the surface a change touches.

## Decision

`ProjectManager` keeps one interface. No per-domain facades are added, and the writable Model accessors stay.

## Reasons

- **The domains are thin.** Wells, hard data and `moveStress` validate, then push an undo command (`pushWellEdit`,
  `pushHardDataEdit`, `EditValueCommand`), or call `commitHistoryClearingEdit` for a history-clearing edit. What is
  worth keeping in one place is shared: the undo commands (`EditStressCommand`, `EditInitialConditionsCommand`),
  `commitHistoryClearingEdit`, dirty tracking, and the rule that `removeWell` also removes the well from every stress.
- **Deletion test.** A facade would pass calls back into that machinery. Deleting it would make nothing
  disappear.
- **No second adapter.** Each split would have one implementation, so the seam would be hypothetical.
- **Change signals already sit in the Model objects.** `wellsChanged`, `stressesChanged`, `hardDataChanged` and
  `initialConditionsChanged` belong to the Model classes, and the GUI connects to them directly.
- **The writable accessors are not used to bypass undo.** The GUI does not write wells, hard data or initial
  conditions through them. Only the undo commands in `UndoCommands.cpp` and test setup do, so removing
  them would rework fixtures without fixing a defect.

## Consequences

- `tst_project_edits.cpp` stays large; splitting it by topic is possible without production changes (see
  [ADR 003](003-project-manager-stays-a-singleton.md)).
- `assignWellToStress`, `removeWellFromStress` and `setNodeInitialState` have no non-test callers. They share
  the undoable path the GUI uses, so tests that call them exercise the real write path. They stay.
- Every `ProjectManager` edit method except the history-clearing ones (GLOSSARY) pushes an undo command, including
  hard-data edits and `moveStress` ([#283](https://github.com/xiangjw/VSAFT-3/issues/283)). A direct write to the
  hard-data or initial-condition Model data bypasses this: it marks the project Dirty but cannot be undone. Nothing
  enforces the split; review checks new edit methods. The interface did not change.

## Revisit when

- One domain gains undo or validation rules large enough to stand alone.
- A second consumer needs one domain without the rest (the same trigger as ADR 003).

## Related

- [ADR 001](001-model-qt-vtk-and-undo-in-module.md)
- [ADR 003](003-project-manager-stays-a-singleton.md)
- [GLOSSARY.md](../../GLOSSARY.md): History-clearing edit
