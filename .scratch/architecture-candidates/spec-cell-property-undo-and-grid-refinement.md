# Cell-property undo and grid refinement

## Problem Statement

Project editors expect Undo to restore their hand-set hydraulic properties after a grid edit or material reassignment. They also expect properties inherited from a material to follow later changes to that material. Grid undo and material-assignment undo each decide which values to restore. Both decisions have to account for refined cells, random properties with the same mean, and explicit edits whose values match the material. Maintaining those rules in two places makes future changes prone to drift.

The grid spacing and refinement table displays each layer's actual subdivision count. To apply those values, GridPanel currently compares them with the stored counts and translates them into the lower-level edit operation's instructions. A project editor may see a warning about coordinates when the actual problem is that the proposed Grid is too large. The edit operation has the information needed to distinguish those failures.

## Solution

1. Share the hydraulic-property classification and restoration rules used by grid history and material-assignment history. Keep each undo command responsible for the edit it represents and let grid history continue to store sparse snapshots.
2. Let Module interpret the subdivision counts shown in the grid editor and report what happened when Apply ran. GridPanel presents the outcome and leaves rejected entries available for correction. An accepted spacing or refinement change remains one undoable edit.

## User Stories

1. As a project editor, I want Undo after refinement to restore hand-set hydraulic properties, so that I recover my previous cell values.
2. As a project editor, I want Undo after material reassignment to restore the previous material and its cell overrides, so that I can reverse an assignment without losing my edits.
3. As a project editor, I want a saved random override to retain its variance, seed, and correlation settings even when its mean matches the material, so that its statistical definition survives Undo.
4. As a project editor, I want an explicit override that matches the material's current value to stay explicit through Undo and Redo, so that a later material edit cannot accidentally replace it.
5. As a project editor, I want hydraulic properties inherited from a material to follow its current definition through Undo and Redo, so that reversing one command preserves later material edits.
6. As a project editor, I want a refined cell to sample inherited random properties using its base cell, so that undoing a grid or assignment edit preserves the intended random field.
7. As an inverse modeler, I want inherited hydraulic properties to retain the current Inverse model behavior during restoration, so that Undo respects which properties are being estimated.
8. As a project editor, I want cells without a material assignment to retain their stored values and defaults through Undo, so that no material definition is assumed for them.
9. As a project editor opening a legacy Project, I want recoverable manual differences to survive grid and assignment edits even when explicit override information is absent, so that older work remains editable.
10. As a project editor, I want material-assignment Redo to capture hand edits made after the previous Undo, so that the next Undo restores what Redo actually replaced.
11. As a project editor, I want material reassignment and its undo to continue updating dependent views, so that the displayed assignments and properties reflect the Project.
12. As a project editor working on a large Grid, I want undo history to stay within its existing memory budget, so that retaining these rules does not make ordinary refinement impractical.
13. As a project editor, I want the refinement column to keep showing the actual subdivision count, so that I can understand the current Grid before editing it.
14. As a project editor, I want to edit spacing beside an unchanged subdivision count, so that I can resize a layer without changing its refinement.
15. As a project editor with a supported legacy split above the current limit, I want Apply to accept that unchanged count, so that I can edit spacing or another layer.
16. As a project editor, I want a supported replacement subdivision count to take effect in the selected axis, so that I can refine a layer using the table.
17. As a project editor, I want an attempt to enter 1 for a refined layer to identify that layer and the unsupported operation, so that I can correct the entry.
18. As a project editor, I want an invalid size or subdivision count to identify the offending row, so that I can correct the request without re-entering the table.
19. As a project editor, I want an oversized refined Grid to produce a size-limit warning, so that I know to reduce the requested subdivisions.
20. As a project editor, I want a coordinate-spacing warning when the requested geometry would collapse distinct coordinates, so that I know which kind of input to revise.
21. As a project editor, I want a rejected Apply to preserve my inputs and the existing Project, so that I can correct the request and retry.
22. As a project editor, I want spacing and refinement accepted together to undo and redo together, so that the history reflects one Apply action.
23. As a project editor, I want an unchanged Apply to preserve dirty state and redo history, so that checking the table does not interfere with earlier work.
24. As a project editor, I want Apply feedback to reflect whether spacing or subdivision counts actually changed, so that I can tell what happened to the Grid.
25. As a project editor, I want accepted grid edits to continue carrying material assignments, boundary conditions, and initial-condition overrides to the appropriate cells and nodes, so that editing geometry preserves the modeling work the current remapping rules can retain.
26. As a maintainer, I want both undo paths to share the same restoration rules and the grid editor to have one owner for refinement interpretation, so that I can change those rules in one place and verify them through the existing project edit workflows.

