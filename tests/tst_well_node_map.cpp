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

  void refinedAxisAndTiesOnEveryAxis() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 2, 2, 1.0, 1.0, 1.0));
    QVERIFY(pm.applyDisplayedAxisEdit('X', {1, 1, 1}, {2, 1, 1}).accepted()); // X nodes 0, 0.5, 1, 2, 3
    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    const Model::WellNodeMap map(pm.gridData(), mesh);

    QCOMPARE(map.solverNode(well(0.5, 0, 0)), 2);   // a refined node
    QCOMPARE(map.solverNode(well(0.8, 0, 0)), 3);   // nearer 1 than 0.5
    QCOMPARE(map.solverNode(well(0.75, 0, 0)), 2);  // tie inside the refined layer goes lower
    QCOMPARE(map.solverNode(well(3, 2, 2)), 45);    // last node of 5 x 3 x 3
    QCOMPARE(map.solverNode(well(0, 1.5, 0)), 6);   // Y tie goes lower
    QCOMPARE(map.solverNode(well(0, 0, 1.5)), 16);  // Z tie goes lower
  }

  void nodeOutsideTheMeshIsZero() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 2, 2, 1.0, 1.0, 1.0));
    pm.materialData().assignMaterialToCell(0, 0); // the corner node (0,0,0) only touches cell 0
    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    const Model::WellNodeMap map(pm.gridData(), mesh);

    QCOMPARE(map.solverNode(well(0, 0, 0)), 0); // inside the grid, but not a solver node
    QCOMPARE(map.solverNode(well(1, 0, 0)), 1); // numbering skips the dropped node
  }
};

QTEST_MAIN(TstWellNodeMap)
#include "tst_well_node_map.moc"
