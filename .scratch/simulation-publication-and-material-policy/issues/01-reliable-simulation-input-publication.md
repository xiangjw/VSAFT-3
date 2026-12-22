# 01: Make Simulation input publication reliable

**What to build:** Give a modeler a complete Simulation input set on success and an actionable error when publication fails. Establish and document the achievable policy for staging, existing destination files, and cleanup.

**Blocked by:** None (can start immediately).

**Status:** merged in PR #84 (`bca97c8`); the best-effort rollback in the third criterion is on branch `refactor/publish-rollback`, not yet merged.

- [x] Successful Forward and Inverse exports preserve existing file names, formats, ordering, numbering, excluded-Cell behavior, and transport conventions.
- [x] Failures to create or write required output, including detected flush or close failures, are reported with useful file or operation context.
- [x] The publication policy specifies and implements handling of existing files and temporary artifacts, with best-effort rollback: failed replacements restore earlier files and report "unchanged", or name the files left mixed when the restore also fails. No atomicity across files or recovery from process termination is claimed.
- [x] ProjectManager tests cover successful export, inability to create output, and a deterministic failure after publication begins; they verify the actual guarantees for existing files and cleanup.
- [x] Solver code and the current Undo policy remain unchanged.
