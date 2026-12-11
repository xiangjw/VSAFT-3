# Release

A release is an x64 Windows installer (`VSAFT3.msi`) built from a commit on `main` and published on GitHub.

## Version PR

1. Branch from an up-to-date `main`: `git checkout -b release/installer-v1.0.N main`.
2. Set the version in `version.txt` and `Install/Product.wxs` (`Version="1.0.N.0"`).
3. From PowerShell, run `check.bat`. Once it passes, run `/code-review` on the branch diff against `main` before pushing. Done when the review has run and every finding is fixed, or is named in the PR body as not applicable. Then commit as "Set application version to 1.0.N" and open a PR to `main`. Merge once the local `check.bat` passes. The GitHub `Check` workflow needs a self-hosted `vsaft-build` runner (see [CI runner](CI.md)); until one is registered, its runs stay queued and do not gate the merge. The PR contains the version changes, not the generated MSI.

## Build and verify

From a clean checkout of the release commit on `main`, run `check.bat` to build the Release binaries and verify them, then run `deploy.bat` to add the Qt runtime. Build and check the MSI from PowerShell:

```powershell
dotnet build Install\Install.wixproj -c Release -t:Rebuild
# Continue only if the build succeeded.
.\Install\test-msi.ps1 .\Install\bin\x64\Release\VSAFT3.msi
```

The build runs `Install/stage.ps1` and `Install/test-stage.ps1` to check the staged payload. The MSI check verifies x64 and that `ProductVersion` matches `version.txt`. Confirm `git status --short -- Examples README.md` is empty. Then confirm the staged copies match the committed files. The staged copies sit in subfolders of `Install/obj/stage/`, so search recursively. This prints nothing when everything matches:

```powershell
git ls-files Examples README.md | ForEach-Object { $s = Get-ChildItem Install\obj\stage -Recurse -File -Filter (Split-Path $_ -Leaf) | Select-Object -First 1; if (-not $s) { "MISSING $_" } elseif ((Get-FileHash $_).Hash -ne (Get-FileHash $s.FullName).Hash) { "DIFF $_" } }
```

Staging takes `Examples/*.vsp` and `README.md` from Git, not from working-tree edits or a stash.

## Publish

1. Tag the exact commit used to build the MSI as `installer-v1.0.N`.
2. Create the GitHub Release titled `VSAFT3 Windows installer 1.0.N`. Collect the changes with `git log installer-v1.0.<previous>..main --oneline`. Write 2–3 sentences: what changed for users, then the checks that ran. End with "Installation and upgrade were not tested." unless they were. Attach `VSAFT3.msi` and `VSAFT3.msi.sha256` (the SHA-256 of that MSI). Keep both artifacts out of Git.
3. Verify the published release points at the expected commit and exposes both assets. A merged version PR and a local MSI are not a published release.
