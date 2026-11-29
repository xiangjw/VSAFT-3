# CI runner

The `Check` workflow needs an isolated Windows x64 runner labeled `vsaft-build` with the Visual Studio, Intel oneAPI, Qt, VTK, CMake, and Ninja installations at the paths in `CMakePresets.json` and `check.bat`. The viewport test also needs a usable graphical environment. Register and maintain this runner before requiring the check in branch protection.

Only same-repository pull requests run on this self-hosted runner. Grant repository write access only to trusted users; pull-request code runs with the runner account's permissions. Use an isolated, ephemeral runner without credentials or access to personal files. Fork pull requests need a separately provisioned isolated runner and workflow before they can receive this check.

The workflow checks out the event commit, configures a fresh workspace, and runs `check.bat`. Test results on a developer's dirty working tree are not evidence for the exact pull-request commit.
