# Grid replacement and cell identity through refinement

Spec [Grid replacement and cell identity](../architecture-candidates/spec-grid-replacement-and-cell-identity.md)

Integration branch `improve/grid-replacement-cell-identity` at `681817a`.

| Ticket | Planned change | Verification | Status |
| --- | --- | --- | --- |
| [01](issues/01-unify-grid-replacement.md) | Share grid installation and reset policy across both creation paths | Both creation paths pass the replacement and dirty-state regressions | Resolved locally at `681817a` |
| [02](issues/02-share-refinement-cell-mapping.md) | Share the existing target-to-source traversal across refinement and replay | The uneven Y split preserves assignments and live overrides through Undo and Redo | Resolved locally at `681817a` |

Scope exclusions from the spec include solver implementation and export, section view and clipping, public interfaces, project-file format, and changes to mapping and history policies.

Latest checks at `681817a` passed. `check.bat` built all targets, ran all 19 CTest suites with both opt-in large legacy grid cases enabled, and passed UI lint. `git diff --check c8e235e...HEAD` passed.
Review follow-up covers both creation paths when history is the only source of dirtiness and checks the replayed explicit override mask. It also names the default material ID and requires three axis maps at the shared traversal.
Git deregistered all four temporary worktrees. Windows still holds one empty former worktree folder open.
