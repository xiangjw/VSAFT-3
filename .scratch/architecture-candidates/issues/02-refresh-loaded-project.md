# 02: Refresh the display for a loaded project

**What to build:** Loading a project refreshes its grid and project controls through the shared replacement behavior, while retaining the load workflow's ordering and failure handling.

**Blocked by:** 01: Refresh the display for a new project.

**Status:** done (verified locally on the integration branch)

- [x] Loading valid and empty projects updates representative panels and viewport state to match the loaded data.
- [x] The current stress agrees with the displayed boundary conditions and wells, and saved view state remains restored.
- [x] A failed load preserves the existing project, and a successful load starts clean with the correct project filename and workflow state.
- [x] Automated workflow tests cover successful and failed replacement and observable presentation state.

Existing project files do not persist hard data; a successful replacement clears the previous project's hard data.
