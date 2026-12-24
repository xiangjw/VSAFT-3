# Glossary

Domain language for VSAFT3 (variably saturated flow and transport, 3D). Terms in **bold** are the names to use in code, UI and docs.

## Modeling

- **Project**: everything the user saves in one `.vsp` file: grid, materials, boundary conditions, initial conditions, wells, stresses, hard data, settings, plus the 3D view state. Managed by `ProjectManager` (Module).
- **Simulation**: one run of the solver (SLE3D) on a project's exported input files. Its kind is the **simulation type**.
- **Solver execution**: the lifecycle of running SLE3D for one Simulation, including progress, cancellation, and the final outcome. A completed execution has valid solver completion; a failed execution does not; a cancelled execution ended after a cancellation request.
- **Solver backend** (`SolverBackend`): the numerical library SLE3D uses for its linear solves, Legacy or Intel MKL. It is chosen per Simulation and passed into Solver execution as an input. The adapters translate it to the `SLE3D.dll` `SLE_SOLVER` setting; currently only `ScopedSolverEnvironment` writes that variable, and a Legacy run unsets any value the user had set for the duration of the run, then restores it.
- **Simulation type** (`ModelSettings::SimulationType`): steady-state flow; transient flow; steady flow with transient transport; transient flow with transient transport. "Transport" means solute transport.
- **Model type** (`ModelSettings::ModelType`): **Forward** predicts states from known properties. **Inverse** estimates properties from measurements (hard data and monitoring wells).
- **Time stepping** (`TimeStepData`): initial and maximum time step, multiplier, reduction factor, total simulation time, output times. Only meaningful for transient runs.
- **Output control** (`TimeStepData::OutputMode`, `ModelSettings::usesOutputControl`): the schedule of result times written to `time.dat`: final time only, an interval, or user-specified times. Applies only to forward runs that write `time.dat`. An inverse run takes its times from the observations.

## Grid

- **Grid** (`GridData`): the 3D hexahedral mesh, stored as a VTK unstructured grid. Built by `GridBuilder`.
- **Cell**: one hexahedron. Each cell is assigned one material; Material data owns that assignment (`MaterialData`), the grid keeps no copy. An unassigned cell reads as material 0. Cells can be refined locally (`refineCellsInDirection`).
- **Base cell**: the unrefined cell of the base grid that a refined **Cell** came from. Material assignment and provenance are looked up by base cell. Ask the grid for the mapping with `GridData::baseCellMap()`; do not rebuild it from the refinement levels.
- **Node**: a cell corner. Boundary conditions, initial conditions and the solver's states live on nodes.
- **Node history**: the node-indexed data (BC assignments of every stress, initial-condition overrides) that follows its **Node** to the new id when a grid edit changes the numbering. A node with no counterpart is dropped, and undo brings it back (`transferNodeHistory`, `NodeHistory.h`).
- **Layer**: a horizontal slab of cells along z. Used by the refine operation (`startLayer`/`endLayer`) and by the view, which propagates a selection or an assignment through the layers along the current view axis (`GridLayers`). Not a stored object. The visible Layer range follows the current view's axis and resets to that axis's full count when a Grid is created or the view changes.

## Properties

