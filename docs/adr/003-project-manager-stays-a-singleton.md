# ADR 003: ProjectManager stays a singleton

Status: Accepted (2026-12-03). Found by an architecture review of `main` at e3f0509.

## Context

`ProjectManager` is a process-wide singleton: `instance()` returns a function-local static and the
constructor is private. Callers: about 135 `instance()` calls in `GUI/src`, 6 in `Module/src`, and about 260
across 13 test files. `tst_project_edits.cpp` is 4275 lines with no `init()` fixture; each test starts with
`pm.newProject()`.

The review asked whether to make `ProjectManager` constructible so tests could own isolated Projects.

## Decision

`ProjectManager` stays a singleton. No public constructor is added.

## Reasons

- **No failing behaviour.** No flaky test, issue or commit shows leaked state between tests.
- **One reset path.** `newProject()` goes through `replaceContents` and `ReplaceableState`, so a new Project
  replaces every member together.
- **Process isolation already exists.** Each `tst_*` is its own executable, so state can only leak between
  slots inside one executable.
- **No second consumer.** A second `ProjectManager` would have one adapter and nothing varying across the
  seam. The GUI would still read the global, so the 135 GUI calls would not move.
- **Deletion test.** Removing the singleton spreads the "one Project" assumption across every GUI caller.

## Consequences

- Tests in one executable share the instance and call `newProject()` first.
- A large test file is a navigation cost, not a defect. Splitting `tst_project_edits` by topic is possible
  without production changes; each new executable must be added to `TEST_TARGETS` in `tests/CMakeLists.txt`.

## Revisit when

- A second consumer needs its own Project in the same process (a headless exporter, multi-document windows).
- A test failure is traced to state leaked between slots that `newProject()` does not reset.

## Related

- [ADR 001](001-model-qt-vtk-and-undo-in-module.md)
- [ADR 002](002-split-vtkview.md), rule 1 and Phase 4 (narrowing the GUI surface)
- [GLOSSARY.md](../../GLOSSARY.md): Replaceable state, projectReplaced
