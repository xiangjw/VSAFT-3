# 02: Share cell mapping between refinement and history replay

**What to build:** When a project editor refines a grid or replays the edit with Undo or Redo, material assignments and hydraulic properties follow the expected source cells. Refinement and history replay use one traversal to select those cells.

**Blocked by:** None (can start immediately)

**Status:** resolved locally, verified at `681817a`

- [x] Initial refinement and history replay use one internal target-to-source traversal based on the existing directional cell maps and X-fastest numbering. Preserve the existing source selection for changes between subdivision counts in both directions.
- [x] Initial refinement copies material assignments, hydraulic properties, and explicit override masks according to the existing rules. Children of unassigned cells retain their inherited values and remain unassigned.
- [x] Undo and Redo retain the existing snapshot reconciliation rules, including how later live edits carry across resolutions. Explicit overrides equal to derived values remain explicit, while inherited values and random field samples continue to follow the existing material and base-cell rules.
- [x] Keep the existing node remapping, snapshot footprint, history budget, and grid edit preparation, commit, and notification order.
- [x] Verify through ProjectManager and the project undo stack on a non-cubic grid with distinct neighboring properties and uneven Y or Z subdivisions. Check cell assignments and property inheritance after refinement, then make a live property edit and verify its target through Undo and Redo.
