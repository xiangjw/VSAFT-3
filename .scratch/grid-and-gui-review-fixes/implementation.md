# Grid and GUI review fixes

Branch `fix/grid-replacement-and-gui-review` from `53a020a`. The smoke rerun log is already in the worktree.

| Finding | Planned fix | Verification | Status |
| --- | --- | --- | --- |
| Replacement references deleted Material 1 | Leave replacement cells unassigned when the default definition is absent | Uniform and variable creation regression | Reproduced |
| Replacement exposes partial state | Stage geometry and assignments before publishing history reset | Failure injection and synchronous undo-stack observer | Reproduced by review |
| Edge menu and sidebar diverge | Publish viewport edge state to both controls | MainWindow workflow regression, Cua Driver smoke if available | Reproduced |
| Native dialog timeout, hover, and settings restore gaps | Document background limits and restore all settings touched by tests | PowerShell and link checks | Reproduced or found by review |
| Focused code quality findings | Reuse spacing and property restoration, clarify cell mapping | Regression suite | Found by review |

Solver, solver export, clipping, and section view are outside scope.
Next unchecked item is implementation and focused verification.
