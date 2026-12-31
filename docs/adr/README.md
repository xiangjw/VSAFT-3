# Architecture decisions

One line per accepted decision. Open the ADR for the reasons and consequences before reopening any of these.

- [001](001-model-qt-vtk-and-undo-in-module.md) — `Model` keeps its Qt and VTK dependencies for now; the undo stack stays in `Module`.
- [002](002-split-vtkview.md) — `VTKView` becomes a coordinator with an unchanged public interface.
- [003](003-project-manager-stays-a-singleton.md) — `ProjectManager` stays a singleton; no public constructor is added.
- [004](004-legend-edits-stay-in-gui.md) — Legend colour edits and Material display names stay in the GUI; no new `ProjectManager` methods or Module interface.
- [005](005-project-manager-keeps-one-interface.md) — `ProjectManager` keeps one interface; no per-domain facades.
- [006](006-model-classes-write-their-own-input-files.md) — Each Model class writes the Input files for its own data; `SimulationInput.cpp` orders the calls and owns the file list, with no central writer.
- [007](007-solver-execution-isolated-by-default.md) — Solver execution runs in an isolated child process by default.
- [008](008-well-series-rule-stays-in-model.md) — The Well series rule lives in `Model`'s `WellSeries` and `problemAfterSetting`; no second check in the dialog or `WellAssignmentSession`.
- [009](009-dirty-tracking-keeps-replacing-data-flag.md) — Dirty tracking keeps `replacingData_` and the two signal backstops; no dirty-policy object.
- [010](010-two-silencing-mechanisms-for-undoable-edits-stay.md) — Undoable edits keep two silencing mechanisms (`applyTrackedByStack` for dirty backstops, signal blocking for wells); no unified helper.
