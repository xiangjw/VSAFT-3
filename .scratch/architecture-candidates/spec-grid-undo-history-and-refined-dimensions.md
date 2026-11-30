# Grid undo history and refined dimensions

## Problem Statement

When a project editor changes grid spacing or refinement, the updated mesh and its Undo entry must become visible together. Grid editing currently accounts for retained history, manages Qt stack signals, and publishes the completed edit. The undo stack handles related coordination when replaying a grid edit. Keeping these rules in two places makes it easier for Apply, Undo, and Redo to diverge.

Grid refinement and project loading each calculate the number of cells and nodes before building a mesh. They repeat the arithmetic while enforcing distinct limits. Interactive refinement caps mesh size, and project loading accepts supported legacy grids when their indices fit and memory permits. Maintainers need one definition of the counts so changes to subdivision handling preserve both workflows.

## Solution

1. Give the existing Module undo stack ownership of recording grid edits alongside its existing responsibility for replay. Keep mesh preparation and commit with the grid edit and retained snapshot sizing with the command.
2. Share the calculation of refined dimensions and checked cell and node counts between grid editing and project loading. Each caller applies its existing rules to those counts.

## User Stories

1. As a project editor, I want a combined spacing and refinement Apply to create one Undo entry, so that I can reverse the entire edit at once.
2. As a project editor, I want Undo and Redo to restore the appropriate grid and assignments together, so that the mesh and project data agree.
3. As a project editor, I want view updates and history controls to observe the same completed grid edit, so that the display and available actions agree.
4. As a project editor, I want a spacing-only edit to keep its existing refresh behavior, so that changes to cell and node numbering are signaled only where appropriate.
5. As a project editor, I want a failed grid edit to preserve the open mesh and pending Redo, so that I can retry or resume earlier work.
6. As a project editor, I want a failed Undo or Redo to preserve the grid and history position, so that I can retry the same action.
7. As a project editor, I want a rejected or unchanged Apply to preserve the dirty state, so that the save indicator reflects actual edits.
8. As a project editor, I want a real new edit after Undo to discard pending Redo and count only retained applied commands against the byte budget, so that obsolete entries cannot force usable history out.
9. As a project editor working with dense boundary conditions or initial-condition overrides, I want the byte budget to limit retained grid history, so that large edits remain practical.
10. As a project editor, I want the newest accepted edit to remain undoable when old history has to be cleared, so that I can reverse my latest action.
11. As a project editor, I want the project to remain dirty when history drops the saved position, so that the save indicator still prompts me to save.
12. As a project editor, I want material and boundary-condition commands to work alongside grid history, so that Undo and Redo follow the order of my edits.
13. As a project editor, I want refinement to be checked against both cell and node limits before the mesh is built, so that I can revise an oversized request without disturbing the project.
14. As a project editor, I want a valid grid at the accepted size limit to remain eligible, so that a counting change does not reduce the supported grid size.
15. As a project editor opening a legacy project, I want missing entries and entries of zero or one to count as unsplit layers, so that the saved grid rebuilds with the intended dimensions.
16. As a project editor editing spacing on a supported legacy grid, I want to keep its existing subdivisions, so that opening an older project still lets me adjust its geometry.
17. As a project editor, I want supported legacy grids above the interactive cell or node limit to open when memory and index range permit, so that I can keep working with existing projects.
18. As a project editor, I want an unrepresentable saved grid to be rejected before mesh allocation, so that my open project and its history survive a failed load.
19. As a project editor, I want valid node IDs near the end of a refined grid to remain usable for boundary conditions and initial-condition overrides, so that their saved assignments survive reopening.
20. As a maintainer, I want both workflows to compute refined dimensions through one module, so that a change to layer interpretation affects both callers consistently.

## Implementation Decisions

- Follow ADR 001. Keep project undo and redo in Module and retain Model's Qt and VTK dependencies. Keep VTKView's role as view coordinator under ADR 002.
- Deepen the existing project undo stack around grid command recording and replay. It owns choosing which entries count toward the byte budget, applying the history policy, managing stack notification suppression, and publishing the completed history change.
- The grid edit owns validation, geometry preparation, remapping, random field updates, and mesh commit. The command owns its retained snapshot footprint. Keep all fallible preparation before the final commit and preserve the order that makes the new history and project data visible together.
- Calculate the recording budget from applied grid commands and the new command. Preserve the existing count limit, byte-budget threshold, redo invalidation, history clearing behavior, and dirty tracking when the clean position is discarded.
- Preserve the spacing-only and refinement notification differences, existing Apply outcomes, and the behavior of other undo commands. A failed or unchanged action preserves history, dirty state, and project data.
- Share subdivision expansion and checked cell and node products. A layer contributes one cell when its subdivision is missing, zero, or one. A larger subdivision contributes its displayed count. Use the base dimensions to account for omitted legacy entries. Reject unrepresentable products before multiplication can overflow or a mesh can be allocated.
- Retain the existing interactive size checks for newly created grids and changes to refinement, including the separate conditions under which cell and node limits apply. Preserve spacing edits that keep existing subdivisions on supported legacy grids.
- Keep project-file validation responsible for decoding and validating the saved arrays, the base-grid limit, the index range for refined cells and nodes, and the available-memory check. Use the validated refined node count when checking saved node-indexed project data. Preserve the existing behavior when an available-memory estimate is unavailable.
- Preserve the existing project-file representation, transactional replacement, and validation of coordinates. Each candidate should remove repeated responsibility from its callers and can be implemented independently.

## Testing Decisions

- Exercise the existing ProjectManager grid-edit and undo stack seams. Assert the mesh, spacing, subdivisions, assignments, history state, and dirty state visible after each action. Use public notifications to verify that observers see the committed mesh and stack together. Retain the existing failure-injection test for Apply, Undo, and Redo.
- Use the project-edit tests for one-step Apply, spacing-only notifications, redo entries excluded from the byte budget, dense retained overrides, and dirty state after history clears. Verify ordinary commands interleaved with grid edits through the same undo stack. Keep existing snapshot-cost checks where their assertions measure a resource requirement.
- At the same project-edit seam, retain coverage for oversized grid creation and refinement that fits the cell limit but exceeds the node limit. Check that the rejection preserves the old grid and history and that an allowed edit still applies. Keep the existing GridPanel regression for spacing beside an unchanged legacy subdivision.
- At the project-file seam, use the existing fixtures for legacy refined counts, omitted subdivision entries, an unrepresentable node count, and failed-load preservation. Use the opt-in large-grid cases when local memory permits and record which cases ran. Verify a representable saved grid restores its intended dimensions and node-indexed data.
- Test behavior using the existing seams and extend coverage when a requirement lacks a regression. Run the repository's full build, test, and UI lint check after implementation.

## Out of Scope

- Solver code, solver input export, and simulation algorithms.
- Section view and clipping.
- New limits, a new history eviction policy, changes to the project-file format, or a migration.
- Redesigning material or boundary-condition commands, grid remapping, random fields, or view coordination.

## Further Notes

Start with undo recording. It removes stack bookkeeping from grid editing and exercises the existing history tests before the refined-dimensions change. The two candidates can be verified independently.
