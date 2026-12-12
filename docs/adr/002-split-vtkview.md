# ADR 002: Split VTKView into a coordinator and five modules

Status: Accepted (2026-11-27). Phase 3.1 of `docs/IMPROVEMENT_PLAN.md`.

## Context

`GUI/src/VTKView.cpp` is 3581 lines with 73 methods. One class does five jobs:
it builds and clips the VTK pipeline, colors cells, picks under the mouse,
keeps the selection, and writes material and boundary condition (BC)
assignments into `ProjectManager`. Nothing in it can be tested without an
OpenGL window.

Findings from reading the code:

- **Layer arithmetic is written four times.** The view-direction-to-axis
  switch and the cell/node `(i, j, k)` index math appear in
  `onAssignMaterialToSelectionAllLayers`, `onAssignBCToSelectionAllLayers`,
  `onRemoveBCFromSelectionAllLayers` (each about 100 lines) and
  `setVisibleLayerRange`. A `LayerPropagationConfig` helper exists at the top
  of the file, but only one of the four uses it.
- **Selection state is split.** `SelectionManager` holds the picked cells.
  `VTKView` holds the picked nodes (`selectedNodes_`) and the polygon points.
- **Well rendering already has a module.** `WellVisualizer` (307 lines) draws
  wells; `VTKView` still owns well visibility and the hover name cache.
- **Domain access:** 24 methods call `ProjectManager::instance()`. Six of them
  write (assign or remove a material or BC). The rest only read data for
  drawing.

## Decision

`VTKView` becomes a coordinator. It keeps its public interface (slots,
signals, getters) unchanged, so `MainWindow*` does not change. Behind it
there are five modules, one per extraction commit, in this order:

| Step | Module | Interface (sketch) | Needs OpenGL | Tests |
|------|--------|--------------------|--------------|-------|
| 3.2a | `GridLayers` (new, header plus cpp, free functions) | `layerAxisFor(ViewDirection)`; `propagateCells(cells, view, dims)`; `propagateNodes(nodes, view, dims)`; `cellLayer(cellId, axis, dims)` | No (no VTK either) | `tdd` |
| 3.2 | `SelectionController` (new) | `toggleCell`, `toggleNode`, `cells()`, `nodes()`, `clear()`; polygon `addPoint`, `removeLastPoint`, `closesPolygon(x, y)`, `contains(x, y)` | No | `tdd` |
| 3.3 | `PickingService` (new) | `pickCell(x, y)`, `pickSurfaceNode(x, y)`, `pickWell(x, y)`, `pickBCNode(x, y)`, each returning `std::optional<Hit>`; `toDisplay(point)` for polygon selection | Yes | smoke test |
| 3.4 | `GridRenderer` (new) | build/update grid, clip, layer range, material visibility, edges, selection and BC-node overlays, polygon feedback | Yes | smoke test |
| 3.4 | `GridColoring` (new) | `showMaterials()`, `showProperty(property, range, log)`, `setBCColor(id, color)`, refresh arrays from the project | Yes (actors) | smoke test |
| 3.4 | `WellVisualizer` (existing) | gains well and well-type visibility and the name cache | Yes | smoke test |

Rules:

1. **Reads come in as parameters, writes stay in the coordinator.** Renderers
   and coloring take `const` references to `GridData`, `MaterialData` and the
   current `Stress`. They do not call `ProjectManager::instance()`. Only
   `VTKView` calls the six `ProjectManager` write methods. No repository
   interface is added: there is one adapter, so a seam there would be
   hypothetical.
2. **The two testable modules are plain C++.** `GridLayers` and
   `SelectionController` depend only on the standard library and `Types.h`
   (`Axis`, `ViewDirection`). Polygon selection is split: `PickingService`
   projects nodes or cell centers to display coordinates, and
   `SelectionController::contains` decides.
3. **`SelectionManager` is absorbed.** Step 3.2 moved the picked nodes and the
   polygon into `SelectionController`. The picked-cell set stays in
   `SelectionManager` until 3.4, because its overlay and material code read it
   directly; it moves once `GridRenderer` takes the overlays. Its overlay and surface-to-volume mapping code moves
   into `GridRenderer` and `PickingService`. The class is deleted at the end of
   3.4.
4. **Camera stays in `VTKView`** (`setView`, `resetCamera`, camera
   properties). It is about 110 lines and is coordinator work.
