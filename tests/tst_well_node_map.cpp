#include <QtTest/QtTest>
#include "ProjectManager.h"
#include "SimulationMesh.h"
#include "WellDefinition.h"
#include "WellNodeMap.h"

// Pins the well-to-solver-node rule: nearest node, ties to the lower coordinate, 0 outside the grid.
class TstWellNodeMap : public QObject {
  Q_OBJECT

  static Model::WellDefinition well(double x, double y, double z) {
    Model::WellDefinition w;
    w.setX(x);
    w.setY(y);
    w.setZ(z);
    return w;
  }

private slots:
  void nearestNodeTiesAndOutside() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 2, 2, 1.0, 1.0, 1.0)); // 4 x 3 x 3 nodes, X changing fastest
    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    const Model::WellNodeMap map(pm.gridData(), mesh);

    QCOMPARE(map.solverNode(well(0, 0, 0)), 1);              // first node
    QCOMPARE(map.solverNode(well(3, 2, 2)), 36);             // last node
    QCOMPARE(map.solverNode(well(1.2, 0.9, 0.1)), 1 + 1 + 4); // rounds to (1, 1, 0)
    QCOMPARE(map.solverNode(well(1.5, 0, 0)), 2);            // tie goes to the lower coordinate
    QCOMPARE(map.solverNode(well(-0.1, 0, 0)), 0);           // outside on X
    QCOMPARE(map.solverNode(well(0, 2.1, 0)), 0);            // outside on Y
    QCOMPARE(map.solverNode(well(0, 0, 2.1)), 0);            // outside on Z
  }
};

QTEST_MAIN(TstWellNodeMap)
#include "tst_well_node_map.moc"
