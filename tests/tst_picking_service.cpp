#include <QtTest/QtTest>
#include <vtkCellData.h>
#include <vtkPolyData.h>
#include <vtkRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkUnsignedCharArray.h>
#include <vtkUnstructuredGrid.h>
#include "GridBuilder.h"
#include "GridRenderer.h"
#include "PickingService.h"
#include "SelectionController.h"

class TstPickingService : public QObject {
  Q_OBJECT
private slots:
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
    const auto cells = picking.cellsInPolygon(polygon, grid);
    QCOMPARE(cells.size(), size_t(1));
    QCOMPARE(cells.front(), 2L);
    const auto nodes = picking.nodesInPolygon(polygon, surface);
    QVERIFY(std::unordered_set<vtkIdType>(nodes.begin(), nodes.end()) == expected);
  }

  void surfacePicksFollowVisibilityRebuilds() {
    auto grid = Model::GridBuilder::BuildStructuredHexGrid(3, 1, 1, 1.0, 1.0, 1.0);
    auto renderer = vtkSmartPointer<vtkRenderer>::New();
    GridRenderer display;
    auto visibility = vtkSmartPointer<vtkUnsignedCharArray>::New();
    visibility->SetName("LayerVisibility");
    visibility->InsertNextValue(0);
    visibility->InsertNextValue(0);
    visibility->InsertNextValue(1);
    grid->GetCellData()->AddArray(visibility);

    for (int visibleCell : {2, 1, 0}) {
      for (int cell = 0; cell < 3; ++cell) visibility->SetValue(cell, cell == visibleCell);
      visibility->Modified();
      grid->Modified();
      QVERIFY(display.rebuildWithVisibility(renderer, grid));
      auto* surface = display.surfaceFilter()->GetOutput();
      QVERIFY(surface->GetNumberOfCells() > 0);
      for (vtkIdType face = 0; face < surface->GetNumberOfCells(); ++face)
        QCOMPARE(PickingService::volumeCellOf(surface, static_cast<long>(face)), static_cast<long>(visibleCell));
    }

    grid->GetCellData()->RemoveArray("LayerVisibility");
    QVERIFY(display.rebuildWithVisibility(renderer, grid));
    auto* surface = display.surfaceFilter()->GetOutput();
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

    const auto selected = picking.cellsInPolygon(polygon, grid);
    QCOMPARE(selected.size(), size_t(1));
    QCOMPARE(selected.front(), 0L);
  }
};

QTEST_APPLESS_MAIN(TstPickingService)
#include "tst_picking_service.moc"
