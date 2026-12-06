# ADR 006: Model classes write their own Input files

Status: Accepted (2026-12-06). Found by an architecture review of `main` at ef5ca24.

## Context

`ModelSettings::exportInverseFiles` builds `sle.con`, `prior.con` and `hard.dat` as text with fixed layout
strings. The review asked whether those layouts belong in a separate inverse-file writer beside a shared
simulation-file writer.

## Decision

Each Model class keeps writing the Input files for its own data (`GridData`, `MaterialData`, `StressData`,
`TimeStepData`, `ModelSettings`). `SimulationInput.cpp` only orders the calls and owns the file list. No central
Input file writer is added. `SimulationFileWrite.h` stays a flush-and-close helper.

## Reasons

- **There is no shared writer to join.** The review first assumed one. `finishSimulationFile` is ten lines. Each
  exporter already owns its layout, and `exportInverseFiles` follows that pattern.
- **Deletion test.** A new writer would receive the same values from `ModelSettings` and hold the same strings.
  Deleting it would make nothing disappear.
- **No second adapter.** There is one writer and one caller (`SimulationInput.cpp`), so the seam would be
  hypothetical.
- **The tests already pin the output.** `tst_input_contract` checks `sle.con` byte for byte and the `prior.con`
  lines, and the Input contract check runs the files through SLE3D's `check_input`.

## Consequences

- `exportInverseFiles` stays one function. Splitting it into `sle.con`, `prior.con` and `hard.dat` builders was
  considered and skipped as cosmetic.
- `hard.dat` is always written as `0`, so the project's hard data does not reach the solver. That is feature
  work, not an interface problem. No issue is filed.

## Revisit when

- Hard-data export is implemented and `hard.dat` gets real content, or a second inverse-only file appears.
- A second consumer needs the Input file layouts without a `ModelSettings`.

## Related

- [ADR 005](005-project-manager-keeps-one-interface.md)
- [GLOSSARY.md](../../GLOSSARY.md): Input files, Input contract
