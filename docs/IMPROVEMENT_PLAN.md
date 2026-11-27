# VSaft3 Improvement Plan

Goal: improve maintainability and testability first, then UI, using the mattpocock skills. You do the work; each step names the skill to run.

**Non-goals:** rewriting the Fortran (SLE3D), changing the `.vsp` format, moving off Qt Widgets, performance tuning, and the Model/Module layering change (ADR only, see 1.2).

**Rules for every step**
- One branch per phase (`phase0-tests`, `phase1-cleanup`, ...), one small commit per step, so any step can be reverted alone.
- Each step is at most half a day.
- Every step ends with: Phase 0 `ctest` passes, then the smoke test (open `Examples/test1.vsp`, run the solver, view results).
- Behavior is frozen: `.vsp` files and solver output stay identical.

**Baseline facts (from the survey)**
- `GUI/src/VTKView.cpp` 3580 lines, about 69 methods; `MainWindow*.cpp` about 2.6k lines over 3 files.
- No tests, no glossary, no ADRs. Docs: `docs/ARCHITECTURE.md` (possibly stale; it names `MaterialManager`, which does not exist).
- `.vsp` is a QDataStream with magic `VSFT`, version 2 (`Module/src/ProjectManager.cpp` `writeToStream` ~450, `readFromStream` ~623).
- Solver is loaded with `QLibrary` in `GUI/src/SimulationRunner.cpp` (`chdir`, static singleton, file exchange).
- SLE3D is not a build dependency of VSaft3.

---

## Step 0: Commit the build fix (branch `main`)
- [ ] Review `git diff`: `CMakePresets.json`, `README.md`, `SLE3DRun/CMakeLists.txt`, `deploy.bat`, `GUI/CMakeLists.txt` (`VTK::RenderingAnnotation`).
- [ ] Commit them as one commit ("fix build paths and VTK link"). Leave the untracked `docs/` files out.
- Done when: `git status` shows only untracked files; a Release build passes.

## Phase 0: Safety net (`phase0-tests`) — skill: `tdd`
- [ ] 0.1 Add `enable_testing()` and a `tests/` dir with Qt Test, wired to `ctest`.
- [ ] 0.2 `.vsp` round trip: read `Examples/test1.vsp` and `test2.vsp`, write, compare bytes (or compare after a second read/write if timestamps differ).
- [ ] 0.3 Solver golden run: run each example through `RUNSLE3D`/`SimulationRunner` in a temp dir, hash the output files, and store the hashes.
- [ ] 0.4 Write the manual smoke-test checklist as `docs/SMOKE_TEST.md`.
- Done when: `ctest` is green from a clean build.
- Rollback: delete `tests/`.

## Phase 1: Hygiene and domain language (`phase1-cleanup`)
Skill: `domain-modeling`, `ponytail-audit`.
- [ ] 1.1 `domain-modeling`: write `GLOSSARY.md` (grid, layer, material, BC, well, stress, hard data, simulation, project, ...). Fix `docs/ARCHITECTURE.md` against the real code (mojibake; `MaterialManager`).
- [ ] 1.2 `domain-modeling`: write ADR 001, "Model stays Qt/VTK-dependent for now; undo stack stays in Module". Revisit after Phase 3.
- [ ] 1.3 `ponytail-audit`: run it on the repo and keep its report as a list of candidates, not an instruction.
- [ ] 1.4 Delete `randwom3d.cpp` (not in any target; superseded by `Model/src/Random3D.cpp`).
- [ ] 1.5 Delete `readme.txt` (stale notes).
- [ ] 1.6 Untrack `Install/obj`, `Install/bin`, `Install/Dist`, `HeatWaveConvert.log`, `GUI/app.aps`; extend `.gitignore`.
- [ ] 1.7 `docs/VSAFT3.msi` and `docs/vsaft.zip` (70 MB each): confirm you have a copy of any release you need elsewhere, then remove from git. De-duplicate `docs/Examples` against `Examples/`.
- [ ] 1.8 Replace the `YOUR-INSTALLER-GUID-HERE` placeholder with a real GUID.
- Done when: tests green; repo is smaller; docs match the code.

