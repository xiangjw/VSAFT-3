#include <QtTest/QtTest>
#include "SelectionController.h"

// Phase 3.2: selection state and polygon logic, pinned to what VTKView did before the extraction.
namespace {
SelectionController square() {
  SelectionController c;
  c.addPoint(0, 0);
  c.addPoint(10, 0);
  c.addPoint(10, 10);
  c.addPoint(0, 10);
  return c;
}
}  // namespace

class TstSelectionController : public QObject {
  Q_OBJECT

private slots:
  void toggleCellAddsThenRemoves() {
    SelectionController c;
    QVERIFY(c.toggleCell(7));
    QVERIFY(c.cells().contains(7));
    QVERIFY(!c.toggleCell(7));
    QVERIFY(c.cells().empty());
  }

  void addCellLayersPicksTheLayersFromOneSide() {
    // 2 x 2 x 1 grid, cell id = j * 2 + i
    SelectionController c;
    c.addCellLayers(Axis::X, true, 1, 2, 2, 1);  // i == 0: cells 0 and 2
    QCOMPARE(c.cells().size(), size_t(2));
    QVERIFY(c.cells().contains(0));
    QVERIFY(c.cells().contains(2));

    SelectionController d;
    d.addCellLayers(Axis::Y, false, 1, 2, 2, 1);  // far side, j == 1: cells 2 and 3
    QCOMPARE(d.cells().size(), size_t(2));
    QVERIFY(d.cells().contains(2));
    QVERIFY(d.cells().contains(3));
  }
  void toggleNodeAddsThenRemoves() {
    SelectionController c;
    QVERIFY(c.toggleNode(42));
    QCOMPARE(c.nodes().size(), size_t(1));
    QVERIFY(c.nodes().contains(42));
    QVERIFY(!c.toggleNode(42));
    QVERIFY(c.nodes().empty());
  }

  void clearNodesEmptiesTheSelection() {
    SelectionController c;
    c.addNode(1);
    c.addNode(2);
    c.addNode(2);
    QCOMPARE(c.nodes().size(), size_t(2));
    c.clearNodes();
    QVERIFY(c.nodes().empty());
  }

  void drawingFollowsThePolygonPoints() {
    SelectionController c;
    QVERIFY(!c.drawing());
    c.addPoint(1, 1);
    QVERIFY(c.drawing());
    c.removeLastPoint();
    QVERIFY(!c.drawing());
    c.removeLastPoint();  // nothing left: no-op
    QVERIFY(c.polygon().empty());
    c.addPoint(1, 1);
    c.addPoint(2, 2);
    c.clearPolygon();
    QVERIFY(!c.drawing());
  }

  void removeLastPointKeepsTheRest() {
    SelectionController c = square();
    c.removeLastPoint();
    QCOMPARE(c.polygon().size(), size_t(3));
    QCOMPARE(c.polygon().back().x, 10);
    QCOMPARE(c.polygon().back().y, 10);
  }

  void closesPolygonNeedsThreePointsAndTenPixels() {
    SelectionController c;
    c.addPoint(0, 0);
    c.addPoint(50, 0);
    QVERIFY(!c.closesPolygon(0, 0));  // only two points
    c.addPoint(50, 50);
    QVERIFY(c.closesPolygon(0, 0));
    QVERIFY(c.closesPolygon(3, 4));   // 5 px away
    QVERIFY(c.closesPolygon(9, 0));
    QVERIFY(!c.closesPolygon(10, 0)); // exactly 10 px: not inside the snap radius
    QVERIFY(!c.closesPolygon(50, 50));
  }

  void containsUsesEvenOddRayCasting() {
    const SelectionController c = square();
    QVERIFY(c.contains(5, 5));
    QVERIFY(!c.contains(15, 5));
    QVERIFY(!c.contains(-1, 5));
    QVERIFY(!c.contains(5, 15));
    QVERIFY(!c.contains(5, -1));
  }

  void containsEdgesAreHalfOpen() {
    const SelectionController c = square();
    QVERIFY(c.contains(5, 0));    // bottom edge in
    QVERIFY(!c.contains(5, 10));  // top edge out
    QVERIFY(c.contains(0, 5));    // left edge in
    QVERIFY(!c.contains(10, 5));  // right edge out
  }

  void containsHandlesAConcavePolygon() {
    SelectionController c;  // an L shape
    for (auto [x, y] : {std::pair{0, 0}, {20, 0}, {20, 10}, {10, 10}, {10, 20}, {0, 20}}) c.addPoint(x, y);
    QVERIFY(c.contains(5, 15));
    QVERIFY(c.contains(15, 5));
    QVERIFY(!c.contains(15, 15));  // the notch
  }

  void containsIsFalseBelowThreePoints() {
    SelectionController c;
    QVERIFY(!c.contains(0, 0));
    c.addPoint(0, 0);
    c.addPoint(10, 10);
    QVERIFY(!c.contains(5, 5));
  }
};

QTEST_APPLESS_MAIN(TstSelectionController)
#include "tst_selection_controller.moc"
