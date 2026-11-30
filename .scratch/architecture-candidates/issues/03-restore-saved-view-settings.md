# 03: Restore saved view settings consistently

**What to build:** Loading a project or a standalone view restores saved camera, layer, edge, and legend settings through consistent shared rules, while preserving existing formats and compatibility.

**Blocked by:** None (can start immediately).

**Status:** done (verified locally on the integration branch)

- [x] Both loading workflows restore view direction, custom camera, layer limits, cell boundaries, and legend visibility with viewport and controls in agreement.
- [x] Material, boundary-condition, and well-category visibility restore independently, including when the material visibility map is empty.
- [x] Layer limits are clamped to the current grid, and absent, incomplete, or invalid state retains established compatibility behavior.
- [x] Automated tests exercise capture and apply with real viewport controls and legend, plus both loading workflows.
