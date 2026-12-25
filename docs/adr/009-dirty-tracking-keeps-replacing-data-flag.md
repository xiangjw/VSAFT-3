# ADR 009: Dirty tracking keeps the replacingData_ flag and the signal backstops

Status: Accepted (2026-12-24). Found by an architecture review of `main` at d36a13d, candidate 1.

## Context

[GLOSSARY](../../GLOSSARY.md) defines Dirty as: the undo stack is not at its clean state, or `nonUndoableDirty_` is
set. Four pieces in `Module` feed that rule:

- `markDirty()` sets `nonUndoableDirty_`; `markClean()` clears it.
- `commitHistoryClearingEdit` calls `markDirty()` because the stack cannot track a history-clearing edit.
- `dropUnless` (`UndoCommands.cpp`) calls `markDirty()` when an undo or redo fails to apply.
- Two signal backstops (`initialConditionsChanged`, `hardDataChanged`) call `markDirty()` for a write made outside an
  undo command, unless `replacingData_` is set. `replacingData_` is set by `newProject`/`load` and by
  `applyTrackedByStack`, whose writes the stack already tracks.

The review asked whether one "dirty policy" could replace the flag and the backstops.

## Decision

Keep `replacingData_` and both backstops. No dirty-policy object is added.

## Reasons

- **Deletion test.** Removing `replacingData_` moves the guard into every push site. Complexity spreads.
- **The backstops are load-bearing.** Mutation check on 2026-12-24: replacing the condition in each lambda with
  `false` makes `project_edits` and `vsp_roundtrip` fail (initial conditions), and `vsp_roundtrip` and
  `project_workflow` fail (hard data). Both are pinned.
- **Each other path has a test.** `removeWell_clearsHistoryAndStaysDirty`,
  `materialCommand_failedUndoKeepsProjectDirty`, `bcCommand_failedUndoKeepsProjectDirty`.
- **The rule is already written once** in GLOSSARY "Dirty" and in comments at each site.

## Consequences

- A future review should not re-suggest a dirty-policy object.
- A new undoable edit applies its data under `replacingData_` (as `applyTrackedByStack` does). Otherwise a backstop sets
  `nonUndoableDirty_` and the project stays Dirty after undo returns to the saved state.

## Revisit when

- A fifth route sets or clears dirty state.
- A backstop mutation stops failing any test.

## Related

- [ADR 005](005-project-manager-keeps-one-interface.md): dirty tracking is a shared concern of `ProjectManager`.
- Architecture review of 2026-12-24, candidate 1 (no code change).
