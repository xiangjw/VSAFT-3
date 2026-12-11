# Phase 4.1: MainWindow slot map

Where each `MainWindow` slot and helper goes. Built from `GUI/include/MainWindow.h` and the definitions in `GUI/src/MainWindow*.cpp`. Mapping is by name and by the panel member each one touches. Confirm call sites in each 4.2 commit before moving code.

## Outcome (end of phase 4)

The sections below are the original 4.1 plan. Where each item actually went, on `phase4-mainwindow`:

| Item | Now lives in |
|---|---|
| New-grid prompt | `GridPanel::promptNewGrid` |
| Quick-assign material and BC combo fill | `MaterialsPanel`, `BCManagerPanel` |
| Run simulation (select dir, export files, run) | `ControlPanel`; `MainWindow::onRunSimulation` only wires it |
| Result menu Tecplot launches | `TecplotLauncher` (owns the path that replaced `tecPlotDir_`; `onTecplotDirectory` stays as the path dialog) |
| Well legend counts | `LegendPanel` |
| Hover and pick text | `InfoPanel` |
| Assign material / BC to selection | `SelectionAssign` (uses `GridLayers::forView` for the all-layers max) |
| Theme stylesheet loading | `ThemeLoader` (`MainWindow::applyTheme` and the three theme slots stay) |
| `.vsp` view-state block | `ProjectViewState` |
| `.vvw` file read and write | `ViewSettingsFile` |
| View capture and apply across `VTKView`, `ViewPanel`, `LegendPanel` | `ViewStateIO` (`onSaveView` / `onLoadView` call it) |
| Menu and toolbar builders | `MainWindowMenus.cpp` (includes the view-mode, property-combo and legend-dialog slots) |
| `loadFile`, `saveFile`, recent files, dirty prompt, `closeEvent` | `MainWindowFile.cpp` (document lifecycle; no `ProjectController` was needed) |
| Left tabs, right dock, signal wiring | `createLeftTabs`, `createRightDock`, `connect*Signals` in `MainWindowUI.cpp` |
| Status-only Edit, View and Help slots (`onEdit*`, `onToggleWireframe`, `onSetView`, `onUserGuide`, ...) | Deleted; lambdas in `createMenus` (behavior unchanged: status message only) |

Stays in `MainWindow` on purpose, as wiring across panels:
- `createUniformGrid`: orchestrates `vtkView_`, `materialsPanel_`, `viewPanel_`, `initialConditionPanel_`, `gridPanel_`. Moving it into one panel would make that panel depend on the others.
- `onCurrentStressChanged`: coordinates `vtkView_`, the legend and the status bar.
- `updateMaterialComboBox`, `updateMaterialLegend`, `updateBCComboBox`, `updateBCLegend`: thin forwards to the panels.

Line counts: `MainWindow.cpp` 223 + `MainWindowSlots.cpp` 288 = 511. With the other three (`MainWindowFile` 367, `MainWindowMenus` 559, `MainWindowUI` 539) the five files total 1976. The plan's "three files under 1000" target was revised to count only `MainWindow.cpp` and `MainWindowSlots.cpp`.

Open questions 1 and 2 below were not needed: no panel calls back into `MainWindow`, and `WellPanel` and `StressPanel` were left alone. The Result slots became `TecplotLauncher` calls (question 3).
## Stays in MainWindow (docks, menus, toolbars, wiring)
- `createMenus`, `createToolbar`, `createStatusBar`, `createLayout` (`MainWindowUI.cpp`)
- `readSettings`, `writeSettings`, `closeEvent`
- `updateMenuState`, `updateSaveState`, `setDirty`, `checkDirty`

## Project files (File menu, recent files)
- Slots: `onNewProject`, `onOpenProject`, `onSaveProject`, `onSaveAsProject`, `onOpenRecentFile`
- Helpers: `loadFile`, `saveFile`, `setCurrentFile`, `updateRecentFileActions`, `strippedName`, `addExtension`
- Members: `currentFile_`, `isDirty_`, `recentFileActs_`, `separatorAct_`
- Decision: keep here. It is the document lifecycle, not a panel. Candidate for a later `ProjectController` if needed.

## Grid (`GridPanel`)
- Slots: `showNewGridDialog`, `createUniformGrid`
- Members: `gridPanel_`

## Materials (`MaterialsPanel`, `MaterialLegendPanel`)
- Slots: `onEditMaterials`
- Helpers: `updateMaterialComboBox`, `updateMaterialLegend`
- Members: `materialsPanel_`, `materialCombo_`

## Boundary conditions (`BCManagerPanel`, `BoundaryLegendPanel`)
- Slots: `onEditBoundary`
- Helpers: `updateBCComboBox`, `updateBCLegend`
- Members: `bcPanel_`, `bcCombo_`

## Wells and stresses (`WellPanel`, `StressPanel`, `WellLegendPanel`)
- Slots: `onEditWell`, `onEditPump`, `onEditMonitoring`, `onEditObservation`, `onEditGroup`, `onCurrentStressChanged`
- Helpers: `updateWellLegendCounts`
- Members: `stressPanel_`
- Note: `WellPanel` is only 1 KB, so `WellPanel` and `StressPanel` may be split. Decide in 4.2.

## Hard data (`HardDataPanel`)
- Slots: `onEditHardData`
- Members: `hardDataPanel_`

## Initial conditions (`InitialConditionPanel`)
- No slots of its own in `MainWindow`. Member `initialConditionPanel_` only; nothing to move.

## View (`ViewPanel`, `LegendPanel`)
- Slots: `onResetView`, `onToggleWireframe`, `onToggleEdges`, `onSetView`, `onViewModeChanged`, `onPropertySelectionChanged`, `onSaveView`, `onLoadView`
- Helpers: `showPropertyLegendDialog` (opens the `PropertyLegendDialog` from `LegendPanel`'s double-click)
- Members: `viewPanel_`, `legendPanel_`, `propertyCombo_`, `propertyLegendDialog_`

## Simulation and control (`ControlPanel`, `SettingsPanel`)
- Slots: `onRunSimulation`
- Helpers: `selectSimulationDirectory`, `generateSimulationFiles`
- Members: `controlPanel_`, `settingsPanel_`, `simulationDirectory_`

## Results (menu wiring only, no panel)
- Slots: `onStatePlot`, `onPropertyPlot`, `onStateContourPlot`, `onConductivityPlot`, `onStoragePlot`, `onMeanPlot`, `onOtherPlot`, `onHeadPlot`, `onDrawdownPlot`, `onScatterPlot`, `onIterationPlot`, `onTecplotDirectory`
- Members: `tecPlotDir_`
- Decision: keep here as a group, or move to a `ResultsMenu` helper in 4.3.

## Themes and help (stays in MainWindow)
- Slots: `onThemeDefault`, `onThemeDark`, `onThemeBlue`, `onUserGuide`
- Helpers: `applyTheme`, `loadStyleSheet`
- Members: `currentTheme_`, `actTheme*_`

## Edit and undo actions
- Members: `actSave_`, `actSaveAs_`, `actRun_`, `actUndo_`, `actRedo_`, `applyToAllLayers_`. Stay with the menus.

## Open questions for 4.2 and 4.3
1. Does `VTKView` or any panel call back into `MainWindow` for `updateMaterialComboBox` or `updateBCComboBox`? If so, those helpers need a signal instead of a direct call.
2. `WellPanel` (1 KB) and `StressPanel` (1 KB) may be one panel.
3. Results slots are the largest group (about 12 slots). Decide whether they stay together.
