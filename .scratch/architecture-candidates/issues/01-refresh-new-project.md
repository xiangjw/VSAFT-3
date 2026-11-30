# 01: Refresh the display for a new project

**What to build:** Starting a new project refreshes the viewport and project controls together so that the previous project's data no longer appears, including when grid creation is cancelled. Establish shared replacement refresh behavior that can also serve project loading.

**Blocked by:** None (can start immediately).

**Status:** done (verified locally on the integration branch)

- [x] Starting a new project clears the previous grid and updates material, boundary-condition, well, stress, hard-data, and initial-condition displays.
- [x] Cancelling grid creation leaves the empty project displayed without stale geometry or project data.
- [x] Automated workflow tests check representative observable panel and viewport state using real project data.
- [x] Existing project ownership, editing behavior, and workflow feedback remain intact.