5. **No behavior change.** These quirks are kept on purpose, and the
   `GridLayers` tests pin them:
   - The `minLayer`/`maxLayer` arguments of the three `...AllLayers` slots are
     clamped but never used. Propagation always runs from the picked layer to
     the far side of the grid.
   - Assigning a BC across layers keeps only boundary nodes. Removing a BC
     across layers does not filter.
   - Node propagation runs over `maxCellLayers + 1` node layers. Cell
     propagation runs over `maxCellLayers` cell layers.

## Method map

Coordinator (`VTKView`): constructor, destructor, `installInteractorStyle`,
`enableNodePicking`, `enableCellPicking`, `enablePolygonSelection`,
`disablePickingMode`, `onLeftButtonPress`, `onRightButtonPress`,
`onLeftButtonDoubleClick`, `onMouseMove` (dispatch only), `onClearCellSelection`,
`onSelectCellLayers`, `onAssignMaterialToSelection`,
`onAssignMaterialToSelectionAllLayers`, `onAssignBCToSelection`,
`onRemoveBCFromSelection`, `onAssignBCToSelectionAllLayers`,
`onRemoveBCFromSelectionAllLayers`, `onMaterialsModified`,
`onBoundaryConditionsModified`, `onWellsModified`, `onCurrentStressChanged`,
`onBCColorChanged`, `setView`, `resetCamera`, `getCameraProperties`,
`setCameraProperties`.

`GridLayers`: `LayerPropagationConfig`, the index math in the three
`...AllLayers` slots, and the layer test in `setVisibleLayerRange`.

`SelectionController`: `toggleNodeSelection`, `toggleCellSelection`,
`addPolygonPoint`, `removeLastPolygonPoint`, `isFirstPolygonPoint`,
`isPointInPolygon`, the decision half of `completePolygonSelection`,
`selectNodesInPolygon` and `selectCellsInPolygon`, and `SelectionManager`'s
picked-cell set.

`PickingService`: `cellPicker_`, `pointPicker_`, `areaPicker_`, the picking
half of `onLeftButtonPress` and `onMouseMove`, the projection half of
`selectNodesInPolygon` and `selectCellsInPolygon`, `isNodeOnBoundary`,
`filterBoundaryNodes`.

`GridRenderer`: `setupDefaultPipeline`, `buildGrid`, `updateGrid`,
`rebuildClipPipeline`, `rebuildSurfaceAndVolumeActors`,
`rebuildActorsWithVisibilityFilter`, `setVisibleLayerRange` (pipeline half),
`onClipEnabled`, `onClipPosition`, `onClipFromMin`, `onToggleCellBoundaries`,
`setMaterialVisible`, `setBoundaryConditionVisible`,
`updateNodeSelectionOverlay`, `updateBCNodeOverlay`, `drawPolygonFeedback`,
`clearPolygonFeedback`.

`GridColoring`: `ensureHeadArray`, `ensureMaterialArrays`,
`ensurePropertyArrays`, `updatePropertyArraysFromGridData`,
`refreshMaterialIndexArray`, `applyMaterialLUTColors`, `setMaterialColoring`,
`updateMaterialColors`, `updateBCColors`, `applyBCOverlayColors`,
`setViewMode`, `setPropertyToVisualize`, `setPropertyVisualizationRange`,
`updatePropertyVisualization`, `applyPropertyColoring`,
`createPropertyLookupTable`.

`WellVisualizer`: `updateWellsVisualization`, `setWellVisible`,
`setWellTypeVisible`, `wellNameCache_`.

## Outcome: how the code differs from the sketch above

The interface sketches were written before the extractions. What was built:

- `PickingService` has `pickCell(x, y, actor)`, `pickSurfaceNode(...)`, `pickAnyActor(x, y)`, `nodesInPolygon`, `cellsInPolygon`, `volumeCellOf` and `isNodeOnBoundary`. There is no `pickWell` or `pickBCNode`: wells are found with `pickAnyActor`, and BC node hover is `closestBCNode` in `Hover.h`.
- `GridRenderer` has `rebuild`, `rebuildWithVisibility`, `setMaterialVisibility`, `setEdges` and the clip filters. `showFiltered` and `showDataSet` are private. The selection, BC-node and polygon overlays are in a separate `Overlays` module.
- `GridColoring` has `syncMaterials`, `showMaterials`, `applyProperty`, `setCustomRange` and the legend. There is no `showProperty` or `setBCColor`.
- Modules added after the table: `Hover` (hover labels and closest BC node), `WorldAxes`, `Overlays`, `PointerTool` (step 3.5h) and `SelectionAssign` (applies a material or BC to the selection, with the active-stress check and its warning dialog).
- There is no `WellRenderer`; `WellVisualizer` took the well work, as planned in the table.
- `GridLayers` also holds `Look`/`lookFor`, which maps a view direction to camera orientation. Rule 4 keeps the camera in `VTKView`; this table is only data.
- Rule 1 is not fully kept: `VTKView.cpp` still calls `ProjectManager::instance()` for the material writes and to hand it to `SelectionEdit`. The BC edit gap is closed: `SelectionEdit` (GUI) owns the active-stress check, layer propagation, boundary filter and write, and `SelectionAssign` only shows the dialog. The duplicated stress check and its `qDebug` fallback are gone. With no active stress the picks are now kept. The material path is in `SelectionEdit::assignMaterial`; `VTKView::editPickedMaterial` goes through it.

