# 01: Concentrate boundary-condition edit outcomes

**What to build:** Give project editors accurate feedback when assigning or removing boundary conditions from selected nodes, with the project edit determining whether an action changed anything. Preserve the current selection, propagation, stress, and undo behavior.

**Blocked by:** None (can start immediately).

**Status:** done (verified locally on the integration branch)

**Verification:** Project edit, viewport, and project workflow tests cover outcomes, history, and feedback.

- [x] Assignment and removal distinguish changed, unchanged, and rejected edits using the outcome of the project edit.
- [x] Single-selection and all-layer actions show feedback consistent with the actual outcome.
- [x] Active-stress checks, selection clearing, overlays, and failure feedback retain their existing behavior.
- [x] Assignment continues to filter to boundary nodes; removal and layer propagation retain their current rules.
- [x] Changed edits support undo and redo; unchanged or rejected edits preserve redo history and do not falsely dirty the project.
- [x] Project edit tests cover outcomes and history; focused view tests cover selection, propagation, and feedback.
- [x] The accepted VTKView coordinator decision is respected; solver code and solver-input behavior remain untouched.
