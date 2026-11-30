# 01: Restore cell properties consistently across undo workflows

**What to build:** A project editor can undo a grid edit or material reassignment and recover hand-set hydraulic properties. Properties that were inherited follow the current material definition. Both undo workflows use the same restoration rules in Module.

**Blocked by:** None (can start immediately)

**Status:** done (verified locally on the integration branch)

**Verification:** Project edit tests cover paired grid and material-assignment overrides, random fields, legacy defaults, redo recapture, and sparse grid history. `check.bat` passed on `b766d5a`.

- [x] Undo and redo preserve explicitly set hydraulic properties even when their values match the material. A random override retains its full statistical definition even when its mean matches the material's mean.
- [x] Inherited properties reflect later material edits when history is replayed. Refined cells use their base-cell sample, and restoration follows the current Forward or Inverse model behavior.
- [x] Legacy differences without explicit override bits retain their current interpretation, including a NaN mean. Cells without a material retain their values and exact defaults. The explicit override mask is restored separately from inferred differences.
- [x] Material-assignment redo captures the values it replaces at the time of redo, including hand edits made after the previous undo. A subsequent undo restores the previous assignment and those values.
- [x] Grid history retains sparse capture and its existing memory budget. Both workflows preserve existing edit notifications.
- [x] Verify these outcomes through ProjectManager grid edits, material assignment, and undo/redo. Keep the paired matching-mean and matching-value regressions passing alongside coverage for refined cells, later material edits, and unassigned defaults.