## Consequences

- `VTKView.cpp` was expected to end at 600 to 900 lines. It ended at 1163 (see
  Step 3.5 result). If `GridRenderer` goes over 1000 lines, split the clip and
  layer pipeline from the overlays.
- Layer propagation and selection get unit tests. Picking, rendering and
  coloring stay covered only by the manual smoke test.
- Duplicate layer code shrinks by about 300 lines in 3.2a.
- The public interface of `VTKView` does not change in Phase 3. Narrowing it
  is Phase 4 work, together with `MainWindow`.
- Exception (2026-12-11): `VTKView::wellDrawCount()` is a read-only test seam, added in a598fe9 for the replace flow
  (issue #190). It counts `updateWellsVisualization` calls, so a test can check that a project replace draws the
  wells once. Drawing the wells is otherwise unobservable without an OpenGL window. It changes no behaviour. Phase 4
  may drop it or move it behind a test hook when it narrows the interface.

## Step 3.5h: `PointerTool` (interaction)

Added after the table above. The table left the mouse handlers with `VTKView`,
but they hold the picking mode and the polygon target, and they are the only
code that turns a click into a selection change. Keeping them there would leave
`VTKView` at about 1250 lines.

`PointerTool` (`GUI/include/PointerTool.h`) owns the mode (`SelectionMode`), the
polygon target, and the press rules. It works on `SelectionController&` and
`PickingService&`, passed in at construction. Its calls take a `Scene` of the
pick targets (grid, surface output, pick map, surface actor) and return an
`Event` (`NodeToggled`, `CellToggled`, `PolygonPointAdded`,
`PolygonPointRemoved`, `PolygonCompleted`) with the id and position. It draws
nothing and emits nothing. `VTKView` redraws and emits signals from the result.

- Rules: the press rules, the polygon completion, and the right-click undo move
  unchanged. The Qt signals, the cursors, and the status messages stay in
  `VTKView`.
- Not plain C++: the picks use VTK. The module is tested only through the smoke
  test.
- Deviation: a node press with no surface output now does nothing. The old code
  called the picker with a null output if the surface filter existed without
  output. That does not happen in practice.

## Step 3.5 result: where `VTKView` stopped

`VTKView.cpp` went from 3581 lines to 1163 (steps 3.5a to 3.5k). The 600 to 900
estimate was too low. What is left is work the ADR keeps in the coordinator:

- Qt slots and signals that `MainWindow*` connects to, and the public getters.
- The camera (`setView`, `resetCamera`, camera properties), per rule 4.
- The six `ProjectManager` write calls, per rule 1, plus the reads that feed
  each module's `Scene` and the order-sensitive restore sequence in `updateGrid`.

Checked and left alone because a move would only shuffle lines into a shallow
module: the visibility rebuild (`GridRenderer` already does it), `setViewMode`
and `setPropertyToVisualize` (already delegate to `GridColoring`),
`updateGrid`, and the well data gathering in `updateWellsVisualization`
(`WellVisualizer::updateWells` already takes wells, assignments and bounds as
parameters).

New target: stop splitting at about 1150 lines. Further cuts come with Phase 4,
when the public interface of `VTKView` narrows together with `MainWindow`.
## Out of scope (noted, not fixed)

- `isNodeOnBoundary` scans every surface point for each node, so
  `filterBoundaryNodes` is quadratic. Fix it after the split, with a test.
- The unused `minLayer`/`maxLayer` arguments look like an unfinished feature.
  Ask before changing them.

## Related

- [ADR 001](001-model-qt-vtk-and-undo-in-module.md)
- [GLOSSARY.md](../../GLOSSARY.md)
