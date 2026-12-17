# ADR 004: Legend colour edits and Material display names stay in GUI

Status: Accepted (2026-12-03). Found by an architecture review of `main` at b73a3e5.

## Context

The legend panel's colour changes are handled by two lambdas in `GUI/src/MainWindowUI.cpp`. Each one copies
the record, sets the colour, and calls the existing `ProjectManager::updateBC` or `updateMaterial`. The cell
info panel's name lookup, `materialDisplayName`, sits in the same file. It returns "Not_Used" for Material 0 and
"ID n (Not Found)" when the Material is missing.

The review asked whether to move the colour writes and the display-name lookup behind Module methods, so the
wording could be tested without a window.

## Decision

The colour writes and `materialDisplayName` stay in `MainWindowUI.cpp`. No new `ProjectManager` methods or Module
interface are added for them.

## Reasons

- **Already thin.** Each colour lambda is a copy, a setter and one existing Module call. The Module interface
  (`updateBC`, `updateMaterial`) already exists; a second one would add a seam with nothing varying across it.
- **Deletion test.** Moving about 20 lines leaves the complexity where it was. It only changes which file holds it.
- **One consumer.** `materialDisplayName` has two callers, both in the hover and click handlers of the same file.
  No second consumer needs the name.

## Consequences

- The "Not_Used" and "(Not Found)" wording is covered only through the window, which the review accepted because
  the wording is display text.
- Mapping a Module result status to dialog text stays in the GUI by the same reasoning. `GridPanel::onApplySpacing`
  turns each `GridAxisEditStatus` into one fixed message. The status rules are already tested in the Module, and the
  message table has one consumer. Moving it would relocate display text without simplifying it. The same applies to
  the output-times import messages in `ControlPanel::onImportOutputTimes`. Both were dropped in the 2026-12-17 review.
- A future review should not re-suggest moving these edits to Module unless one of the triggers below holds.

## Revisit when

- A second consumer needs the Material display name (an export, a report, or a non-GUI caller).
- A colour edit gains a rule that tests must reach without a window (validation, or undo grouping).

## Related

- [ADR 002](002-split-vtkview.md), rule 1 and Phase 4 (narrowing the GUI surface)
- [ADR 003](003-project-manager-stays-a-singleton.md)
- Architecture review of 2026-12-03, candidate 2 (dropped)
