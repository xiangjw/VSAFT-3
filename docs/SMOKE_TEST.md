# Manual smoke test

Run after every refactor step that touches GUI, Module or Model code.
Automated tests (`ctest`) cover the `.vsp` round trip only. This checklist covers the rest.

Build first: `binaries/Release/VSaft3.exe` must exist (see the build steps in the plan).

## 1. Open and save

1. Start `VSaft3.exe`.
2. **File > Open...** and pick `tests/data/test1.vsp`. It loads with no error dialog.
3. The 3D view shows the grid and the model tree is populated.
4. **File > Save As...** to a scratch folder, close, reopen the saved file. The view looks the same.
5. Repeat steps 2-3 with `tests/data/test2.vsp`.

## 2. View

1. **View > Wireframe** (a stub: only sets a status message) and **Show Edges** toggle without crashing.
2. **View > Set View** > Top, Bottom, Front, Back, Left, Right each reorient the camera.
3. **View > Theme** > Default, Dark, Blue each restyle the window. Restart and the last theme is kept.

## 3. Edit

1. Open the dialogs in the **Edit** and **Tools** menus. Each opens and closes (Cancel) without error.
2. Change one value, press OK, and confirm **Save** is enabled. The title bar has no unsaved mark; the dirty state only gates Save and the exit prompt.

## 4. Run simulation

Known issue: the exporter writes a 2-line `problem.dat`, but the solver reads 6 values. The run is expected to fail until the Fortran side is fixed (see the parked stash "phase0.3").

1. **Analysis > Run Simulation**, pick an empty folder.
2. The input files appear in the folder (`grid.dat`, `node.dat`, `element.dat`, `material.dat`, ...).
3. Record the result here: **expected today = "problem.dat does not contain enough data"**. Any other outcome is a behavior change.

## 5. Exit

1. **File > Exit** with unsaved changes asks to save. Choose Discard and the app closes with no crash.

## 6. Phase 3 batch (3D view)

Covers everything the Partial rows for steps 3.2 to 3.5k left unverified. Open `tests/data/test1.vsp` first. Needs real mouse input in the 3D view, so it is run by hand or with `--headed` (ask first).

### Picking and selection (3.2, 3.3, 3.4c, 3.5a, 3.5h)

1. Node Picking: click a surface node. A sphere appears; click it again and it goes. The status bar names the mode.
2. Cell Picking: click a cell. Its outline appears; click again to remove it.
3. Polygon (in Node mode, then Cell mode): click 4 points, click near the first point to close. The nodes or cells inside are picked. Repeat, finishing with a double click. Right click removes the last point. Esc leaves the mode.
4. Polygon with no Node or Cell mode active: it does not refuse. The status bar shows "Polygon selection enabled" and the checkbox reads checked, but nothing draws.
5. Select Layers and Clear Selection pick and clear as expected.

### Assign and remove (3.4c, 3.5g, 3.5j)

1. Assign a material to picked cells: the colour changes and the picks clear.
2. Same with Apply to All Layers: the material also applies to the cells behind the picks, away from the viewer. Checked 2026-11-27: the far cells do update.
3. Assign a BC to picked nodes (single layer, then all layers): BC spheres appear in the BC colour and the node picks clear. All layers keeps boundary nodes only.
4. Remove the BC (single layer, then all layers): the spheres go. All layers removes without the boundary filter.
5. With no active stress, a BC assign or remove does nothing and clears the node picks.

### Hover (3.4d, 3.5d, 3.5i)

1. Hover a well: name and type show. Hover a BC sphere: BC type. Hover a cell: cell info. Hover empty space: info clears.

### View, clip and layers (3.4b, 3.5b, 3.5c, 3.5e)

1. Camera Top, Bottom, Front, Back, Left, Right each reorient. Reset Camera works.
2. Clip toggles and sliders cut the grid; Show Cell Boundaries toggles edges.
3. Layer range slider in each view direction, then back to all layers. Colours stay right in Material and Property view.
4. Hide and show a material in the legend: hidden cells disappear and the camera stays put.
5. Axes: corner marker and large axes visible, and still shown after a layer change.

### Colouring and grid (3.4a, 3.5f)

1. Material view and Property view switch. Property legend shows only in Property view; a custom colour scale applies and resets when the property changes.
2. Update Grid after a refinement change rebuilds the same cells. Axes resize and the picking mode survives.

### Wells (3.4d, 3.5k)

1. Wells recolour after a stress change (Pumping red, Monitoring blue, Both green, not assigned gray).
2. Legend well-type checkboxes show and hide each type.
3. Wells draw with no grid (default bounds).

