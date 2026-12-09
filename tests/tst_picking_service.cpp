#include <QtTest/QtTest>
#include <vtkCell.h>
#include <vtkCellData.h>
#include <vtkPolyData.h>
#include <vtkRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkUnsignedCharArray.h>
#include <vtkUnstructuredGrid.h>
#include "GridBuilder.h"
#include "GridLayers.h"
#include "GridRenderer.h"
#include "MaterialData.h"
#include "MaterialDefinition.h"
#include "PickingService.h"
#include "SelectionController.h"

namespace {
void verifyMesh(vtkUnstructuredGrid* grid, double originX, double originY, double originZ) {
  QCOMPARE(grid->GetNumberOfPoints(), vtkIdType{12});
  QCOMPARE(grid->GetNumberOfCells(), vtkIdType{2});
  QCOMPARE(grid->GetPoints()->GetDataType(), VTK_DOUBLE);
  const double expectedX[] = {originX, originX + 1.0, originX + 2.0};
  for (vtkIdType point = 0; point < 12; ++point) {
    const auto* coordinates = grid->GetPoint(point);
    QCOMPARE(coordinates[0], expectedX[point % 3]);
    QCOMPARE(coordinates[1], originY + (point / 3) % 2);
    QCOMPARE(coordinates[2], originZ + point / 6);
  }
  const vtkIdType corners[][8] = {{0, 1, 4, 3, 6, 7, 10, 9}, {1, 2, 5, 4, 7, 8, 11, 10}};
  auto* materials = grid->GetCellData()->GetArray("MaterialId");
  QVERIFY(materials);
  QCOMPARE(materials->GetNumberOfTuples(), vtkIdType{2});
  for (vtkIdType cell = 0; cell < 2; ++cell) {
    QCOMPARE(grid->GetCellType(cell), static_cast<int>(VTK_HEXAHEDRON));
    for (int corner = 0; corner < 8; ++corner) {
      QCOMPARE(grid->GetCell(cell)->GetPointId(corner), corners[cell][corner]);
    }
    QCOMPARE(materials->GetTuple1(cell), 0.0);
  }
}
}

class TstPickingService : public QObject {
  Q_OBJECT
private slots:
  void buildersPreserveMeshGeometryAndIdentity() {
    using Model::GridBuilder;
    verifyMesh(GridBuilder::BuildStructuredHexGrid(2, 1, 1, 1.0, 1.0, 1.0), 0.0, 0.0, 0.0);
    verifyMesh(GridBuilder::BuildVariableSpacingHexGrid({1, 1}, {1}, {1}, 0, 0, 0), 0, 0, 0);
    verifyMesh(GridBuilder::BuildRefinedGrid({1, 1}, {1}, {1}, {1, 1}, {1}, {1}, 0, 0, 0), 0, 0, 0);
  }

  void unevenRefinementMatchesExplicitSpacing() {
    using Model::GridBuilder;
    const auto refined = GridBuilder::BuildRefinedGrid({2, 3}, {1}, {1}, {2, 1}, {1}, {1}, 10, -2, 5);
    const auto explicitGrid = GridBuilder::BuildVariableSpacingHexGrid({1, 1, 3}, {1}, {1}, 10, -2, 5);
    QCOMPARE(refined->GetNumberOfPoints(), vtkIdType{16});
    QCOMPARE(refined->GetNumberOfCells(), vtkIdType{3});
    QCOMPARE(refined->GetPoint(3)[0], 15.0);
    for (vtkIdType point = 0; point < 16; ++point) {
      double coordinates[3];
      refined->GetPoint(point, coordinates);
      for (int axis = 0; axis < 3; ++axis) {
        QCOMPARE(coordinates[axis], explicitGrid->GetPoint(point)[axis]);
      }
    }
    for (vtkIdType cell = 0; cell < 3; ++cell) {
      for (int corner = 0; corner < 8; ++corner) {
        QCOMPARE(refined->GetCell(cell)->GetPointId(corner), explicitGrid->GetCell(cell)->GetPointId(corner));
      }
    }
  }

