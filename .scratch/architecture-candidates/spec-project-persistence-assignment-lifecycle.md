# Project persistence, boundary-condition assignment, and replacement lifecycle

## Problem Statement

A Project represents the data a user expects to save and reopen, including Hard data. Currently, project files do not persist Hard data; successfully opening another Project clears the existing Hard data. Users can therefore lose access to measurements they expected to retain after saving and reopening a Project.

Boundary-condition assignment checks for an active Stress in several places. Different selection paths can consequently diverge in their outcomes or feedback. Project replacement also depends on notification and clean-state ordering shared between the Project and the GUI, making it difficult to change refresh behavior without affecting the Dirty state.

## Solution

Make Hard data part of the saved Project, retain compatibility with existing project files, and make failed loads preserve the open Project. Concentrate shared Boundary-condition assignment decisions while retaining the behavior of each selection action. Make Project replacement establish its correct Dirty state without requiring callers to understand incidental refresh notification ordering.

## User Stories

1. As a modeler, I want Hard data included when I save a Project, so that my measurements remain available when I reopen it.
2. As a modeler, I want every Hard data point's coordinates and measured properties restored, so that reopened data matches what I saved.
3. As a modeler, I want unmeasured optional properties to remain unset, so that missing measurements are not mistaken for zero.
4. As a modeler, I want an empty Hard data collection to round-trip, so that empty Projects reopen accurately.
5. As a modeler, I want Hard data changes to make the Project Dirty, so that I am prompted to save my work.
6. As a modeler, I want a successful save to mark the Project clean, so that the application reflects that my changes are saved.
7. As a modeler, I want existing project files to open without invented Hard data, so that older work remains usable.
8. As a modeler, I want a Project without saved Hard data to replace previous Hard data, so that measurements from different Projects are not mixed.
9. As a modeler, I want a failed or damaged-file load to preserve my open Project and its Hard data, so that a load failure does not destroy my work.
10. As a modeler, I want a failed save to leave the previous file intact, so that I can recover my last successful save.
11. As a modeler, I want existing saved view settings to survive a round trip, so that adding Hard data does not change my view.
12. As a modeler, I want corrupt Hard data sections rejected safely, so that invalid data does not partially replace my Project.
13. As a modeler, I want Hard data import and export to continue working, so that I can exchange measurements with other tools.
14. As a modeler, I want to assign a Boundary condition to selected eligible nodes when a Stress is active, so that the intended Stress contains the assignment.
15. As a modeler, I want a clear outcome when no Stress is active, so that I understand why an assignment did not occur.
16. As a modeler, I want an invalid or empty selection to avoid creating an edit, so that Undo and Dirty state reflect actual changes.
17. As a modeler, I want all-layer assignment to retain its existing node eligibility and propagation rules, so that an architectural change does not alter my model.
18. As a modeler, I want removal to retain its existing selection and propagation rules, so that it does not silently remove different assignments.
19. As a modeler, I want assignment and removal to remain undoable where they are undoable today, so that I can recover from mistakes.
20. As a modeler, I want assignment feedback to reflect the outcome, so that a failed action does not appear successful.
21. As a modeler, I want a new Project to display its own data and start clean, so that the previous Project's display and edit history do not linger.
22. As a modeler, I want a successfully loaded Project to start clean after its panels refresh, so that opening it does not immediately appear as an edit.
23. As a modeler, I want canceled or failed replacement to preserve the current Project and its Dirty state, so that I can continue my work.
24. As a modeler, I want an actual edit after replacement to mark the Project Dirty, so that refresh suppression does not conceal changes.
25. As a maintainer, I want replacement notifications and clean-state sequencing to have one owner, so that callers do not need to reconstruct ordering rules.
26. As a maintainer, I want behavior covered through existing user-facing seams, so that tests survive internal refactoring.

## Implementation Decisions

- Treat these as three related candidates: Hard data persistence, Boundary-condition assignment, and Project replacement sequencing. They may be delivered independently if their acceptance criteria remain intact.
- Preserve the accepted decisions that Model keeps its Qt and VTK dependencies, Undo commands remain in Module, and VTKView remains a coordinator. Do not modify solver code or solver behavior.
- Extend the existing project-file persistence seam to save and load all persisted Hard data point fields, including optional measurement presence. Define a format and compatibility strategy that reads existing supported project files, preserves saved view blocks, and rejects malformed or truncated new data safely. Do not silently claim that older application versions can read newly written files; establish and document actual compatibility.
- Load and validate the complete Project before committing replacement. Failure preserves the open Project, its Hard data, view, edit history, and Dirty state. Successful loading of an older file with no Hard data produces an empty collection.
- Retain atomic save behavior: a failed save must not damage the previous file. Hard data edits participate in Dirty tracking; programmatic replacement and panel refresh must not be mistaken for user edits.
- Keep Hard data CSV import and export available. No change to measurement semantics or solver use is implied.
- Concentrate common active-Stress and assignment decisions in the existing assignment path, using existing seams where practical. Preserve current selection, node eligibility, propagation, Undo, no-op, and removal behavior. The GUI remains responsible for presenting feedback; do not introduce a hypothetical adapter merely to extract code.
- Concentrate Project replacement notification and clean-state sequencing at an appropriate existing lifecycle seam. Preserve the identity of model objects where existing observers depend on it, and avoid treating real edits as refresh activity.
- Do not introduce a new public interface solely for testing. Resolve format details and internal ownership during implementation, recording any material compatibility decision alongside the change.

## Testing Decisions

- Tests assert observable behavior at the highest practical existing seam, including saved data, user-visible results, Project state, and Undo behavior. Avoid assertions about private helpers, call order, or incidental implementation details.
- Use project-file save/load tests, following the existing round-trip tests, for complete and empty Hard data, optional fields, older files, view blocks, corrupted or truncated data, failed saves, and failed-load rollback.
- Use existing viewport and selection workflows for Boundary-condition assignment and removal, with active and missing Stress, eligible and ineligible nodes, all-layer behavior, no-op actions, feedback, and Undo/redo.
- Use existing Project workflow tests through the main window for new and loaded Projects, canceled and failed replacement, panel refresh, preserved data, clean state after success, and Dirty state after a subsequent real edit.
- Run the repository's required build, test, and UI lint checks. Preserve and extend regression tests instead of replacing meaningful existing coverage.

## Out of Scope

- Solver code, solver input semantics, and solver-related issues.
- Restoring removed section-view or clipping features.
- Converting Model to plain C++, replacing Qt or VTK, or relocating Undo commands.
- Redesigning measurement values, changing existing Boundary-condition propagation semantics, or introducing an unrelated UI redesign.
- Creating GitHub issues as part of this specification.

## Further Notes

The current glossary describes Hard data as part of a Project, while existing project files omit it. Existing files must remain readable; the behavior of older application versions reading newly saved files depends on the chosen format and must be stated accurately. The assignment and replacement candidates are architectural improvements, so preserve existing behavior unless an independently agreed correction is necessary.
