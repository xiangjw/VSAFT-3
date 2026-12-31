# Agent notes

## Verify

Run `.\check.bat` (build, ctest, lint-ui) before every commit, from PowerShell: Bash builds nothing and exits quietly, leaving a stale binary. If any step is skipped or fails, say so in the final message and include the relevant output. Add each new test executable to `TEST_TARGETS` in `tests/CMakeLists.txt` so standalone builds stage their runtime.

Focused run: `.\check.bat tst_project_edits '^project_edits$'` (build target, then the CTest name regex, not the executable name). Failing QtTest assertion, large legacy grid cases, or Windows environment: see [local verification](docs/CI.md#local-verification).

## GUI smoke tests

Use [Cua Driver](docs/CUA_DRIVER.md) for VSAFT window, dialog, menu, and viewport tests. Follow the [smoke checklist](docs/SMOKE_TEST.md), add one result-log row for every GUI, Module or Model change, and include the exact commit, driver/delivery mode, observed checks, and unverified paths. Foreground input requires the user's explicit approval.
Cua Driver is the primary GUI testing method for repeatable verification, regression checks, and release evidence. Skydive is supplementary: use it for exploratory testing, usability review, demonstrations, and discovering workflows or visual issues. Any issue found with Skydive should be reproduced and verified with Cua Driver or a deterministic automated test before it is considered fixed.

For work spanning multiple issues, follow `docs/ISSUE_WORKFLOW.md`.

## Simulation input

Before changing an exported solver input file, read [simulation input](docs/SIMULATION_INPUT.md). This includes the boundary `kode` and flow/concentration columns written by `Model/src/StressData.cpp`.

## Release

Follow [docs/RELEASE.md](docs/RELEASE.md) for any installer or version bump.

## Workflow

For bug fixes and review findings, write a failing regression test first, confirm it fails, then implement the fix and rerun the tests. A behaviour-preserving refactor or a test-only change that pins existing behaviour needs no new failing test; the existing tests must still pass, and the commit message says which case applies.

## Architecture reviews

Read [docs/ARCHITECTURE_REVIEW.md](docs/ARCHITECTURE_REVIEW.md) before any architecture review, and put it in the prompt of every sub-agent that explores for one.

## Git

- Before pushing, run `/mattpocock-skills:code-review` with `main` as the fixed point, then record it: `git config vsaft.reviewed "$(git rev-parse HEAD)"`. `.githooks/pre-push` enforces the marker. The hook checks only that the marker names the pushed commit. A diff that touches only docs or tests and is under 100 lines may be reviewed in-session against the repo's standards instead of through the skill; the PR body says "self-reviewed".
- Commit to a local feature branch. Create it before the first commit and confirm it with `git branch --show-current` (unpiped: `tail` hides a failed switch).
- Push, open PRs, and merge only when explicitly asked.
- A request to create a release authorizes the version PR, merge, tag, and GitHub Release in [docs/RELEASE.md](docs/RELEASE.md). Confirm before publishing if the build or MSI check fails.
- After a PR is ready, follow [docs/CI.md#require-the-windows-check](docs/CI.md#require-the-windows-check) for the required `windows` check, `--match-head-commit` merge, and branch cleanup.

## UI Verification

For GUI layout or workflow changes, launch `VSaft3.exe` from `binaries\Release` and check the result on screen before reporting it done. If the app cannot be launched, state that the layout was not visually verified. This includes refactors of GUI code; when foreground input is not approved, say so and ask.

## Build and Test Environment (Windows)

New worktrees need their own configured build; see [local verification](docs/CI.md#local-verification).

Commit messages go through a Bash heredoc (`git commit -F - <<'EOF'`); a PowerShell heredoc fails. `rg` is not on the Bash PATH, so search with the Grep tool. `check.bat` prints a summary and writes the full build and CTest logs to `build/win-intel-release/check-*.log`; set `CHECK_VERBOSE=1` for the whole stream.

## Editing Conventions

`.gitattributes` stores text sources with LF; lint-ui fails on CR in the index. lint-ui also fails when an edit adds or removes a UTF-8 BOM in a modified file, whatever tool made the edit. Back up files before bulk scripted conversions. Scripted edits on Windows use `[IO.File]::ReadAllText`/`WriteAllText` (`Get-Content -Encoding Byte` fails; these calls keep a UTF-8 BOM), and helper names must not shadow aliases such as `R`.
