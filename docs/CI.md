# CI runner

The `Check` workflow needs an isolated Windows x64 runner labeled `vsaft-build` with the Visual Studio, Intel oneAPI, Qt, VTK, CMake, and Ninja installations at the paths in `CMakePresets.json` and `check.bat`. The viewport test also needs a usable graphical environment. The Windows job enables the large legacy grid cases, including a 2,000,250-cell project. Verify both large cases on the runner before relying on the job for merges.

Only same-repository pull requests run on this self-hosted runner. Grant repository write access only to trusted users; pull-request code runs with the runner account's permissions. Use an isolated, ephemeral runner without credentials or access to personal files. Fork pull requests need a separately provisioned isolated runner and workflow before they can receive this check.

The workflow checks out the event commit, configures a fresh workspace, and runs `check.bat`. Test results on a developer's dirty working tree are not evidence for the exact pull-request commit.

## Require the Windows check

1. Register the isolated runner and confirm that GitHub lists it as online with the `vsaft-build` label.
2. Verify a passing `windows` job on a same-repository pull request. If a job stays queued, check its requested labels and runner assignment in GitHub Actions.
3. On a GitHub plan that supports branch protection for this private repository, require the passing Windows check on `main`.

Auto-merge is off for this repository. Merge a PR with `gh pr merge <N> --merge --match-head-commit <sha>` once `windows` is green. With the T3 tools, `watch_pull_request` (`until: merged`) waits for the check, then `pull_request_merge` with `method: merge` and `expectedHeadSha` does the same; `auto: true` fails here. Pass the full PR URL to `watch_pull_request` when repository context is not already attached. Afterwards sync `main` with `git fetch -q origin && git merge -q --ff-only origin/main` and delete the branch locally and on origin.

## Local verification

After configuring the `win-intel-release` preset, run `check.bat` for the full build, CTest suite, and UI lint. Run it from PowerShell or `cmd /c ".\check.bat"`; Bash `cmd //c check.bat` fails. For a focused run, pass the CMake build target and a CTest name regex. To build one target without running tests (for example, to refresh `binaries\Release\VSaft3.exe` for a GUI check), pass only the target: `.\check.bat VSaft3`. The script initializes the same toolchain in either mode and treats a regex that matches zero tests as an error. The regex matches the CTest name (`project_edits`), not the executable name (`tst_project_edits`); "No tests were found" means the regex is wrong.

If a plain `cmake --build` fails at link time with `LNK1104: cannot open file 'libircmt.lib'`, build through `.\check.bat <target>` instead.

Each new worktree needs its own configured build directory. From a Visual Studio x64 developer command prompt at that worktree's root, run `cmake --preset win-intel-release` before `check.bat`. The preset uses the tool and dependency paths in `CMakePresets.json`; check those paths if configuration fails. A missing `build/win-intel-release` means the tests did not run. After deleting a Fortran source, delete the generated `build/win-intel-release/SLE3D/CMakeFiles/SLE3D.dir/exports.def` before rebuilding, or the link fails with unresolved externals.

Enable the pre-commit UI lint once per clone with `git config core.hooksPath .githooks`. It refuses commits on `main` (override: `VSAFT_ALLOW_MAIN_COMMIT=1`) and runs `tools/lint-ui.ps1`; `check.bat` is still the full gate. `.githooks/pre-push` refuses a push without the `vsaft.reviewed` marker or a GUI/Module/Model branch lacking a smoke row (override: `VSAFT_SKIP_PREPUSH=1`). Qt tests also need the Qt, VTK, Intel TBB and MKL runtime directories on `PATH`, and `QT_QPA_PLATFORM=offscreen` for headless runs.

```powershell
.\check.bat tst_project_edits '^project_edits$'
```

A clang-cl access violation in a source file usually follows a real compile error, such as a removed helper that a call site still uses. Rebuild that one target with `.\check.bat <target>` to see the diagnostic.

When a focused test fails, `ctest --output-on-failure` and `check.bat` do not show the QtTest assertion here. Run the test binary with its output written to a file, then read the file:

```powershell
& .\binaries\Release\tst_simulation_eligibility.exe -o "$env:TEMP\elig.txt,txt"
Get-Content "$env:TEMP\elig.txt" | Select-String "FAIL|Totals" -Context 0,2
```

A QtTest binary run with its output piped prints nothing, so always use `-o file,txt`. When filtering build or test output in PowerShell, capture with `*>&1 | Out-String` before `Select-String`; a filter on the raw stream hides the failure text.

To include the two large legacy project cases in the round-trip suite, set the opt-in variable for the command and clear it afterward.

```powershell
$env:VSAFT_TEST_LARGE_GRID = '1'
.\check.bat tst_vsp_roundtrip '^vsp_roundtrip$'
Remove-Item Env:VSAFT_TEST_LARGE_GRID
```