  // Boundary rule: on the model surface, or between active and Not Used cells. Cells 0 and 1 are
  // active, cell 2 is Not Used; x index of node n is n % 4.
  void nodeOnBoundaryFollowsSurfaceAndActiveInterface() {
    auto grid = Model::GridBuilder::BuildStructuredHexGrid(3, 1, 1, 1.0, 1.0, 1.0);
    Model::MaterialData materials;
    const int sand = materials.addMaterial(Model::MaterialDefinition(0, "Sand"));
    materials.assignMaterialToCells({0, 1}, sand);
    const std::unordered_set<vtkIdType> noSurface;
    const std::unordered_set<vtkIdType> surface{0};
    QVERIFY(PickingService::isNodeOnBoundary(0, grid, surface, materials));      // on the surface
    QVERIFY(!PickingService::isNodeOnBoundary(0, grid, noSurface, materials));   // not a surface node
    QVERIFY(PickingService::isNodeOnBoundary(2, grid, noSurface, materials));    // active | Not Used
    QVERIFY(!PickingService::isNodeOnBoundary(1, grid, noSurface, materials));   // inside the active run
    QVERIFY(!PickingService::isNodeOnBoundary(0, nullptr, surface, materials));  // no grid
  }

  void intersectedFiltersPreserveCellAndNodeIdentities() {
    auto grid = Model::GridBuilder::BuildStructuredHexGrid(3, 1, 1, 1.0, 1.0, 1.0);
    auto material = vtkSmartPointer<vtkUnsignedCharArray>::New();
    material->SetName("CellVisibility");
    for (const auto value : {1, 0, 1}) material->InsertNextValue(value);
    grid->GetCellData()->AddArray(material);
    auto layer = vtkSmartPointer<vtkUnsignedCharArray>::New();
    layer->SetName("LayerVisibility");
    for (const auto value : {0, 1, 1}) layer->InsertNextValue(value);
    grid->GetCellData()->AddArray(layer);
    auto renderer = vtkSmartPointer<vtkRenderer>::New();
    GridRenderer display;
    QVERIFY(display.rebuildWithVisibility(renderer, grid));
    auto* surface = display.surfaceFilter()->GetOutput();
    QVERIFY(surface->GetNumberOfCells() > 0);
    for (vtkIdType face = 0; face < surface->GetNumberOfCells(); ++face)
      QCOMPARE(PickingService::volumeCellOf(surface, static_cast<long>(face)), 2L);
    std::unordered_set<vtkIdType> expected;
    auto* cell = grid->GetCell(2);
    for (vtkIdType index = 0; index < cell->GetNumberOfPoints(); ++index)
      expected.insert(cell->GetPointId(index));
    QVERIFY(PickingService::surfaceNodeIds(surface) == expected);

    auto window = vtkSmartPointer<vtkRenderWindow>::New();
    window->SetSize(400, 400);
    window->AddRenderer(renderer);
    PickingService picking(renderer);
    SelectionController polygon;
    polygon.addPoint(-10000, -10000);
    polygon.addPoint(10000, -10000);
    polygon.addPoint(10000, 10000);
    polygon.addPoint(-10000, 10000);
    const auto cells = picking.cellsInPolygon(polygon, grid, ViewDirection::Top, {3, 1, 1});
    QCOMPARE(cells.size(), size_t(1));
    QCOMPARE(cells.front(), 2L);
    const auto nodes = picking.nodesInPolygon(polygon, surface, ViewDirection::Top, {3, 1, 1});
    // Top view reaches only the top node plane: 4 of the cell's 8 nodes
    QCOMPARE(nodes.size(), size_t(4));
    for (const auto node : nodes) QVERIFY(expected.contains(static_cast<vtkIdType>(node)));
  }

