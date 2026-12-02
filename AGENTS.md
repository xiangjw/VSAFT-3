# Agent notes

## Verify

Run `check.bat` to build every target, run `ctest`, and run `tools/lint-ui.ps1`. Add each new test executable to `TEST_TARGETS` in `tests/CMakeLists.txt` so standalone builds stage their runtime.

For focused tests or large legacy grid cases, see [local verification](docs/CI.md#local-verification).

## GUI smoke tests

Use [Cua Driver](docs/CUA_DRIVER.md) for VSAFT window, dialog, menu, and viewport tests. Follow the [smoke checklist](docs/SMOKE_TEST.md) and log the result. Foreground input requires the user's explicit approval.

For work spanning multiple issues, follow `docs/ISSUE_WORKFLOW.md`.

## Workflow

For bug fixes and review findings, write a failing regression test first, confirm it fails, then implement the fix and rerun the tests.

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
