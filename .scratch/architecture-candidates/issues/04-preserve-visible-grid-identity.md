# 04: Preserve visible grid identity during picking

**What to build:** Clicking and polygon-selecting visible grid geometry consistently identify original project cells and nodes as material and layer visibility changes.

**Blocked by:** None (can start immediately).

**Status:** done (verified locally on the integration branch)

- [x] Click and polygon selection identify original cells and nodes and exclude hidden geometry for material filters, layer filters, and their intersection.
- [x] Unfiltered picking retains its existing behavior, and an empty filtered grid produces no unintended selection.
- [x] Changing filters preserves meaningful identities, while rebuilding a grid invalidates selections whose identities may have changed.
- [x] Automated viewport and focused picking tests cover original IDs, filtering, polygon selection, empty results, and rebuild invalidation.
- [x] Identity and visibility conventions are localized without changing existing project-write responsibilities.
