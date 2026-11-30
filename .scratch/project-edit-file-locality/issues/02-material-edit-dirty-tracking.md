# 02: Concentrate material edits and dirty tracking

**What to build:** Make material edits consistently use the project edit responsibility for validation, mutation, and dirty tracking, so the project editor can trust the unsaved-changes indicator while continuing to use the material panel as before.

**Blocked by:** None (can start immediately).

**Status:** done (verified locally on the integration branch)

**Verification:** Project edit and materials panel tests cover saving, dirty state, selection, and unchanged dialog values.

- [x] The material-add user flow uses the project edit responsibility and retains its existing material selection and presentation behavior.
- [x] Other material edit paths that share validation and dirty tracking are examined and consolidated where appropriate.
- [x] An accepted real edit marks the project dirty; rejected or unchanged edits do not falsely dirty the project or discard redo history.
- [x] Existing material validation, identifiers, and whether each operation is undoable are preserved.
- [x] Saving establishes a clean state, and subsequent real material edits make the project dirty.
- [x] Project edit tests cover valid, invalid, and unchanged edits; a suitable panel-level test covers the user flow where supported.
- [x] Solver code and solver-input behavior remain untouched.
