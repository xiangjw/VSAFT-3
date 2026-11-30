# 01: Give the undo stack ownership of recording grid edits

**What to build:** When a project editor applies a grid edit, the mesh and its Undo entry become visible together. The Module undo stack coordinates recording and replay, including the byte budget and history notifications. The grid edit owns mesh preparation and commit, and the command measures its retained snapshots.

**Blocked by:** None (can start immediately)

**Status:** done (verified locally on the integration branch)

**Verification:** Project edit tests verified committed mesh and history in notifications, failed Apply and replay, one-step Apply, and the undo byte budget. `check.bat` passed on `36e329b`.

- [x] Applying spacing and refinement together creates one Undo entry. Undo and Redo restore the corresponding grid, cell properties, and assignments.
- [x] History and project notifications expose a consistent mesh and stack after Apply, Undo, and Redo. Spacing-only and refinement edits retain their distinct refresh behavior. Material and boundary-condition commands continue to work in the same history.
- [x] Failed Apply, Undo, or Redo preserve the grid, assignments, history position, pending Redo, and dirty state. Unchanged Apply preserves history and dirty state.
- [x] Recording a new edit counts only applied grid commands and the incoming command against the existing byte budget. A successful new edit discards pending Redo. When the budget clears older history, the newest edit stays undoable and the project stays dirty if the saved position was discarded.
- [x] Verify through ProjectManager and its undo stack. Reuse the tests for one-step Apply, notification order, failed commit, dense snapshots, and history budgeting. Extend coverage where the current tests omit an observable requirement.

Solver code and solver export are out of scope.
