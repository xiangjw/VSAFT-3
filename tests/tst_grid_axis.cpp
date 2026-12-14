#include <QtTest/QtTest>
#include "GridData.h"

using Model::GridData;

class TstGridAxis : public QObject {
  Q_OBJECT
private slots:
  void axisIndexNamesTheThreeAxes() {
    QCOMPARE(GridData::axisIndex('X'), 0);
    QCOMPARE(GridData::axisIndex('Y'), 1);
    QCOMPARE(GridData::axisIndex('Z'), 2);
    QCOMPARE(GridData::axisIndex('W'), -1);
    QCOMPARE(GridData::axisIndex('x'), -1);
  }

  void perAxisAccessorsMatchTheNamedOnes() {
    GridData grid;
    grid.initialize(1, 2, 3, std::vector<double>{1.0}, std::vector<double>{2.0, 2.5}, std::vector<double>{3.0, 3.5, 4.0});
    grid.setOrigin(10.0, 20.0, 30.0);
    grid.refineCellsInDirection('Y', 0, 0, 3);
    QCOMPARE(grid.origin(0), 10.0);
    QCOMPARE(grid.origin(1), 20.0);
    QCOMPARE(grid.origin(2), 30.0);
    QCOMPARE(&grid.spacing(0), &grid.xSpacing());
    QCOMPARE(&grid.spacing(1), &grid.ySpacing());
    QCOMPARE(&grid.spacing(2), &grid.zSpacing());
    QCOMPARE(&grid.refinement(0), &grid.xRefinement());
    QCOMPARE(&grid.refinement(1), &grid.yRefinement());
    QCOMPARE(&grid.refinement(2), &grid.zRefinement());
    QCOMPARE(grid.refinement(1)[0], static_cast<unsigned char>(3));
  }
};

QTEST_GUILESS_MAIN(TstGridAxis)
#include "tst_grid_axis.moc"
