# Simulation input files

Writer: `writeSimulationInput` in `Module/src/SimulationInput.cpp`. The `material.dat` row layout (per material or per element) is decided in `MaterialData::simulationMaterialRows`. Solver reader and validation: `solver/src code/check_input.for` (`material.dat` at line 263). Test: `tests/tst_input_contract.cpp`.

## material.dat

- **Forward run**: one row per material. One row per element when the mesh uses a random field (`MaterialData::hasRandomFieldInMesh`) or any cell has a per-cell override (`GridData::cellPropertyMask`). Rows hold realized values from `GridData::getCellProperties`.
- **Inverse run**: one row per element (`nmat == nelem`), always the material mean. The solver estimates the parameters from measured water levels starting at the mean, so realized random-field values are intentionally not written. Do not file this as a bug.
- Materials not used by any mesh cell do not trigger per-element rows.

## Other files

`grid-material.dat` is opened by the solver only for inverse runs (`solver/src code/nuli.for:1184`, guarded by `mponly.ne.1` at line 1179). Element node order is the solver order `{0,1,5,4,3,2,6,7}` (`exportElementFile`).
