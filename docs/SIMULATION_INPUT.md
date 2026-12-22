# Simulation input files

Writer: `writeSimulationInput` in `Module/src/SimulationInput.cpp`. The `material.dat` row layout (per material or per element) is decided in `MaterialData::simulationMaterialRows`. Solver reader and validation: `solver/src code/check_input.for` (`material.dat` at line 263). Test: `tests/tst_input_contract.cpp`.

## material.dat

- **Forward run**: one row per material. One row per element when the mesh uses a random field (`MaterialData::hasRandomFieldInMesh`) or any cell has a per-cell override (`GridData::cellPropertyMask`). Rows hold realized values from `GridData::getCellProperties`.
- **Inverse run**: one row per element (`nmat == nelem`), always the material mean. The solver estimates the parameters from measured water levels starting at the mean, so realized random-field values are intentionally not written. Do not file this as a bug.
- Materials not used by any mesh cell do not trigger per-element rows.

## boundary.dat and bc.dat

Writer: `StressData::exportBoundaryFiles`. `boundary.dat` row: `node kode kodec 0 0 0`; `bc.dat` row: `node head flux concentration concentrationFlux`. `kode` is 1 for a specified head and 0 for a specified flux or no flow BC. Do not write -1: the solver treats it as a unit-gradient drainage face and ignores the flux (`solver/src code/3D_matrix.f:2939`). `kodec` is 1 for a specified concentration and 0 otherwise. The solver (`solver/src code/input.f`: `boundary.dat` row read at 931, `bc.dat` row at 965-988) reads the head where `kode >= 1`, the flux where `kode` is 0 or -2, the concentration where `kodec == 1`, and the concentration flux where `kodec == 0`. A specified flux only takes effect on a face whose nodes all have a non-zero flux (`3D_matrix.f:2947`, `2D_matrix.f` requires both nodes non-zero), so a flux node beside a head or unassigned node adds no flux. Test: `exportedTransportBoundaryFlags` in `tests/tst_project_edits.cpp`.

## Other files

`grid-material.dat` is opened by the solver only for inverse runs (`solver/src code/nuli.for:1184`, guarded by `mponly.ne.1` at line 1179). Element node order is the solver order `{0,1,5,4,3,2,6,7}` (`exportElementFile`).

## Publishing

`publishSimulationInput` writes the files to a `.vsaft-export-*` staging folder in the destination, then `publishStagedFiles` replaces the destination files one by one. If a replacement fails, the files already replaced are put back and the message says "Simulation input unchanged". Rollback is best effort, and it has these limits:

- The restore can fail for the same reason as the replacement. Then the message says "Simulation input is mixed: <files>" and lists the files left mixed.
- The rollback is not transactional across filesystems.
- If the process ends between replacements, nothing recovers the old inputs.
- The file whose replacement failed is not touched again. That is safe only because the production replace step leaves the target intact on failure.

The backup copies live in a temporary `.backup-*` folder inside the staging folder, and that folder is removed before the call returns.
