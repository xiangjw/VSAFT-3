# Project edit and file-section locality

## Problem Statement

People editing a project need accurate feedback about whether a boundary-condition edit changed anything, and they need every real material edit to leave the project marked dirty. They also need project files to remain reliable as optional data sections are added.

Today, boundary-condition change detection is repeated in the view and project edit code. A material-add path in the panel mutates material data and marks the project dirty as separate steps. Project-file section tags and their interpretation are distributed across file framing and body serialization. These splits make it easy for behavior, feedback, and verification to drift when the project changes.

## Solution

Deepen the existing project edit and project-file modules in three focused areas:

1. Make boundary-condition assignment and removal outcomes originate from the edit that determines whether a change occurred, so the view can report the actual outcome.
2. Bring material mutation, validation, and dirty tracking together at the project edit seam for the material paths that share those responsibilities.
3. Concentrate shared optional project-section knowledge so file framing, reading, and writing remain consistent as sections evolve.

Keep existing user-visible behavior and project-file compatibility. The work should simplify responsibility where it is actually shared; a new pass-through module or a registry containing only constants is not a goal.

## User Stories

1. As a project editor, I want assigning a boundary condition to eligible selected nodes to report success when assignments change, so that I can trust the feedback.
2. As a project editor, I want an assignment that already matches the selected nodes to be treated as unchanged, so that feedback does not claim a change that did not happen.
3. As a project editor, I want invalid boundary-condition assignments to be rejected without changing the project, so that existing data remains safe.
4. As a project editor, I want a missing active stress to prevent a boundary-condition edit, so that assignments are not attached to the wrong stress.
5. As a project editor, I want selection-based boundary-condition assignments to continue using eligible boundary nodes, so that existing assignment behavior is preserved.
6. As a project editor, I want removal to continue applying to selected nodes according to current rules, so that existing removal behavior is preserved.
7. As a project editor, I want edits propagated through layers to retain their current direction and extent, so that existing workflows behave consistently.
8. As a project editor, I want undo and redo to restore the previous and new boundary-condition assignments, so that I can correct mistakes.
9. As a project editor, I want a no-op boundary-condition edit to preserve redo history, so that an unchanged action does not discard future work.
10. As a project editor, I want selection overlays and status feedback to remain consistent after an edit, so that I can see the result.
11. As a project editor, I want adding a valid material to mark the project dirty, so that I know it needs saving.
12. As a project editor, I want invalid material edits to be rejected without marking an unchanged project dirty, so that dirty state reflects real work.
13. As a project editor, I want a material edit that makes no actual change to leave dirty state and undo history unchanged, so that the project state remains meaningful.
14. As a project editor, I want material selection and presentation to continue updating after an addition, so that I can immediately work with the new material.
15. As a project editor, I want saving after material edits to establish a clean state, so that subsequent changes can be distinguished.
16. As a project editor, I want existing material-edit behavior, including whether an operation is undoable, to remain consistent, so that this refactor does not change my workflow.
17. As a project editor, I want a saved project to restore its optional sections, including initial conditions, random fields, cell properties, and hard data, so that my work survives reopening.
18. As a project editor, I want supported older projects without optional sections to continue loading, so that existing work remains accessible.
19. As a project editor, I want malformed or truncated optional sections to be rejected, so that damaged data is not silently accepted.
20. As a project editor, I want a failed load to preserve the open project, so that a damaged file does not destroy my current work.
21. As a project editor, I want the view block to remain distinguishable from project body sections, so that an invalid offset cannot hide project data.
22. As a project editor, I want failed saves to preserve an existing project file and leave the project dirty, so that I can retry safely.
23. As a maintainer, I want the same section knowledge used by file framing and body serialization, so that adding a section requires fewer coordinated changes.
24. As a maintainer, I want behavioral tests at existing project edit and file seams, so that implementation details can change without losing coverage of user-visible behavior.