Record one row in the result log.

## Result log

| Date | Commit | Pass/Fail | Notes |
|------|--------|-----------|-------|
| 2026-11-26 | dfef06f | Partial | Pass: open/save-as/reopen test1.vsp, Run Simulation (baseline error), Show Edges, exit prompt Cancel/Discard. Not verified: test2.vsp, Set View, Theme, Edit/Tools dialogs (menu popups not drivable by agent-desktop). Wireframe is a stub (onToggleWireframe only sets a status message). Grid Information panel shows "No grid" after load (baseline not checked). Title bar has no unsaved mark; dirty state only gates Save and the exit prompt. |
| 2026-11-26 | phase 2.3 | Pass (section 4 only) | Run Simulation on test1.vsp, old exe vs new exe: identical dialog text (baseline "problem.dat does not contain enough data") and 16 byte-identical exported files. Other sections not rerun; only the solver path changed. |
| 2026-11-26 | edbab4a (phase 3.2) | Partial | Headless only. Pass: launch, open test1.vsp via dialog (title shows the file, grid and BC nodes render), toggle Node Picking, Cell Picking, Polygon Selection (in node and cell mode), Clear Selection, Apply to All Layers, Camera reset, Show Cell Boundaries, Material/Property view, Camera view Left/Right/Top, close with no crash. Not verified: picking and polygon drawing inside the 3D view and the all-layers assign/remove (need real mouse clicks, i.e. --headed); Camera view Front/Bottom/Back (combo items not reachable headless). Both Node and Cell Picking read as checked at once after toggling both (not compared with main). |
| 2026-11-26 | phase 3.3 (PickingService) | Partial | Headless only: build, ctest 4/4, launch and graceful close. Not verified: every pick path (node, cell, polygon, hover over wells, BC nodes and cells, all-layers assign/remove) needs real clicks in the 3D view (--headed, not approved). |
| 2026-11-26 | phase 3.4a (GridColoring) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified: Material/Property view switching, custom colour scale, material assignment colours (could not open test1.vsp: the Open dialog refused headless keys with STALE_REF, and --headed was not approved). |
| 2026-11-26 | phase 3.4b (GridRenderer) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified: clip toggles and sliders, cell boundaries toggle, layer range and all-layers assign/remove, material hide/show, Update Grid after refinement (need an opened project and real clicks; --headed not approved). |
| 2026-11-26 | phase 3.4c (picked cells in SelectionController) | Partial | Headless only: build, ctest 4/4 (2 new cell tests), launch and clean close. Not verified (batched to end of phase 3): cell pick, polygon cell pick, select-layers, assign material and BC to cells, clear selection. |
| 2026-11-26 | phase 3.4d (well name cache and type visibility in WellVisualizer) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified (batched to end of phase 3): well hover name, legend well-type checkboxes (Pumping, Monitoring, Both, NotAssigned). |
| 2026-11-26 | phase 3.5a (Overlays) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified (batched to end of phase 3): picked-cell outline, picked-node spheres, BC node spheres and their colours and hide/show, polygon outline while drawing. |
| 2026-11-26 | phase 3.5b (layer range, one MaterialId sync) | Partial | Headless only: build, ctest 4/4 (new cellLayer test), launch and clean close. Not verified (batched to end of phase 3): layer range slider in each view direction, back to all layers, colours after a layer change in Material and Property view. |
| 2026-11-26 | phase 3.5c (WorldAxes) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified (batched to end of phase 3): corner marker and large axes visible, axes resize and move after New Grid and after Update Grid, axes still shown after a layer change. |
| 2026-11-26 | phase 3.5d (Hover) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified (batched to end of phase 3): hover over a well (name and type), a BC node (BC type) and a cell, and the cleared info when over nothing. |

