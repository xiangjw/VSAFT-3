# 02: Share refined cell and node counts between Apply and project loading

**What to build:** Grid Apply and project loading use one calculation for refined dimensions and checked cell and node counts. Interactive edits enforce the existing size rules, and the project loader opens supported legacy grids when their indices fit and memory permits.

**Blocked by:** None (can start immediately)

**Status:** done (verified locally on the integration branch)

**Verification:** Project edit and project-file tests verified edit limits, legacy dimensions and last-node assignments, and failed-load preservation. The opt-in legacy projects with 1,010,000 and 2,000,250 cells both loaded. `check.bat` passed on `36e329b`.

- [x] A missing subdivision or a count of zero or one contributes one cell. Larger subdivisions contribute their stored count. Calculate refined cell and node products without overflow and validate them before mesh allocation.
- [x] Grid creation and refinement retain their existing size checks. Apply accepts valid dimensions at the limit and rejects a refinement that fits the cell limit but exceeds the node limit. Spacing edits can keep existing subdivisions on supported legacy grids.
- [x] The project loader retains the base-grid limit, refined index range checks, and available-memory policy. Supported legacy grids can load above the interactive limit. Rejected dimensions preserve the open project and its history.
- [x] The loaded mesh has the saved refined dimensions. Boundary-condition assignments and initial-condition overrides retain valid refined node IDs. Existing project files retain their format.
- [x] Verify through ProjectManager grid edits and the project-file interface. Reuse coverage of omitted subdivision entries, legacy grids above the interactive limit, unrepresentable node counts, and failed-load preservation. Run opt-in large-grid cases when memory permits and record the cases run.

Solver code and solver export are out of scope.
