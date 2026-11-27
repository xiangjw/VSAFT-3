# Phase 4.1: MainWindow slot map

Where each `MainWindow` slot and helper goes. Built from `GUI/include/MainWindow.h` and the definitions in `GUI/src/MainWindow*.cpp`. Mapping is by name and by the panel member each one touches. Confirm call sites in each 4.2 commit before moving code.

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
