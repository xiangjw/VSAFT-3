# CI runner

The `Check` workflow needs an isolated Windows x64 runner labeled `vsaft-build` with the Visual Studio, Intel oneAPI, Qt, VTK, CMake, and Ninja installations at the paths in `CMakePresets.json` and `check.bat`. The viewport test also needs a usable graphical environment. The Windows job enables the large legacy grid cases, including a 2,000,250-cell project. Verify both large cases on the runner before relying on the job for merges.

Only same-repository pull requests run on this self-hosted runner. Grant repository write access only to trusted users; pull-request code runs with the runner account's permissions. Use an isolated, ephemeral runner without credentials or access to personal files. Fork pull requests need a separately provisioned isolated runner and workflow before they can receive this check.

The workflow checks out the event commit, configures a fresh workspace, and runs `check.bat`. Test results on a developer's dirty working tree are not evidence for the exact pull-request commit.

## Require the Windows check

1. Register the isolated runner and confirm that GitHub lists it as online with the `vsaft-build` label.
2. Verify a passing `windows` job on a same-repository pull request. If a job stays queued, check its requested labels and runner assignment in GitHub Actions.
3. On a GitHub plan that supports branch protection for this private repository, require the passing Windows check on `main`.

## Local verification

After configuring the `win-intel-release` preset, run `check.bat` for the full build, CTest suite, and UI lint. For a focused run, pass the CMake build target and a CTest name regex. The script initializes the same toolchain in either mode and treats a regex that matches zero tests as an error.

```powershell
.\check.bat tst_project_edits '^project_edits$'
```

To include the two large legacy project cases in the round-trip suite, set the opt-in variable for the command and clear it afterward.

```powershell
$env:VSAFT_TEST_LARGE_GRID = '1'
.\check.bat tst_vsp_roundtrip '^vsp_roundtrip$'
Remove-Item Env:VSAFT_TEST_LARGE_GRID
```
