# 01: Save and restore Hard data

**What to build:** Save Hard data as part of a Project and restore it when the Project opens, while preserving existing project-file compatibility and protecting the open Project on failure.

**Blocked by:** None (can start immediately).

**Status:** done locally; verified, not merged

- [x] Save and reopen empty and populated Hard data collections, preserving every point's coordinates, measured properties, and unset optional values.
- [x] Hard data edits mark the Project Dirty; successful saves mark it clean, and CSV import and export continue to work.
- [x] Supported older project files open with empty Hard data, replacing any previously open Hard data without mixing Projects.
- [x] Corrupted or truncated Hard data is rejected without changing the open Project, view, edit history, or Dirty state.
- [x] Failed saves leave existing files intact; saved view settings continue to round-trip.
- [x] Document the actual compatibility of newly saved files with older application versions.
- [x] Add behavior-level project-file and workflow regression tests; do not modify solver code.

Verification: project-file and workflow regressions and `check.bat` pass. The two opt-in large-grid cases remain skipped.
