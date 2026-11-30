# 02: Consolidate Boundary-condition assignment decisions

**What to build:** Give users consistent outcomes and feedback when assigning or removing Boundary conditions from selections, with shared active-Stress decisions and unchanged selection behavior.

**Blocked by:** None (can start immediately).

**Status:** done locally; verified, not merged

- [x] Assignment and removal use a consistent active-Stress decision and report an appropriate outcome when no Stress is active.
- [x] Preserve existing eligible-node, all-layer propagation, and removal rules.
- [x] Empty selections and no-op actions do not create edits or disturb Undo or Dirty state.
- [x] Successful assignments and removals retain existing Undo and redo behavior; feedback reflects the actual outcome.
- [x] Cover active and missing Stress, eligible and ineligible nodes, all-layer actions, no-ops, and Undo through existing viewport and selection workflows.
- [x] Keep VTKView's coordinator role and do not modify solver code.

Verification: viewport and selection workflow regressions and `check.bat` pass.
