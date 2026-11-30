# Grid and GUI review fixes

Branch `fix/vsaft-grid-and-view-review` at base `53a020a`. The verified changes are in the working tree. The smoke rerun log is included.

| Finding | Planned fix | Verification | Status |
| --- | --- | --- | --- |
| Replacement references deleted Material 1 | Leave replacement cells unassigned when the default definition is absent | Uniform and variable creation regression | Verified locally |
| Replacement exposes partial state | Stage geometry and assignments before publishing history reset | Failure injection and synchronous undo-stack observer | Verified locally |
| Edge menu and sidebar diverge | Publish viewport edge state to both controls | Saved-view regression and Cua Driver smoke in both directions | Verified locally |
| Native dialog timeout, hover, and settings restore gaps | Document observed background limits and restore settings touched by tests | PowerShell and link checks | Documentation verified |
| Focused code quality findings | Reuse spacing, property restoration, and material ID | Regression suite | Verified locally |

Solver, solver export, clipping, and section view are outside scope.
The full `check.bat` run with `VSAFT_TEST_LARGE_GRID=1` passed 19 suites and UI lint. `git diff --check` passed.
Cua Driver's native modal timeouts and background hover gap remain tool limits. The guide covers the fallback and how to log a blocked check.
Commit `05cd4f9` appeared on the original branch during work and includes unrelated files. The new branch starts from `main` and keeps those files local and untracked.
