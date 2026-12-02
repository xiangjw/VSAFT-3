# Agent notes

## Verify

Run `check.bat` to build every target, run `ctest`, and run `tools/lint-ui.ps1`. Add each new test executable to `TEST_TARGETS` in `tests/CMakeLists.txt` so standalone builds stage their runtime.

For focused tests or large legacy grid cases, see [local verification](docs/CI.md#local-verification).

## GUI smoke tests

Use [Cua Driver](docs/CUA_DRIVER.md) for VSAFT window, dialog, menu, and viewport tests. Follow the [smoke checklist](docs/SMOKE_TEST.md) and log the result. Foreground input requires the user's explicit approval.

For work spanning multiple issues, follow `docs/ISSUE_WORKFLOW.md`.

## Workflow

For bug fixes and review findings, write a failing regression test first, confirm it fails, then implement the fix and rerun the tests.

## Architecture reviews

Record the branch and commit under review. Use recent Git activity to choose where to look.

Before recommending a change, trace the current callers and tests, and check related merged and open PRs and issues. Treat commits in the same PR as one change. Cite the relevant prior work and identify the specific defect, testing difficulty, or maintenance cost that remains. Link work already covered by a PR or issue to that item. If no new gap is supported, report that outcome.

## Verification

Run `check.bat` (build, ctest, lint-ui) before every commit. If any step is skipped or fails, say so in the final message and include the relevant output.

## Git

Commit work to a local feature branch. Do not push, open PRs, or merge unless explicitly asked.

## UI Verification

For GUI layout or workflow changes, launch `VSaft3.exe` from `binaries\Release` and check the result on screen before reporting it done. If the app cannot be launched, state that the layout was not visually verified.

## Build and Test Environment (Windows)

New Windows worktrees need `vcvars64`, the Qt/VTK/Intel TBB/MKL runtime DLLs on `PATH`, and `QT_QPA_PLATFORM=offscreen` for Qt tests before the test run.

## Editing Conventions

Fortran sources use CRLF line endings. Back up files before bulk scripted conversions and confirm line endings are preserved afterward.
