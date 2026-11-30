# Agent notes

## Verify

Run `check.bat` to build every target, run `ctest`, and run `tools/lint-ui.ps1`. Add each new test executable to `TEST_TARGETS` in `tests/CMakeLists.txt` so standalone builds stage their runtime.

For focused tests or large legacy grid cases, see [local verification](docs/CI.md#local-verification).

## GUI smoke tests

Use [Cua Driver](docs/CUA_DRIVER.md) for VSAFT window, dialog, menu, and viewport tests. Follow the [smoke checklist](docs/SMOKE_TEST.md) and log the result. Foreground input requires the user's explicit approval.

For work spanning multiple issues, follow `docs/ISSUE_WORKFLOW.md`.