## Implementation Decisions

- Follow ADR 001. Keep project edit policy and undo commands in Module, with Model retaining its Qt and VTK dependencies. Follow ADR 002 for GUI coordination and view refresh.
- Share the behavior that determines which stored hydraulic properties to restore and overlays those properties on the appropriate material-derived values. Reuse the shared property comparison and base-cell mapping. Preserve the existing distinction between explicitly recorded override bits and differences inferred from stored values. Retain legacy comparison behavior, including the treatment of a NaN mean.
- Evaluate inherited values against the effective material baseline when capturing properties. On restoration, derive inherited values from the current material definition using the applicable model type and base-cell sample. Restore the saved properties selected by the captured mask and restore the explicit mask separately.
- Preserve unassigned cell values and exact defaults. Grid history still owns sparse snapshot omission, assignment runs, node snapshots, remapping, and byte-budget accounting. Material-assignment history still owns the affected cells, previous assignments, and recapture at Redo. Preserve each command's notification behavior.
- GridPanel parses the table and submits displayed subdivision counts as signed integers. Module interprets the current and requested counts on the selected axis. Keeping a stored count is valid even if that count exceeds the limit for a new split. A new split must be within the supported range. Entering 1 on a currently refined layer is an unsupported removal.
- Use the existing grid edit transaction for the table operation. Preserve the lower-level apply contract for existing callers, including its meaning of 1 as an instruction to keep the current split. Validate signed input before narrowing it to the stored representation.
- Give GridPanel a Module outcome sufficient to distinguish an unchanged request, an applied edit, and a rejection. For applied edits, identify the actual spacing or refinement change. For rejections, distinguish invalid row values and unsupported removal from mesh-size limits, unrepresentable coordinates, and other edit failures. Return the affected row where available. GridPanel owns user-facing wording and keeps the table intact on rejection.
- Define a successful change as one atomic project edit with one undo entry and the existing grid and assignment notifications. Unchanged or rejected requests preserve geometry, assignments, dirty state, and undo and redo history. Preserve current remapping and refresh behavior for accepted edits.

## Testing Decisions

- Test observable results through existing ProjectManager grid edit, material assignment, and undo/redo entry points. Assert material assignment, values, explicit override behavior, and relevant notifications through those interfaces. Keep assertions independent of shared helper names or snapshot representation.
- Reuse the paired project-edit regressions for matching-mean random overrides and matching-value explicit overrides. Retain coverage of later material edits, refined base-cell sampling, unassigned defaults, intervening edits before Redo, and the grid undo memory budget. Add coverage only where an important supported case lacks it.
- Verify refinement interpretation and transaction outcomes through the Module project edit seam. Existing one-step Apply, unchanged subdivision, mesh limit, collapsed coordinate, failed commit, and remapping tests provide prior art. Include an unchanged legacy subdivision above the current limit, a newly requested out-of-range subdivision, and a request to remove an existing split. Check that a rejected or unchanged request preserves dirty state and pending Redo.
- Use the existing GridPanel widget test seam to exercise Apply from the table. Check that spacing can be applied beside an unchanged legacy split and that a size-limit rejection and a coordinate rejection produce distinct feedback. Verify that rejected entries remain available for correction. Keep the main validation matrix in Module tests.
- Run the repository's prescribed build, test, and UI lint verification after implementation.

## Out of Scope

- Solver code, solver input export, and simulation algorithms.
- Section view, clipping, and changes to VTKView's camera or coordination responsibilities.
- New project-file versions, serialized override formats, or changes to legacy project loading rules.
- Support for removing an existing layer split through the grid editor.
- Changes to bulk property assignment, the generation of random fields, or the general undo architecture.

## Further Notes

The two candidates can be implemented and reviewed independently. The cell-property work is the first priority because both undo paths already exercise the shared rules through paired regression tests. The grid editor work delivers clearer Apply feedback at the existing Module boundary.
