# Architecture

VSAFT3 is a 3D variably saturated flow and transport tool. It has a Qt/VTK
desktop editor, a Fortran solver, and a console driver. Terms are defined in
[GLOSSARY.md](../GLOSSARY.md).

## Components

```
GUI (VSaft3.exe)  ──►  Module  ──►  Model
      │                              ▲
      └──────────────────────────────┘
GUI ──QLibrary──► SLE3D.dll (Fortran solver)
SLE3DRun (RUNSLE3D.exe) ──► SLE3D.dll   (console driver)
```

| Directory | Target | Role |
|-----------|--------|------|
| `Model/` | `Model` (shared lib) | Domain classes: grid, materials, BCs, wells, stresses, hard data, settings. Qt `QObject`s linked against VTK. |
| `Module/` | `Module` (shared lib) | `ProjectManager` (owns the project, dirty flag, `.vsp` I/O, undo stack), `UndoCommands.h`, export of solver input files. |
| `GUI/` | `VSaft3` (exe) | Qt main window, dialogs, 3D view (VTK), theme handling. Runs the solver on a worker thread. |
| `SLE3D/` | `SLE3D` (shared lib, Fortran) | Groundwater solver. Reads the exported input files. |
| `SLE3DRun/` | `RUNSLE3D` (exe) | Console driver: `RUNSLE3D.exe <dir>` runs the solver on an input folder. |
| `tests/` | `tst_vsp_roundtrip` | Ctest. `.vsp` save/load round trip on `tests/data/*.vsp`. |

## Dependencies

- `Model` depends on Qt and VTK. It does not depend on `Module` or `GUI`.
  Keeping that is deliberate for now; see ADR 001.
- `Module` depends on `Model`.
- `GUI` depends on `Model` and `Module`. It loads `SLE3D.dll` at run time
  through `QLibrary`; it does not link the solver.
- `SLE3DRun` and `GUI` both use the solver through `SLE3D.dll`, with the same
  input files.

## Data flow

1. The user edits the project in `GUI`. Each edit goes through an undo command
   on the `ProjectManager` undo stack, which changes `Model` objects.
2. `ProjectManager` saves and loads the project as a `.vsp` file. The file has a
   14-byte header (magic `0x56534654`, version 2, view-state offset), then the
   project body (`writeToStream`), then the 3D view state.
3. To run a simulation, `ProjectManager::exportSimulationFiles` writes the solver
   input files (`problem.dat`, `grid.dat`, `node.dat`, `element.dat`,
   `material.dat`, ...). `GUI` (`SimulationRunner`) or `RUNSLE3D` then runs
   `SLE3D` on that folder.

## Known gaps

- `ProjectManager::loadProject` and `saveProject` use a different layout from
  `writeToStream` and are not called. Treat them as dead code.
- `Module/include/ProjectManager.h.bak` is a stale copy. Delete it.
- The exporter writes a 2-line `problem.dat`, but the solver reads 6 values
  (`SLE3D/src/check_input.f`). Solver runs fail until this is fixed.
- Saving is not byte-stable: cell-to-material storage is an `unordered_map`, so
  the round-trip test checks that save N+2 equals save N.
