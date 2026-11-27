# ADR 001: Model stays Qt/VTK-dependent; undo stack stays in Module

Status: Accepted (2026-11-26). Revisited 2026-11-27 after Phases 3 to 5: decision unchanged.

## Context

`Model` holds the domain classes (grid, materials, BCs, wells, stresses, hard
data, settings). Its classes are `QObject`s that emit signals, and `GridData`
wraps a VTK unstructured grid. It links `Qt6::Core`, `Qt6::Gui` (for `QColor`)
and `VTK::CommonCore` and others.

`Module` holds `ProjectManager`, the `.vsp` save/load, and the undo commands
(`UndoCommands.h`). It links `Model` and `Qt6::Widgets`, because `QUndoStack`
and `QUndoCommand` live in `QtWidgets`.

The question was whether to make `Model` plain C++ (no Qt or VTK), and whether to
move the undo stack down into `Model`. Either change would touch most files and
risk changing `.vsp` output, which Phase 0 tests guard.

## Decision

1. `Model` keeps its Qt and VTK dependencies for now.
2. The undo stack and undo commands stay in `Module`.
3. No new layering rules are added. Dependencies stay `GUI -> Module -> Model`,
   plus `GUI -> Model`.

## Consequences

- `Model` cannot build or be tested without Qt and VTK. Tests of `Model` need
  the same toolchain as the GUI.
- Undo commands can use `QUndoStack` directly without a wrapper.
- Making `Model` plain C++ later means replacing `QObject` signals and VTK grid
  storage. That is a large change and needs its own ADR.
- Phase 3 may add view-side modules under `GUI`. That does not change this
  decision.

## Revisit result (2026-11-27)

Phases 2 to 5 added modules under `GUI` only. No `Model` or `Module` file changed,
and no test or tool needed `Model` without Qt or VTK. The decision stands. Making
`Model` plain C++ is not scheduled; treat it as a later project that needs its own
ADR if one of the triggers below happens.

## Revisit when

- A test or tool needs `Model` without Qt or VTK (for example a headless
  solver-input exporter).
- `Model` has to be reused outside this application.

## Related

- [GLOSSARY.md](../../GLOSSARY.md)
- [ARCHITECTURE.md](../ARCHITECTURE.md)
