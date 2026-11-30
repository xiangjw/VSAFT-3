# 03: Consolidate Project replacement sequencing

**What to build:** Make new and loaded Projects establish their own clean state after refresh, with replacement notifications and Dirty-state sequencing owned consistently.

**Blocked by:** None (can start immediately).

**Status:** done locally; verified, not merged

- [x] New and successfully loaded Projects show their own data and begin clean after panels refresh.
- [x] Canceled and failed replacements preserve the existing Project, its view, edit history, and Dirty state.
- [x] A real edit after replacement marks the Project Dirty; refresh notifications do not masquerade as edits.
- [x] Preserve model-object identity where existing observers depend on it and retain existing notification behavior needed by the GUI.
- [x] Cover success, cancellation, failure, refresh, and subsequent edits through existing main-window Project workflows.
- [x] Preserve the accepted Model, Module, and Undo architecture; do not modify solver code.

Verification: project-file and main-window workflow regressions and `check.bat` pass.
