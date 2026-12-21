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
| `Module/` | `Module` (shared lib) | `ProjectManager` (owns the project, dirty flag, undo stack), `ProjectFile` (`.vsp` header, offsets and atomic save/load, with typed load/save errors), `UndoCommands.h`, `SimulationEligibility` (blocking and advisory input checks, shared by Run, Save and export), export of solver input files. |
| `GUI/` | `VSaft3` (exe) | Qt main window, panels, dialogs, 3D view (VTK), theme handling. Runs the solver on a worker thread. See "GUI structure" below. |
| `SLE3D/` | `SLE3D` (shared lib, Fortran) | Groundwater solver. Reads the exported input files. |
| `SLE3DRun/` | `RUNSLE3D` (exe) | Console driver: `RUNSLE3D.exe <dir>` runs the solver on an input folder. |
| `tests/` | `tst_vsp_roundtrip`, `tst_project_edits`, `tst_well_classifier`, `tst_simulation_runner`, `tst_grid_layers`, `tst_selection_controller` | Ctest. `.vsp` save/load through `ProjectFile` (round trip on `tests/data/*.vsp`, corrupt-file errors); project edits, undo and dirty state on `ProjectManager`; well categories; solver execution through injected and production adapters; layer propagation; selection logic. |

## Dependencies

- `Model` depends on Qt and VTK. It does not depend on `Module` or `GUI`.
  Keeping that is deliberate for now; see ADR 001.
- `Module` depends on `Model`.
- `GUI` depends on `Model` and `Module`. It loads `SLE3D.dll` at run time
  through `QLibrary`; it does not link the solver.
- `SLE3DRun` and `GUI` both use the solver through `SLE3D.dll`, with the same
  input files.

## GUI structure

- `MainWindow` (split over `MainWindow.cpp`, `MainWindowMenus.cpp`,
  `MainWindowFile.cpp`, `MainWindowUI.cpp`, `MainWindowSlots.cpp`) keeps docks,
  menus, toolbars and wiring. Panel behaviour lives in the panels
  (`GridPanel`, `MaterialsPanel`, `BCManagerPanel`, `WellPanel`, `StressPanel`,
  ...).
- `VTKView` is a coordinator over modules, described in
  [ADR 002](adr/002-split-vtkview.md): `GridLayers` and `SelectionController`
  (plain C++, unit tested), `PickingService`, `PointerTool`, `GridRenderer`,
  `GridColoring`, `Overlays`, `Hover`, `WorldAxes`, `WellVisualizer`.
  `WellClassifier` (plain C++, unit tested) is the one place a well's stress
  assignment becomes a category; the view, legend counts and hover text use it.
  `SelectionAssign` applies a material or BC to the current selection.
- `SolverExecution` hides the in-process DLL and isolated child-process
  adapters, including solver loading, cancellation and progress callbacks;
  `SimulationRunner` is the dialog that runs it on a worker thread.
- Themes are `GUI/styles/{default,dark,blue}.qss`, applied by `ThemeLoader`.
  Widgets pick up styles through `Theme::setRole`.

On Project replacement, `MainWindow` selects a current Stress when needed,
updates the viewport Grid, then notifies the panel-owned refresh adapters through
one GUI refresh notifier. Each panel subscribes through the shared
`connectProjectRefresh` helper and owns its project data refresh. Panels created
without the notifier fall back to `ProjectManager::projectReplaced`, so their
lifecycle does not depend on `MainWindow` while the main window still controls
the order-sensitive viewport step.

## Data flow

1. The user edits the project in `GUI`. Each edit goes through an undo command
   on the `ProjectManager` undo stack, which changes `Model` objects.
2. `ProjectManager` saves and loads the project as a `.vsp` file. The file has a
   14-byte header (magic `0x56534654`, version 2, view-state offset), then the
   project body (`encodeProject`, `Module/src/ProjectCodec.cpp`), then the 3D view state. The body ends with an
   optional initial-conditions section: tag `ICND`, uniform head and concentration,
   and the per-node overrides (node id in the refined numbering, field mask,
   values). It is omitted when the initial conditions are the defaults, so older
   files load with defaults and no version bump is needed. A cut or invalid section
   (bad tag, id outside the saved grid) fails the load as `BadBody`. So does a header view
   offset that lands on the `ICND` tag: the section would otherwise end the body early
   (default initial conditions) and be misread as a view block.
   Projects with hard data also contain a trailing `HARD` section with coordinates,
   measurement-presence masks, and measured values. Supported older files without
   this section load with no hard data. Older versions of this application may
   reject files containing `HARD`; export hard data separately when exchanging
   projects with those versions.
3. To run a simulation, `ProjectManager::exportSimulationFiles` writes the solver
   input files (`problem.dat`, `grid.dat`, `node.dat`, `element.dat`,
   `material.dat`, ...). `GUI` (`SimulationRunner`) or `RUNSLE3D` then runs
   `SLE3D` on that folder.
   Export first writes to a temporary directory inside the destination. A write
   failure there leaves existing inputs untouched. Completed files are then
   replaced individually; a failure during this final step can leave a mixture
   of old and new inputs and is reported to the caller. Temporary files are
   cleaned up on normal exit.

## Known gaps

- Input files are checked against the solver's own `check_input` by `tests/tst_input_contract.cpp` (one case per Simulation type). The solver treats saturated water content above porosity + 0.1 as an error; the GUI only warns.

## Solver source

The Fortran solver source is in `SLE3D/`. Its `check_input.for` lists the input rules the exporter must satisfy; `tst_input_contract` runs it on every exported Simulation type.
- The solver golden test (plan step 0.3) never landed; it is parked on the local
  branch `parked/phase0-solver-golden` (a former stash commit). Solver output was compared by hand only.
- Saving is not byte-stable: cell-to-material storage is an `unordered_map`, so
  the round-trip test checks that save N+2 equals save N.
