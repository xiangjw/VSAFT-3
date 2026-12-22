# Simulation input publication and represented Material policy

## Problem Statement

When a Project produces Simulation input files, a failure can leave an incomplete set of files in the destination. File writers report some failures separately, and a successful file open does not establish that all output was written successfully. Users need a reliable indication of whether the input set is ready to use and an understandable error when it is not.

Material validation and Simulation export also make related decisions in separate paths about which Material definitions are represented. Keeping those decisions consistent matters because warnings must describe the Materials relevant to the Simulation while exported records and Cell references retain their existing meaning.

## Solution

Give Simulation input publication a coherent success and failure policy, and concentrate the shared Material representation rules in the Model. Preserve existing Simulation formats, ordering, warning behavior, and Undo policy. Do not modify solver code.

## User Stories

1. As a modeler, I want a successful export to produce the complete expected input set, so that I can run the Simulation.
2. As a modeler, I want an export to report a file creation failure, so that I know the input set is not ready.
3. As a modeler, I want a write or flush failure to be reported, so that incomplete output is not reported as successful.
4. As a modeler, I want a useful error identifying the failed operation or file, so that I can correct the problem.
5. As a modeler, I want failed publication to avoid presenting a partial set as a successful export, so that I do not unknowingly use incomplete input.
6. As a modeler, I want existing output protected from failures where the publication mechanism can do so, so that a failed export does not unnecessarily destroy usable files.
7. As a modeler, I want temporary export artifacts cleaned up when possible, so that they do not confuse later work.
8. As a modeler, I want successful output to retain its existing names, formats, ordering, and references, so that the solver accepts it as before.
9. As a modeler, I want Forward Simulation warnings to include applicable unused Material definitions, so that I can address their properties before exporting.
10. As a modeler, I want Inverse Simulation warnings to concern Materials represented by active Cells, so that warnings reflect the Simulation.
11. As a modeler, I want excluded Cells to remain excluded from Simulation input, so that they do not affect calculations.
12. As a modeler, I want repeated Cell assignments to a Material to produce the existing warning and export behavior, so that duplication does not change my results.
13. As a modeler, I want sparse Material IDs and Cell references handled consistently, so that exported Cells refer to the intended records.
14. As a developer, I want warning and export decisions to share their representation rules, so that future changes remain consistent.
15. As a developer, I want warning validation to avoid constructing unnecessary export rows, so that validation remains efficient.

## Implementation Decisions

- ProjectManager remains the public orchestration seam for validation and Simulation export. Model owns Material representation rules, respecting the existing dependency direction.
- Introduce a cohesive publication policy for the complete expected set of Simulation input files. Define its staging, cleanup, error propagation, and handling of existing destination files before implementation; do not assume that replacing a directory is atomic or supported on every filesystem.
- Report failure when a required file cannot be opened, written, flushed, or closed successfully, as supported by the underlying I/O facilities. Preserve an actionable error rather than reporting success after a detected write failure.
- Rollback is best effort. If a replacement fails after some destination files have changed, publication restores the files it already replaced (removing any that were new) using the same replace operation, and reports "Simulation input unchanged" only when that restore succeeds. If the restore also fails, the message names the files left mixed. Document these limits: the restore can fail for the same reason as the original replacement, it is not transactional across filesystems, and it gives no recovery from process termination between replacements.
- Preserve current file formats, contents, record ordering, Cell and Node numbering, excluded-Cell behavior, transport options, and solver-facing conventions. No solver changes are part of this work.
- Centralize the shared decision about represented Material definitions without forcing validation to allocate per-Cell export rows. Keep the distinct requirements of warnings and export rows: Forward uses the existing nonzero-definition ordering; Inverse export retains per-active-Cell rows, while warnings identify represented definitions once using existing resolution and ordering.
- Preserve existing validation behavior, including warning order, duplicate-ID resolution, and handling of invalid inputs; do not introduce unrelated policy changes.
- Keep Project editing and Undo/Redo behavior unchanged.

## Testing Decisions

- Test observable outcomes through ProjectManager, preferring existing Project export and validation seams over new public interfaces. Tests should assert file contents, references, warnings, return status, and useful error information rather than internal call sequences.
- Use temporary destinations and existing ProjectManager export and validation tests as prior art. Cover successful Forward and Inverse exports, transport settings where relevant, sparse IDs, unused definitions, repeated assignments, and excluded Cells.
- Exercise a failure after publication has begun, as well as inability to create a required output. Use a deterministic test mechanism appropriate to the platform; add the narrowest internal seam only if filesystem-based failure cannot be made reliable.
- Verify the implemented policy for pre-existing destination files and temporary artifacts on failure. Assert only guarantees the implementation actually provides.
- Retain characterization coverage for warning order, duplicate-ID resolution, Material row order, Cell references, and output compatibility. Add a failing regression before changing behavior for any confirmed defect.
- Run the repository's required build, tests, and UI lint; report any unavailable checks.

## Out of Scope

- Solver implementation or solver input format changes.
- New Material semantics, validation rules, UI workflows, or Undo policy.
- Promising transactionality across filesystems or recovery from process termination unless explicitly designed and verified.
- Publishing this specification as a GitHub issue.

## Further Notes

The architecture review identified potential failure handling gaps by inspecting the code; it did not reproduce a failed write. Establish and document the achievable publication guarantees during implementation.
