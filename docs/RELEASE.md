# Release

A release is a Windows installer (`VSAFT3.msi`) built from `main`. Release branches are named `release/installer-v<version>`.

1. Branch from an up-to-date `main`: `git checkout -b release/installer-v1.0.N main`.
2. Set the version in `version.txt` and in `Install/Product.wxs` (`Version="1.0.N.0"`). Commit as "Set application version to 1.0.N".
3. Run `check.bat` and confirm it passes.
4. Build the Release binaries, then run `deploy.bat` to add the Qt runtime.
5. Build the installer: `dotnet build Install\Install.wixproj -c Release`. The build runs `Install/stage.ps1`, then `Install/test-stage.ps1`, which fails if a required file is missing.
6. Open `Install/obj/stage/Examples/` and confirm the example files are the committed ones: `git status Examples` is clean, and the staged copies match `git show HEAD:Examples/test1.vsp`.
7. Commit the installer as "Release Windows installer 1.0.N" and open a PR to `main`.

The installer ships `Examples/*.vsp` and `README.md` exactly as committed, so change an example by committing it to `main` first. A working-tree edit or a stash never reaches a release.