## Implementation Decisions

- Retain the existing project edit seam as the source of truth for boundary-condition assignment and removal outcomes. Distinguish a changed edit, an unchanged edit, and a rejected edit sufficiently for callers to present the correct feedback; choose the precise representation during implementation.
- Preserve validation, undo and redo, active-stress handling, selection clearing, overlay updates, and error presentation. A no-op must not discard redo history or falsely mark the project dirty.
- Keep selection propagation and user-facing presentation in the GUI. Preserve the accepted view-coordinator decision: project writes remain coordinated by the view, assignment filters to boundary nodes, removal does not, and propagation retains its existing extent. Do not change the intentionally unused layer-range arguments as part of this work.
- Route material paths that share project-edit validation and dirty tracking through the existing project edit responsibility. Inspect callers before changing them; preserve existing validation, presentation, identifiers, and undoability. Do not claim that every material operation already has a common implementation.
- Keep material change detection and dirty tracking aligned: actual accepted changes dirty the project; rejected or unchanged operations do not. Retain clean-state behavior after save.
- Concentrate optional-section recognition and the rules shared by project-file framing and project-body read/write. Keep existing section ordering, optionality, limits, offset checks, and serialized representation unless a separate compatibility decision is made.
- Preserve bounded project-body reads, atomic save behavior, transactional project replacement, and the validation that prevents a body-section tag from being hidden at the view offset.
- Existing supported project files must continue to load and round-trip with the same semantics. Files containing newly added hard data may remain unreadable by older application versions, as already documented; do not introduce another format change.
- Honor the accepted decisions that Model retains its Qt/VTK dependencies, undo remains in Module, and VTKView remains the view coordinator. Do not add a hypothetical adapter seam where there is only one actual adapter.
- Respect the existing separation between project editing and solver code. No solver implementation or solver input/export behavior is part of this work.
- These are three independently reviewable deepening opportunities; implement only changes that improve locality and leverage at the existing seam, and avoid introducing a pass-through abstraction.

## Testing Decisions

- Good tests exercise externally observable behavior through the highest practical existing seam, rather than asserting private helpers, internal classes, or the shape of an implementation.
- At the project edit seam, test changed, unchanged, and rejected boundary-condition assignment and removal, including active stress, undo/redo, dirty state, and preservation of redo history. Existing project edit tests are prior art.
- Retain focused VTKView tests for node selection, boundary-node filtering, propagation, outcomes, overlays, and feedback. Existing VTKView tests are prior art; preserve the accepted differences between assignment and removal.
- At the project edit seam, cover valid, invalid, and unchanged material operations and their effect on dirty state. Add or adapt a panel-level test for the add-material user flow where the existing test setup supports it. Existing project edit and GUI tests are prior art.
- At the project-file seam, cover round trips for optional sections, supported older files without them, invalid tags and offsets, malformed or truncated data, failed-load preservation, and failed-save behavior. Existing project-file round-trip and workflow tests are prior art.
- Prefer adapting existing behavioral tests to the deepened seams instead of duplicating implementation-level assertions. Do not add artificial adapters solely to make the implementation testable.
- Run the repository's prescribed build, test, and UI lint verification for the completed change.

## Out of Scope

- Changes to solver code, solver-input/export behavior, or simulation algorithms.
- Restoring removed section-view or clipping features.
- Altering boundary-condition layer propagation or the filtering difference between assignment and removal.
- New project-file versions, intentional wire-format changes, or a migration policy for older application versions.
- Making Model independent of Qt or VTK, moving undo into Model, or reopening the VTKView split.
- A general rewrite of all project editing or persistence.

## Further Notes

The three candidates came from a review of recent project lifecycle, grid edit, and view changes. They should be evaluated independently against the deletion test: if deleting a proposed module merely removes a pass-through, do not introduce it. File-section consolidation should proceed only if it owns meaningful shared rules rather than a duplicate list of constants.