| 2026-11-26 | phase 3.5e (camera look, visibility rebuild) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified (batched to end of phase 3): the six view buttons (Top, Bottom, Front, Back, Left, Right), and hiding/showing a material (camera must stay put, hidden cells must disappear). |
| 2026-11-26 | phase 3.5f (grid build helper) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified (batched to end of phase 3): Update Grid after a refinement change must still rebuild the grid with the same cells and refinement.
| 2026-11-26 | phase 3.5g (BC edit tail) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified (batched to end of phase 3): assign and remove BC on picked nodes, single layer and all layers; node picks clear and BC spheres update after each.
| 2026-11-26 | phase 3.5h (PointerTool) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified (batched to end of phase 3): node, cell and polygon picking (polygon closes on the first point, double click completes, right click undoes), Esc to exit, and the status-bar messages for each mode. |
| 2026-11-26 | phase 3.5i (hover picks in PointerTool) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified (batched to end of phase 3): hover over a well (name and type), a BC node (BC type), a cell, and over nothing (info cleared). |
| 2026-11-26 | phase 3.5j (BC all-layers helper) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified (batched to end of phase 3): assign and remove a BC on picked nodes across all layers, with and without an active stress. |
| 2026-11-26 | phase 3.5k (tidy updateWellsVisualization) | Partial | Headless only: build, ctest 4/4, launch and clean close. Not verified (batched to end of phase 3): wells draw and recolor after a stress change, with and without a grid (default bounds). |
| 2026-11-27 | da8bb78 (phase 3 batch) | Partial | Headed run on test1.vsp (not saved, discarded on exit). Found a Property View crash (heap corruption after opening test1.vsp), bisected to 3.4a (8e19772), fixed in 1f758c3 and verified headed on the fixed build. Pass: node pick and unpick, cell pick and unpick, single-layer and all-layers material assign, single-layer and all-layers BC remove, polygon in node mode, Clear Selection. Pass on 1f758c3: Material and Property view switching (legend only in Property view), custom colour scale (1e-05 to 0.5) and reset on property change, camera Bottom/Front/Back/Left/Right and Reset, layer range in Top and Front in both views, Material1 hide and show from the legend, hover on a cell (ID, position, material), a BC sphere (node, position, type) and empty space (placeholder text). Not run: polygon in cell mode, double-click finish, right-click undo and Esc, select layers, Show Cell Boundaries, clip, Update Grid and axes resize. Cannot run on test1.vsp: BC assign (BC combo lists only "(Remove BC)") and all well checks (no wells). Notes: status bar keeps "Node N selected" after deselect; first click on Assign and on a combo was sometimes swallowed in headed mode; Grid Information reads "No grid" after load. |
| 2026-11-27 | cf9de84 (phase 4.1-4.2: grid, materials, BC panel moves) | Partial | Headed run, Release build, ctest 4/4 per commit. Pass: open test1.vsp (grid shown), Property view with Kx legend (no crash), toolbar New opens Grid Configuration via GridPanel::promptNewGrid, accepting defaults builds a 10x10x5 grid ("Grid created", title "VSAFT3 - untitled", Assign Material combo defaults to Material1, Materials legend shows Material1). Not run: assigning a material through the combo after New, BC assign with real BCs (BC combo lists only "(Remove BC)" on test1.vsp, issue #7), solver run, wells. Notes: Grid Information reads "No grid" after load and after New (issue #5); material combo reads Not_Used after loading test1.vsp (same as before phase 4). |
| 2026-11-27 | b86a4af (phase 4.2, run simulation in ControlPanel) | Pass (section 4) | Headed run on test1.vsp. Toolbar Run opens "Select Simulation Directory" over the main window, exports 16 files to the chosen folder, and the SLE3D Simulation dialog shows the baseline "problem.dat does not contain enough data" output, same as before the move. Not verified: the 5 s "Simulation completed" status message (expired before the screenshot), the cancel path ("Simulation cancelled"), the export-error dialog. |
| 2026-11-27 | 85a8060 (phase 4.2, Result menu in TecplotLauncher) | Pass (Result menu) | Headed, Tecplot 360 EX 2025 R2 set as the Tecplot path for the run (setting restored to empty after). Menus driven with mouse clicks on screen coordinates. Checked the tec360.exe command line: Hydraulic Property Field passes one quoted argument "\"<dir>\property.dat\" contour.mcr" (same as before, issue #14); Saturated Hydraulic Conductivity passes <dir>\conductivity.dat contour.mcr; State Variable Fields passes the picked file and contour.mcr. Not run: the other 8 entries (same two code paths), the "Tecplot Not Configured" warning. Notes: no .mcr macros ship in the repo or binaries\Release, so Tecplot cannot run any macro; the directory entries mix / and \ in the path (old behavior). |
| 2026-11-27 | eeb4df5 (phase 4.3, SelectionAssign and InfoPanel moves) | Partial | Headed, Release build. Pass: launch and open test1.vsp (title shows the file, grid and BC nodes render, no error dialog), close with no save prompt and no crash. Node picking passes: with Node Picking toggled on by a real click, a click on a node shows a yellow sphere and "Node 367 selected"; a second click on the same node removes the sphere (the status text stays stale). Earlier misses were because the mode was not on. Not verified: cell and polygon picking (the cell-pick attempt was ambiguous), assign and remove, hover text, view buttons, Save As and reopen, Run Simulation, the Edit and Tools dialogs. Baselines seen: Grid Information reads "No grid" after load (issue #5); material combo reads Not_Used. Committed as 1e6c654. |
| 2026-11-27 | 9d679e7 (phase 4.3, file open/save and recent-file code moved to MainWindowFile.cpp) | Pass (file ops) | Headed, Release build, ctest 4/4. Pass: launch, open test1.vsp via Ctrl+O (title shows the file, grid and BC nodes render, baselines "No grid" and Not_Used unchanged), Save As to a scratch copy (title updates, file written, 11423 bytes), toolbar Open of that copy (renders the same), close after a title edit shows the "project has been modified" prompt and Discard closes the app. Not run: plain Save on an existing path, the recent-files menu entries, the Cancel path on the prompt, the invalid-file and old-format error dialogs. Clipboard restored after use.|
| 2026-11-27 | 5a64927, 920f896, a9522ce (phase 4.2 stub slots to lambdas, ViewStateIO, tidy) | Partial | Headed, Release build, ctest 4/4 and 0 warnings per commit. Pass on test1.vsp: Property View then Material View toolbar toggles (status "Property View: Cells colored by hydraulic property", legend shown), Show Cell Boundaries toggle, Camera reset ("Default view: Zoom extent, view from top"), Edit menu stubs Well and Hard Data ("Edit wells", "Edit hard data"), View > Wireframe ("Wireframe enabled"), View > Set View > Front and Top ("View set to: Front"), View > Save View writes a 215-byte .vvw ("View saved to ...") and View > Load View reads it back ("View loaded from ..."), Assign Material ("Assigned material to selected cells"), Assign BC with (Remove BC) ("Removed BC from selected nodes", all-layers "Removed BC from all layers (1-5)", matching nz=5), exit prompt appears after the assigns and Discard closes the app. Not run: the other Edit stubs, Tecplot path dialog, property legend double-click, a real BC assign (BC combo lists only (Remove BC), issue #7), Save/Open (unchanged since 9d679e7). Notes: Set View and Wireframe only change the status text and the render does not change (same as the old onSetView, status-only before this phase), so the saved view could not be compared visually. Clipboard restored. |
| 2026-11-27 | d3892f8, 9f173bb + button-role fix (phase 5.1, inline styles moved to theme files) | Pass | Headed, Release build, ctest 4/4 and 0 warnings. test1.vsp opened via Ctrl+O. Switched Default, Dark and Blue by View > Theme and screenshotted the main window in each: group boxes, buttons, tables, legends and toolbar all take the theme (Dark orange, Blue #4a90e2), no unstyled widgets. About dialog checked in Default (background image, light label and OK button as before) and Blue (light label and OK button via role "about"). Not exercised: Grid and Property Legend dialogs (not opened). Known and unchanged: "No grid" baseline label, and the About background image is hidden by the Dark and Blue QDialog background (pre-existing). Saved theme restored to Default, clipboard restored, app closed. |
| 2026-11-27 | uncommitted at log time, then the 5.3a commit (phase 5.3a, WorkflowGuide checklist above the left tabs) | Pass | Headed, Release build, ctest 4/4, 0 warnings. Empty project: rows read Grid 0 cells (open), Materials 1 defined (the default Material1), BCs 0, Wells 0, Run open; button "Next: Grid". After opening test1.vsp via Ctrl+O the rows update to Grid 500 cells, Materials 2, BCs 2 and the button becomes "Next: Wells" (refresh runs from setDirty). Clicking Next switches to the Control tab (Wells panel). Dark theme: rows and Next button take the theme (orange border). Default restored as saved theme, clipboard restored, app closed. Not exercised: Blue theme, row clicks other than Next, a project run (Run row never turns done by design). |
| 2026-11-27 | 11e45a5 (phase 5.4a, WellAssignDialog tab builders and load/save collapsed into one series table) | Pass | Headed, Release build, ctest 4/4, 0 warnings. test1.vsp opened via Ctrl+O, added Well1 on the Control tab, opened Stress01 Edit. Selected Well1, ticked Active and Enable Pumping: Status shows Pumping and a single Pumping Rates tab appears with chart title and Y axis 'Pumping Rates (m³/day)', X axis 'Time (days)'. Add Point adds a row and the chart draws the line. OK, then Edit again: the two points reload (saveTabData and loadTabData round trip). Not covered: the injection and measurement tabs (need an inverse or transport model, which test1.vsp is not); only the table entries for them are untested. Closed with Discard, clipboard restored. |
| 2026-11-27 | 9af8ab5 (phase 5.4b, MaterialPropertiesDialog shared property list and lognormal sync helpers) | Pass | Headed, Release build, ctest 4/4, 0 warnings. test1.vsp opened via Ctrl+O, Material1 selected on the Setting tab, Edit opened: values load from the project (Kx 1e-5, Kz 1e-6, porosity 0.3, Van Genuchten). Unticking Homogeneous shows a Random box on every row; ticking Random on Kx shows all 16 extra fields (Variance, Cov. Type, X/Y/Z Corr, Mean(ln), Variance(ln), Seed). Entering Variance 1e-8 sets Mean(ln) -13.8205 and Variance(ln) 4.6151, matching the hand calculation. Not covered: OK-and-reopen persistence and editing the ln fields back to linear; Cancel used so the project stayed unmodified. Closed with no save prompt, clipboard restored. |
| 2026-11-27 | 68153b0 (phase 5.3b, Run row ticks after a successful run and is disabled without a grid) | Pass | Headed, Release build, ctest 4/4, 0 warnings. Empty project: Run row greyed and the Run toolbar button greyed. After opening test1.vsp the Run row is enabled and reads open. Run (scratch output folder): the runner closed and the Run row showed the tick with 'last run succeeded'. Editing the Title field cleared the tick back to 'run from the Control tab' (setDirty). Blue theme: all five rows and the Next button take the theme. Default restored as saved theme, Discard on the close prompt, clipboard restored, repo clean. Caveat found: test1.vsp has no wells, the solver wrote 'Input file problem.dat does not contain enough data' and 'Error in input files', yet the runner printed 'Simulation completed successfully!', so the tick follows the runner's own success flag and can show on input errors (pre-existing SimulationRunner behavior, left alone because behavior is frozen). Not covered: New project reset of the tick, a load clearing it. |
| 2026-11-27 | e7d5953 (phase 5 smoke run, Default, Dark and Blue themes) | Partial | Headed, Release build. test1.vsp opened via Ctrl+O in Default. Pass: checklist (Grid 500, Materials 2, BCs 2, Wells 0, Run open, "Next: Wells"), View > Wireframe and Show Edges toggles, Set View > Front (status only, as before), Node Picking ("Node 484 selected"), Cell Picking (cell turns orange), Property View (Kx legend, status "Property View: Cells colored by hydraulic property"), Tools and Analysis menus list their items, toolbar Run to a scratch folder (runner closes with the known "problem.dat does not contain enough data" and the Run row shows the tick "last run succeeded"). Themes: Dark and Blue screenshotted with the checklist, Next button, group boxes, tabs, toolbar and right panel all themed and the Run tick kept across the switch; Default restored as saved theme (first restore click missed, fixed on relaunch). Finding: the Grid tab Apply button greys out in Default (empty project) but looks enabled in Dark and Blue, so disabled styling is missing there (not fixed). Not covered: Edit menu items (no dialog appeared, likely status-only stubs), Save As and reopen, test2.vsp, polygon select, assign material and BC, hover, camera views, clip, legend hide and show, wells (test1.vsp has none), and the Grid, Property Legend, New Grid and About dialogs in Dark and Blue. Clipboard restored, app closed. Note: two dismiss clicks landed on the T3 Code window earlier in the run (VSaft lost focus, nothing changed in VSaft). |
| 2026-11-27 | eb24657 (disabled QPushButton style in Dark and Blue) | Pass | Headed, Release build of VSaft3 only (RUNSLE3D link fails separately, not touched). Empty project, General tab: the grid Apply button is greyed in Default (baseline), and in Dark and Blue it now shows the same dim disabled look. Theme switched through View > Theme, Default restored as saved theme, app closed, clipboard restored. |
| 2026-11-27 | 5896c65 (second phase 5 smoke pass on test2.vsp, Default theme) | Partial | Headed, Release build. test2.vsp opened via Ctrl+O: checklist Grid 500, Materials 1, BCs 1, Wells 1, Run open, "Next: Run". Camera Front changes the render and axes and the layer range Max becomes 10. Inconclusive: typing Max=2 into the layer range field left the Front render unchanged (5 rows still shown), and Polygon Selection with three clicks plus a double-click produced no visible selection; synthetic clicks into the VTK view may not reach the interactor, so these are not counted as passes or as bugs. Still not covered: Edit menu dialogs, Save As and reopen, assign material and BC, hover, Back/Left/Right/Bottom views, clip, legend hide and show, and the Grid, Property Legend, New Grid and About dialogs in Dark and Blue. Phase 5 "Done when" (smoke test passes in all three themes) is therefore not claimed. Default restored as saved theme, app closed with no VSaft windows left, clipboard restored. |