  void surfacePicksFollowVisibilityRebuilds() {
    auto grid = Model::GridBuilder::BuildStructuredHexGrid(3, 1, 1, 1.0, 1.0, 1.0);
    auto renderer = vtkSmartPointer<vtkRenderer>::New();
    GridRenderer display;
    const GridLayers::Dims dims{3, 1, 1};
    const auto layers = GridLayers::forView(ViewDirection::Left, dims);

    for (int visibleCell : {2, 1, 0}) {
      const int layer = visibleCell + 1;
      GridRenderer::setLayerVisibility(grid, dims, layers, {layer, layer});
      QVERIFY(display.rebuildWithVisibility(renderer, grid));
      auto* surface = display.surfaceFilter()->GetOutput();
      QVERIFY(surface->GetNumberOfCells() > 0);
      for (vtkIdType face = 0; face < surface->GetNumberOfCells(); ++face)
        QCOMPARE(PickingService::volumeCellOf(surface, static_cast<long>(face)), static_cast<long>(visibleCell));
    }

    GridRenderer::setLayerVisibility(grid, dims, layers, {1, 3});
    QVERIFY(display.rebuildWithVisibility(renderer, grid));
    auto* surface = display.surfaceFilter()->GetOutput();
    QVERIFY(!surface->GetCellData()->HasArray("FullGridCellIds"));
    std::unordered_set<long> cells;
    for (vtkIdType face = 0; face < surface->GetNumberOfCells(); ++face)
      cells.insert(PickingService::volumeCellOf(surface, static_cast<long>(face)));
    QCOMPARE(cells.size(), size_t(3));
    QVERIFY(cells.contains(0));
    QVERIFY(cells.contains(1));
    QVERIFY(cells.contains(2));
  }

  void surfaceNodeIdsFollowFilteredCells() {
    auto grid = Model::GridBuilder::BuildStructuredHexGrid(3, 1, 1, 1.0, 1.0, 1.0);
    auto visibility = vtkSmartPointer<vtkUnsignedCharArray>::New();
    visibility->SetName("LayerVisibility");
    visibility->InsertNextValue(0);
    visibility->InsertNextValue(0);
    visibility->InsertNextValue(1);
    grid->GetCellData()->AddArray(visibility);
    auto renderer = vtkSmartPointer<vtkRenderer>::New();
    GridRenderer display;
    QVERIFY(display.rebuildWithVisibility(renderer, grid));

    const auto nodes = PickingService::surfaceNodeIds(display.surfaceFilter()->GetOutput());
    std::unordered_set<vtkIdType> expected;
    auto* cell = grid->GetCell(2);
    for (vtkIdType index = 0; index < cell->GetNumberOfPoints(); ++index)
      expected.insert(cell->GetPointId(index));
    QVERIFY(nodes == expected);
  }

  void polygonSelectsOnlyVisibleCells_data() {
    QTest::addColumn<QString>("filter");
    QTest::newRow("material") << QStringLiteral("CellVisibility");
    QTest::newRow("layer") << QStringLiteral("LayerVisibility");
  }

  void polygonSelectsOnlyVisibleCells() {
    QFETCH(QString, filter);
    auto grid = Model::GridBuilder::BuildStructuredHexGrid(2, 1, 1, 1.0, 1.0, 1.0);
    auto visibility = vtkSmartPointer<vtkUnsignedCharArray>::New();
    visibility->SetName(filter.toUtf8().constData());
    visibility->InsertNextValue(1);
    visibility->InsertNextValue(0);
    grid->GetCellData()->AddArray(visibility);

    auto window = vtkSmartPointer<vtkRenderWindow>::New();
    window->SetSize(400, 400);
    auto renderer = vtkSmartPointer<vtkRenderer>::New();
    window->AddRenderer(renderer);
    renderer->GetActiveCamera();
    PickingService picking(renderer);
    SelectionController polygon;
    polygon.addPoint(-10000, -10000);
    polygon.addPoint(10000, -10000);
    polygon.addPoint(10000, 10000);
    polygon.addPoint(-10000, 10000);

    const auto selected = picking.cellsInPolygon(polygon, grid, ViewDirection::Top, {2, 1, 1});
    QCOMPARE(selected.size(), size_t(1));
    QCOMPARE(selected.front(), 0L);
  }