## Phase 2: Solver seam (`phase2-solver-seam`) — skill: `codebase-design`, then `tdd`
- [x] 2.1 Make SLE3D an explicit build dependency of VSaft3 (`add_dependencies`) and install it with the app.
- [x] 2.2 `codebase-design` on `SimulationRunner`: define one small interface (run in a directory, report progress, cancel) hiding `QLibrary`, `chdir` and the singleton. Don't touch the Fortran.
- [x] 2.3 Implement the interface with the current DLL path; add a fake for tests.
- [x] 2.4 `tdd`: test that the GUI-side run logic works against the fake (progress, error, cancel).
- Done when: golden solver hashes from 0.3 are unchanged. **Not met:** 0.3 never landed (parked in a stash, the Fortran side needs work). Solver output was compared by hand on 16 exported files only.

## Phase 3: Split `VTKView` (`phase3-vtkview`) — skill: `codebase-design`, `tdd`
- [x] 3.1 `codebase-design`: map the 69 methods into groups (rendering, picking, selection, domain access). Write the target modules and interfaces in an ADR before moving code.
- [x] 3.2 Extract selection logic into a `SelectionController` (no OpenGL needed → testable with `tdd`).
- [x] 3.3 Extract picking into a `PickingService`.
- [x] 3.4 Extract grid and well rendering into `GridRenderer` and `WellRenderer`. Done as `GridRenderer`, `GridColoring` and `Overlays`; well drawing stays in the existing `WellVisualizer`, so there is no `WellRenderer`.
- [x] 3.5 Reduce `VTKView` to a thin coordinator; check the 46 direct ProjectManager/GridData/MaterialData references and route them through interfaces.
- Do one extraction per commit. Done when: `VTKView.cpp` is well under 1000 lines and the smoke test passes. **Not met as written:** `VTKView.cpp` ended at 1163 lines (ADR 002 sets the stopping point at about 1150), `VTKView.cpp` still calls `ProjectManager::instance()` 22 times, and the smoke test rows for Phases 3 to 5 are Partial.

## Phase 4: Split `MainWindow` (`phase4-mainwindow`) — skill: `codebase-design`
- [x] 4.1 List which slots in `MainWindowSlots.cpp` belong to which panel.
- [x] 4.2 Move each panel's signals and slots into the panel (one panel per commit).
- [x] 4.3 `MainWindow` keeps only docks, menus, toolbars and wiring; the remaining `MainWindow*.cpp` files hold the menu, file and UI builders.
- Done when: `MainWindow.cpp` and `MainWindowSlots.cpp` together are well under 1000 lines (520 at the end of phase 4; all five `MainWindow*.cpp` files total 1998) and the smoke test passes.

## Phase 5: UI (`phase5-ui`) — skill: `prototype`, `codebase-design`
- [x] 5.1 Move inline `setStyleSheet` calls (for example `AboutDialog.cpp:81`, `GridDialog.cpp:65`) into `GUI/styles/{default,blue,dark}.qss`; check all three themes visually.
- [x] 5.2 `prototype`: sketch a guided workflow (Grid → Materials → BCs → Wells → Run). Throwaway; you decide whether to keep it. Verdict: variant B (checklist with counts and a "Next" button); prototype kept on branch `prototype/guided-workflow` (d6c522b).
- [x] 5.3 Implement the chosen workflow in small steps (panel order, enabled/disabled states, progress hints). Done: a WorkflowGuide checklist above the left tabs (Grid, Materials, BCs, Wells, Run) with a Next button; the Run row is disabled without a grid and ticks after a successful run until the next edit, load or new project. Panel order left unchanged because the checklist already reads in workflow order.
- [x] 5.4 Simplify `WellAssignDialog` (839 lines) and `MaterialPropertiesDialog` (589 lines) with `codebase-design`. Done: WellAssignDialog is now table-driven (one series table, one addEditorTab) and MaterialPropertiesDialog shares one property list and two lognormal sync helpers; the two files lost about 250 lines in total.
- Done when: smoke test passes and all three themes look consistent.

## Phase 6: Review and wrap-up — skill: `code-review`
- [x] Run `code-review` after each phase against the branch point, not only at the end. Phases 2 to 5 were reviewed together at the end (2026-11-27, since `d2123e6`), not per phase.
- [x] Update `GLOSSARY.md`, the ADRs and `docs/ARCHITECTURE.md`.
- [x] Revisit ADR 001 (Model/Module layering): decided to keep it deferred; no trigger has occurred (see the ADR).