- **Material** (`MaterialDefinition`): a named zone with a color, a homogeneity flag, a constitutive model and a set of hydraulic properties. Called "Zone" in the old VSAFT3 code.
- **Homogeneous / non-homogeneous**: a homogeneous material gives every cell the same value. A non-homogeneous one can vary per cell.
- **Hydraulic property** (`HydroProperty`): one of 20 soil/flow parameters (e.g. porosity, specific storage). Each is either deterministic (fixed value) or random (mean plus `RandomValue` statistics).
- **Provenance** (`CellProvenance.h`): whether a cell's property value is an **explicit override** (set by the user, kept when the material changes) or **inherited** from its material. One rule decides it for save, load, undo and material edit. Writing a cell from its material has two named operations: `resetToMaterial` (material value, mask cleared; assignment and project load) and `inheritMaterial` (material value, explicit overrides kept; undo, material edit and snapshot restore). Both return the value; the caller writes it. Both are methods of **Cell base**.
- **Cell base** (`CellBase`): what a cell inherits from its material. Built once per batch from the materials, the refinement and the model type, so callers pass only a cell id and a material id and never read the inverse flag or the base cell map. `CellBase::live` reads the project's `GridData::baseCellMap()`; `CellBase::snapshot` builds the map from a saved grid state's refinement, because a saved state holds no map of its own.
- **Random field** (`Random3D`): a spatially correlated random property field made by FFT spectral synthesis (Gaussian, exponential or spherical correlation, anisotropic lengths in x, y, z). A field exists for every random property of a non-homogeneous material (`MaterialData::needsRandomField`), whatever the model type. Fields are made on a **field grid** (`MaterialData::FieldGrid`: the base grid's dimensions and first spacing per axis, from `GridData::fieldGrid`); `FieldGrid::usable` is the one rule for a grid that can hold a field, and `generateFieldsOnGrid` applies it. `updateMaterial` with no usable grid succeeds and drops the changed fields. In inverse runs, properties being estimated use their mean; the Estimate flag is ignored in forward runs. Switching the model type refreshes inherited Cell values (`inheritMaterial`) and keeps explicit overrides.

## Conditions and sources

- **Boundary condition, BC** (`BoundaryCondition`, `BCDefinition`): a value imposed on nodes. Type (`BCType`): Head (Dirichlet, flow), Flux (Neumann, flow), Concentration, ConcFlux, HeadConc, FluxConc. A value is a time series (time to value, interpolated).
- **Initial condition** (`InitialConditionData`): starting state. A uniform head and concentration, with optional per-node overrides.
- **Initial-condition file**: the text file that carries per-node overrides in and out: one row per node (node id, head, flux, concentration, solute flux), `#` comments ignored. Export writes only nodes that have an override, at full precision; a `-` field is unset and keeps inheriting the uniform value, so export then import reproduces the overrides. Import merges: nodes absent from the file keep their overrides.
- **Skipped row**: an Initial-condition file row that cannot be stored (too few columns, a non-number, a negative concentration, a node not in the grid). Import skips it, stores the rest, and reports the skipped count and the first skipped line. Unlike hard-data import, one bad row does not reject the file.
- **State** (`State`): the solution at a node: head, flux, pressure head, water content, concentration. Each is optional; empty means "not set / not computed".
- **Well** (`WellDefinition`, `WellData`): a physical location (name, x, y, z). A well has no role by itself.
- **Well assignment** (`WellStressAssignment`): how a well is used in one stress: **pumping/injection** (rate time series; negative extracts, positive injects; optional injected concentration), **monitoring** (observation point), or both. Can be switched off without deleting.
- **Well series** (`TimeValue` list in a `WellStressAssignment`): a time-ordered list of (time, value) pairs held by a Well assignment. The `WellSeries` table in `WellStressAssignment::series()` lists them, with the role (pumping or monitoring) that picks the editor tabs: pumping rate, injection concentration, and the measured head, flux X/Y/Z, moisture, concentration and concentration flux. Time must be ≥ 0 and strictly ascending (no duplicate times); injection concentration, moisture and concentration values must be ≥ 0. The dialog and CSV import refuse a point that breaks the rule. Saving refuses a series that breaks it. Project load repairs legacy series by dropping invalid rows and rows with duplicate times; it also drops injection concentration in a well with no pumping rates, and reports what it dropped.
- **Well category** (`WellClassifier::Category`): how a well is used in the current stress. **Not Assigned** (absent from the stress, inactive, or active with neither role), **Pumping**, **Monitoring**, or **Both** (shown as "Pumping & Monitoring"). Decides the well's 3D colour, legend count and hover text.
- **Hard data** (`HardData`, `HardDataPoint`): field measurements at a point (x, y, z). Each property is optional; empty means "not measured". Read and write a property through `HardDataPoint::value(HydroProperty)`, not the named fields. Used as conditioning and calibration data in inverse modeling.

## Stresses

- **Stress** (`Stress`, `StressData`): one loading scenario applied to the same geometry. It changes only the boundary conditions (node to BC assignment) and the well usage (well to `WellStressAssignment`, e.g. which well pumps and which wells monitor), so the same project can yield different monitoring data per stress. Time values inside a stress are measured from the start of that stress.
- **Fixed across stresses**: grid, cells, materials and their properties, well locations (name, x, y, z), and initial conditions. A stress can never change these. Put a change to any of them in the project, not in a stress.

## Software

- **Model** (library): the domain classes above. Depends on Qt and VTK today (see ADR 001).
- **Module** (library): `ProjectManager`, the undo commands, and project (`.vsp`) save/load.
- **GUI**: the Qt application `VSaft3.exe`.
- **SLE3D**: the Fortran solver, built as `SLE3D.dll`. **RUNSLE3D**: the console driver (`RUNSLE3D.exe <dir>`).
- **Simulation input eligibility** (`assessSimulationInput`, Module): the one answer to "can this Project run". **Blocking reasons** (invalid Grid, no Material, no Cell with a Material, invalid Time stepping when required, in inverse runs two monitoring wells sharing a Node within a Stress) stop Run and export. **Advisory warnings** (water content, fewer than 3 boundary-condition Nodes) can be ignored. Save shows both and still allows a draft, but refuses a bad **Well series** (see that entry), which is a data fault, not an eligibility question.
- **Selection edit** (`SelectionEdit::editBoundaryCondition`, GUI): one pick-to-write BC edit. It checks the active Stress, widens the picked Nodes across Layers when asked, keeps only boundary Nodes when assigning (not when removing), writes through `ProjectManager`, and returns an **Outcome** (`NoActiveStress`, `NothingPicked`, `NoBoundaryNodes`, `Rejected`, `Unchanged`, `Changed`). The picks are cleared on `Changed` and `Unchanged`, and kept otherwise. Dialog and status text stay in `SelectionAssign`.
- **Project codec** (`encodeProject`, `decodeProject`, `ProjectContents`; Module): the `.vsp` project body format. Decoding builds a `ProjectContents` off to the side and returns null if the stream is bad; `ProjectManager::replaceContents` then swaps it in as the Project. Nothing is half-loaded.
- **Project section** (`Module/src/ProjectSections.cpp`): one optional, tagged block after the settings in the `.vsp` body (initial conditions, random fields, cell properties, hard data, inverse control, output control). Each has its `encode` and `decode` side by side. `encodeProject` and `decodeBody` keep the order and the rule that initial conditions, the **anchor**, is also written when any later section is.
- **Input files**: the files written for the solver (`problem.dat`, `grid.dat`, `node.dat`, `element.dat`, `material.dat`, ...). One module owns the file list and each file's fields; `ProjectManager::exportSimulationFiles` publishes them.
- **Input contract**: the order and meaning of the fields SLE3D reads from the Input files. SLE3D's `check_input` is its checker; an export that passes it meets the contract.
- **Output-times file** (`parseOutputTimes`, Module): the import format for user-specified output times: a count, then one time per line. The parser checks only the format; `ProjectManager::replaceOutputTimes` checks every time against [initial time step, total simulation time] and replaces the list whole or not at all.
- **Undo command**: a `QUndoCommand` for one user edit (`UndoCommands.h`). The undo stack lives in Module. Edits that cannot be undone are history-clearing edits (below) and clear the stack.
- **Replaceable state** (`ReplaceableState`): the single list of project members that grid replace, grid-edit commit and new Project replace together. Add a new project member here, or it survives a replace.
- **projectReplaced**: the one `ProjectManager` signal emitted after load, new Project or grid replace, once the state and Dirty are final. The main window refreshes every panel from it; per-member signals are not replayed.
- **Dirty**: the project has unsaved changes. True when the undo stack is not at its saved (clean) state, or when `markDirty()` recorded a change the stack does not track: a history-clearing edit, a failed undo or redo, or a hard-data or initial-condition change made outside an undo command. `markClean()` (after a save) resets both.
- **History-clearing edit**: a structural change that is not undoable and drops the undo history because snapshots would be stale: adding or removing a stress, removing a well, importing wells from CSV, replacing the grid. `ProjectManager::commitHistoryClearingEdit` runs it as one step, so Dirty is never published as clean in between.
