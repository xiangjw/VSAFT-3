# 03: Concentrate optional project-section rules

**What to build:** Keep optional project sections consistent across saving, loading, and file framing, so project editors can reopen their work and damaged files cannot replace an open project.

**Blocked by:** None (can start immediately).

**Status:** done (verified locally on the integration branch)

**Verification:** Project-file tests cover all four sections together, legacy loads, reordered and truncated sections, and reserved view tags.

- [x] Shared optional-section recognition and rules are concentrated where file framing and project-body serialization can use them; no pass-through abstraction or constants-only registry is added.
- [x] Initial conditions, random fields, cell properties, and hard data retain their existing round-trip behavior, ordering, optionality, limits, and serialized representation.
- [x] Supported older projects without optional sections continue to load.
- [x] Corrupt or truncated sections, invalid offsets, and section tags hidden at the view offset are rejected.
- [x] Failed loads preserve the open project; failed saves preserve an existing file and leave the project dirty.
- [x] Bounded reads, atomic saves, and transactional project replacement remain intact.
- [x] Project-file and workflow tests cover round trips, legacy files, malformed data, and failure preservation through the existing file seam.
- [x] No project-file version change, solver code change, or solver-input behavior change is introduced.
