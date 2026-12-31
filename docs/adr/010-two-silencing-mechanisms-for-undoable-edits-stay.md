# ADR 010: Undoable edits keep two silencing mechanisms

Status: Accepted (2026-12-31). Found by an architecture review of `main` at a8c97c9, candidate 1 (no code change).

## Context

`ProjectManager` pushes undoable edits through `EditValueCommand` with `EditApplied::OnPush`. Two helpers keep the
data's change signals from misfiring while the command applies:

- `applyTrackedByStack` (`ProjectManager.cpp`) sets `replacingData_`. Initial-condition and hard-data edits use it,
  because their data has a dirty backstop (see [ADR 009](009-dirty-tracking-keeps-replacing-data-flag.md)) that would
  otherwise mark the project Dirty after undo returns to the saved state.
- `pushWellEdit` blocks `wellData_` signals around the edit, so the push's first redo emits `wellsChanged` once.
  `WellData` has no dirty backstop.

The review asked whether one silent-apply helper could replace both.

## Decision

Keep both. No unified silent-apply helper is added.

## Reasons

- **They silence different things for different reasons.** One suppresses a dirty backstop; the other de-duplicates a
  signal. A merged helper's interface would have to explain both, so it would not be deeper.
- **A wrong choice fails a test.** ADR 009's mutation check shows `project_edits`, `vsp_roundtrip` and
  `project_workflow` fail when a backstop guard is removed. No defect hides behind the two-helper design.
- **The rule is written down.** ADR 009 Consequences state it for new edits.

## Consequences

- A future review should not re-suggest merging `applyTrackedByStack` and the `QSignalBlocker` in `pushWellEdit`.
- A new edit kind picks the helper by its data: dirty backstop means `applyTrackedByStack`; a multi-emit signal means
  blocking it, as wells do.

## Revisit when

- A third data type needs a silencing mechanism that fits neither helper.
- A wrong choice of helper ships without any test failing.

## Related

- [ADR 005](005-project-manager-keeps-one-interface.md), [ADR 009](009-dirty-tracking-keeps-replacing-data-flag.md).
- Architecture review of 2026-12-31, candidate 1.
