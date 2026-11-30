# Grid replacement and cell identity through refinement

## Problem Statement

A project editor can replace the grid with either a uniform or a variable grid. Both paths must clear history and data keyed to the old grid while preserving project definitions. They implement those rules separately, so a change to one path can leave the other with different reset behavior.

Refinement and history replay also calculate source cell IDs independently. Those IDs determine which cells supply material assignments and hydraulic properties during refinement, and which later property edits carry across Undo and Redo. A change to cell numbering currently needs to account for both traversals.

## Solution

1. Give the project module one grid replacement policy. Uniform and variable grid creation validate and build their respective meshes, then use the shared policy to install the grid and update dependent project data.
2. Give the grid edit module one traversal that pairs each target cell with its source cell. Initial refinement uses those pairs to copy cell data. History replay uses the same traversal to reconcile live property changes with the restored snapshot.

## User Stories

1. As a project editor, I want uniform grid creation to honor the requested dimensions and spacing, so that the mesh starts at the expected origin and covers the intended extent.
2. As a project editor, I want variable grid creation to honor each axis's spacing and origin, so that I can place an uneven grid where I need it.
3. As a project editor, I want a rejected replacement to preserve my open grid and pending history, so that I can correct the request without losing work.
4. As a project editor, I want a successful replacement to clear Undo and Redo, so that neither can replay cell or node IDs from the old grid.
5. As a project editor, I want a successful replacement to mark the project dirty, so that I know the new grid needs saving.
6. As a project editor, I want the dirty indicator to stay dirty during replacement of an edited grid, so that clearing history does not briefly suggest my work is saved.
7. As a project editor, I want replacement cells to start with Material 1 and its properties, so that assignments and manual overrides from the old mesh do not attach to unrelated cells.
8. As a project editor, I want random field samples tied to the old grid cleared on replacement, so that the new grid does not reuse samples indexed for a different geometry.
9. As a project editor, I want the project to retain material and boundary condition definitions, well definitions, and well assignments, so that I can reuse them on the new grid.
10. As a project editor, I want every stress to drop its old node-to-BC assignments on replacement, so that a later switch of stress cannot activate stale assignments.
11. As a project editor, I want uniform initial head and concentration to survive replacement while per-node overrides are cleared, so that the new nodes start from the project defaults.
12. As a project editor, I want assignment refreshes to use the replaced grid and its updated assignments, so that the viewport and panels reflect the new mesh.
13. As a project editor, I want a refined cell to inherit data from the correct source cell on any axis, so that my material zones and hydraulic properties follow the grid.
14. As a project editor, I want an unassigned cell's children to remain unassigned and retain their inherited property values, so that neighboring material assignments do not leak into them.
15. As a project editor, I want Undo and Redo to restore the appropriate material assignments and hydraulic properties, so that I can move between grid resolutions without reassigning cells.
16. As a project editor, I want later manual property edits to follow the existing refinement rules during history replay, so that undoing a grid edit does not silently discard those edits.
17. As a project editor, I want a property explicitly set to the same value as its material to remain explicit through replay, so that a later material change does not overwrite my choice.
18. As a project editor, I want inherited and random properties to keep following the existing material and base-cell sample rules, so that a replay does not turn derived properties into overrides.
19. As a maintainer, I want both grid creation paths to share their replacement policy, so that a change to what survives has one implementation.
20. As a maintainer, I want refinement and replay to share the target-to-source cell traversal, so that a change to cell numbering has one implementation.

## Implementation Decisions

- Keep both existing ProjectManager creation methods and their validation, accepted limits, mesh builders, and return behavior. The uniform grid keeps its zero origin. The variable grid uses the supplied origin and axis spacing. Finish validation and mesh construction before applying the shared replacement policy.
- Give the shared policy ownership of installing dimensions, spacing, origin, and the prepared mesh in the existing project objects. Reset refinement and cell property overrides for the new grid. Preserve the existing initialization order that makes dimensions available before setting spacing.
- Preserve the existing dirty-state batching. Clear the history, replace cell assignments with Material 1, clear the old random fields, initialize cell properties through the existing material refresh behavior, clear node-to-BC assignments across all stresses, and clear per-node initial-condition overrides. Publish the existing assignment notifications after those updates. Preserve the uniform initial conditions and other project definitions.
- Keep the target-to-source traversal internal to the grid edit module. Use the existing directional cell maps and X-fastest numbering, including when both source and target already contain refined layers. Visit target cells in the same order and avoid retaining an additional full-grid mapping in undo history.
- Preserve the existing source selection when a layer changes subdivision count, including the fine-to-coarse direction during Undo. Keep the copying rules for initial refinement and the snapshot reconciliation rules for replay in their respective paths. Replay retains the existing distinction between inherited values, differing values, and explicit override masks. The traversal consumes the cell mapping and leaves node mapping with the existing implementation.
- Preserve snapshot contents, the history byte budget, and the existing prepare, commit, and notification order for grid edits. Follow ADR 001 by keeping the undo stack in Module and retaining Model's Qt and VTK dependencies. Follow ADR 002 by keeping view coordination in the GUI.

## Testing Decisions

- The confirmed test seam for both candidates is the existing ProjectManager grid operations and project undo stack. Drive grid creation, refinement, cell edits, Undo, and Redo through their existing entry points. Assert the resulting project state and observable notifications without testing private traversal or replacement helpers.
- Build on the existing replacement regressions for node overrides, undo history, and dirty notifications. Run a shared scenario through both grid creation methods. Seed history with pending Redo, material assignments and a manual cell override, BC assignments in multiple stresses, and uniform and per-node initial conditions. Check the new geometry, replacement assignments and properties, cleared node data and history, preserved definitions and uniform values, and final dirty state. Check representative rejected inputs against existing geometry and size-limit regressions.
- Build on the existing Z-axis material and node remapping tests and X-axis property replay tests. Exercise a non-cubic grid with distinct cell values across rows and layers. Refine along Y or Z with uneven subdivisions and check which cells inherit each assignment and override. Make a live property edit that the current replay rules carry across resolutions. Verify its expected target cell after Undo and Redo and check that neighboring cells keep their own values.
- Retain coverage for unassigned cells, explicit overrides equal to material values, inherited random samples, and grid-edit failure preservation. Reuse existing tests where they cover the requested behavior. Run the repository's full build, test, and UI lint check after implementation.

## Out of Scope

- Solver implementation, solver input export, and simulation algorithms.
- Section view, clipping, and viewport redesign.
- New public interfaces, project-file changes, or grid migrations.
- New refinement or node selection rules, a random field redesign, and changes to history retention or failure handling.

## Further Notes

Start with grid replacement. Its two entry points already share the reset behavior, and the existing project-edit tests provide a baseline. The cell traversal can be implemented and verified independently.
