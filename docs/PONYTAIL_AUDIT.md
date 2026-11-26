# Ponytail audit (candidates, not applied)

Date: 2026-11-26. Scope: tracked C++ and CMake under `GUI/`, `Model/`, `Module/`,
`SLE3DRun/`, `tests/`. Excluded: `SLE3D/` Fortran (rewrite is a non-goal),
`docs/Examples`, `Install/`, `out/`, `binaries/`, `randwom3d.cpp`. Each candidate
was checked with a grep for callers. Nothing has been changed.

Ranked, biggest cut first:

1. `delete:` `ProjectManager::loadProject` and `saveProject` (`Module/src/ProjectManager.cpp:365`, `:395`, declared at `Module/include/ProjectManager.h:129-130`). No callers. They use a different layout from `writeToStream`, so they are also a trap. Replacement: nothing; `.vsp` goes through `writeToStream`. [Module/src/ProjectManager.cpp]
2. `delete:` Observer registration: `registerGridChangeObserver`, `registerMaterialChangeObserver`, `registerBCChangeObserver`, `registerTimeStepChangeObserver` and their four vectors (`Module/include/ProjectManager.h:122-125`, `:221-224`, `Module/src/ProjectManager.cpp:322-334`). Verified by repo-wide grep (all `.cpp`/`.h`): the register functions have no callers. The vectors are notified by `notifyGridChanged()`/`notifyTimeStepChanged()`, which have 12 call sites (`ProjectManager.cpp`, `GridManager.cpp`). Those call sites and the notify helpers go too. The earlier note said the vectors were never notified; that was wrong. Replacement: Qt signals if a view needs updates later (Phase 3). [Module/include/ProjectManager.h]
3. `delete:` `Module/include/ProjectManager.h.bak` (stale copy). Replacement: git history. [Module/include/ProjectManager.h.bak]
4. `yagni:` `DataChangeCallback` alias (`ProjectManager.h:28`) exists only for item 2. Delete with it. [Module/include/ProjectManager.h]
5. `shrink:` `Model/CMakeLists.txt`: the `USE_FFTW` define and `MKL::MKL` link are conditional, but the `#ifdef USE_FFTW` blocks in `HydroProperties.cpp` and `Random3D.cpp` are the only consumers. If the build always sets it, remove the `if` and the `#ifdef`s. Confirm the Release build defines it first. [Model/CMakeLists.txt:84-100], [Model/src/Random3D.cpp], [Model/src/HydroProperties.cpp]
6. `delete:` `deploy.bat` hard-codes `..\Qt\6.12.1\...`. It is a one-line wrapper for `windeployqt6`. Keep if you deploy by it; otherwise a note in README is enough. [deploy.bat]
7. `yagni:` `Module/include/UndoCommands.h` (305 lines) and `Module/src/UndoCommands.cpp` (507 lines): check how many command classes are used by the GUI. Any without a caller are candidates. Not verified yet. [Module/include/UndoCommands.h]
8. `yagni:` `GUI/include/SelectionManager.h` (`:20`) is a wrapper owned by `VTKView` through a `unique_ptr`. Check whether it adds more than one class's worth of logic before merging into `VTKView`. Not verified yet. [GUI/include/VTKView.h:172], [GUI/src/SelectionManager.cpp]
9. `shrink:` `GUI/src/MainWindowUI.cpp` (1089 lines) is generated-style UI setup. If it is hand-written, a `.ui` file via `AUTOUIC` would remove most of it. Large change; do not start in Phase 1. [GUI/src/MainWindowUI.cpp]
10. `stdlib:` `Module/src/GridManager.cpp` (303 lines): not reviewed. Check for hand-rolled loops that `std::` algorithms cover. Not verified yet.

Net: about -700 lines (items 1-4, plus 9 if taken later), -0 deps. Items 5-8 need checks before any cut.

Not checked (time): the rest of `GUI/src/*Panel.cpp` and `Model/src/*Data.cpp` for unused methods; a compiler-based unused-symbol pass would be more reliable than grep.