  // Polygon picks reach only the layer nearest the viewer: Top sees the highest Z layer, Bottom the lowest.
  void polygonSelectsOnlyFrontLayer() {
    auto grid = Model::GridBuilder::BuildStructuredHexGrid(1, 1, 2, 1.0, 1.0, 1.0);
    auto window = vtkSmartPointer<vtkRenderWindow>::New();
    window->SetSize(400, 400);
    auto renderer = vtkSmartPointer<vtkRenderer>::New();
    window->AddRenderer(renderer);
    PickingService picking(renderer);
    SelectionController polygon;
    polygon.addPoint(-10000, -10000);
    polygon.addPoint(10000, -10000);
    polygon.addPoint(10000, 10000);
    polygon.addPoint(-10000, 10000);
    const GridLayers::Dims dims{1, 1, 2};

    const auto top = picking.cellsInPolygon(polygon, grid, ViewDirection::Top, dims);
    QCOMPARE(top.size(), size_t(1));
    QCOMPARE(top.front(), 1L);

    const auto bottom = picking.cellsInPolygon(polygon, grid, ViewDirection::Bottom, dims);
    QCOMPARE(bottom.size(), size_t(1));
    QCOMPARE(bottom.front(), 0L);

    // A freely rotated camera has no preset view: every drawn cell is pickable.
    QCOMPARE(picking.cellsInPolygon(polygon, grid, std::nullopt, dims).size(), size_t(2));

    // Nodes: only the top face of the highest layer (4 of the 12 nodes) when viewed from Top.
    auto visibility = vtkSmartPointer<vtkUnsignedCharArray>::New();
    visibility->SetName("CellVisibility");
    visibility->InsertNextValue(1);
    visibility->InsertNextValue(1);
    grid->GetCellData()->AddArray(visibility);
    GridRenderer display;
    QVERIFY(display.rebuildWithVisibility(renderer, grid));
    const auto nodes = picking.nodesInPolygon(polygon, display.surfaceFilter()->GetOutput(), ViewDirection::Top, dims);
    QCOMPARE(nodes.size(), size_t(4));
    for (const auto node : nodes) QVERIFY(node >= 8 && node <= 11);

    // A hidden front layer passes the pick to the nearest visible layer: the top face of cell 0.
    visibility->SetValue(1, 0);
    visibility->Modified();
    QVERIFY(display.rebuildWithVisibility(renderer, grid));
    const auto hiddenTop = picking.cellsInPolygon(polygon, grid, ViewDirection::Top, dims);
    QCOMPARE(hiddenTop.size(), size_t(1));
    QCOMPARE(hiddenTop.front(), 0L);
    const auto hiddenTopNodes =
        picking.nodesInPolygon(polygon, display.surfaceFilter()->GetOutput(), ViewDirection::Top, dims);
    QCOMPARE(hiddenTopNodes.size(), size_t(4));
    for (const auto node : hiddenTopNodes) QVERIFY(node >= 4 && node <= 7);

    // No grid size: cells and nodes agree on picking nothing.
    QVERIFY(picking.cellsInPolygon(polygon, grid, ViewDirection::Top, {0, 0, 0}).empty());
    QVERIFY(picking.cellsInPolygon(polygon, grid, ViewDirection::Bottom, {0, 0, 0}).empty());
    QVERIFY(
        picking.nodesInPolygon(polygon, display.surfaceFilter()->GetOutput(), ViewDirection::Top, {0, 0, 0}).empty());
    QCOMPARE(picking.nodesInPolygon(polygon, display.surfaceFilter()->GetOutput(), std::nullopt, dims).size(),
             size_t(8));
  }

  // One front layer for the whole grid: where the top layer is hidden in only some columns, the lower cells
  // showing through the hole are not pickable.
  void polygonUsesOneFrontLayerForWholeGrid() {
    auto grid = Model::GridBuilder::BuildStructuredHexGrid(2, 1, 2, 1.0, 1.0, 1.0);
    auto window = vtkSmartPointer<vtkRenderWindow>::New();
    window->SetSize(400, 400);
    auto renderer = vtkSmartPointer<vtkRenderer>::New();
    window->AddRenderer(renderer);
    PickingService picking(renderer);
    SelectionController polygon;
    polygon.addPoint(-10000, -10000);
    polygon.addPoint(10000, -10000);
    polygon.addPoint(10000, 10000);
    polygon.addPoint(-10000, 10000);

    auto visibility = vtkSmartPointer<vtkUnsignedCharArray>::New();
    visibility->SetName("CellVisibility");
    for (const unsigned char v : {1, 1, 0, 1}) visibility->InsertNextValue(v);  // cell 2, top of column 0, hidden
    grid->GetCellData()->AddArray(visibility);

    const auto top = picking.cellsInPolygon(polygon, grid, ViewDirection::Top, {2, 1, 2});
    QCOMPARE(top.size(), size_t(1));
    QCOMPARE(top.front(), 3L);
  }
};

QTEST_APPLESS_MAIN(TstPickingService)
#include "tst_picking_service.moc"
