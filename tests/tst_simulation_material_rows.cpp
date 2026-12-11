#include <QtTest/QtTest>
#include "ProjectManager.h"
#include "SimulationMesh.h"

// The forward per-element rule: a forward run writes one material row per cell only when it has a random field
// or a per-cell override. Tested on the MaterialData seam, without writing files.
class TstSimulationMaterialRows : public QObject {
  Q_OBJECT

  static void addRandomKxMaterial(Module::ProjectManager& pm, int& id) {
    Model::MaterialDefinition material(0, "random");
    id = pm.addMaterial(material);
    material.setHomogeneous(false);
    material.setProperty(Model::HydroProperty::Kx,
                         Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                                            Model::HydroProperty::Kx));
    QVERIFY(pm.updateMaterial(id, material));
  }

  static void assignAllCellsTo(Module::ProjectManager& pm, int materialId) {
    QVERIFY(pm.assignMaterialToCells({0, 1, 2}, materialId));
  }

  // Three cells, all assigned to one homogeneous material (plus the project's default material).
  static void setUpHomogeneousProject(Module::ProjectManager& pm) {
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
    Model::MaterialDefinition material(0, "homogeneous");
    material.setHomogeneous(true);
    assignAllCellsTo(pm, pm.addMaterial(material));
  }

  // Values that identify the cell they were requested for: Kx = cell + 1.
  static Model::HydroPropertySet valuesForCell(vtkIdType cell) {
    Model::HydroPropertySet set;
    set.setValue(Model::HydroProperty::Kx, static_cast<double>(cell + 1));
    return set;
  }

  static void verifyValuesInCellOrder(const std::vector<Model::HydroPropertySet>& values) {
    QCOMPARE(values.size(), size_t(3));
    for (size_t i = 0; i < values.size(); ++i)
      QCOMPARE(values[i].getValue(Model::HydroProperty::Kx), double(i + 1));
  }

private slots:
  void forwardHomogeneousExportsOneRowPerMaterial() {
    auto& pm = Module::ProjectManager::instance();
    setUpHomogeneousProject(pm);
    if (QTest::currentTestFailed()) return;

    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    const auto rows = pm.materialData().simulationMaterialRows(
        mesh, /*isForward*/ true, [](vtkIdType) { return false; }, valuesForCell);
    // One row per defined material (the default one and "homogeneous"); every cell shares the second.
    QCOMPARE(rows.rows.size(), size_t(2));
    QVERIFY(rows.cellRowNumbers == (std::vector<vtkIdType>{2, 2, 2}));
    QVERIFY(rows.values.empty());
  }

  void forwardRandomFieldExportsOneRowPerCell() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
    int id = 0;
    addRandomKxMaterial(pm, id);
    if (QTest::currentTestFailed()) return;
    assignAllCellsTo(pm, id);
    if (QTest::currentTestFailed()) return;

    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    const auto rows = pm.materialData().simulationMaterialRows(
        mesh, true, [](vtkIdType) { return false; }, valuesForCell);
    QCOMPARE(rows.rows.size(), size_t(3));
    QVERIFY(rows.cellRowNumbers == (std::vector<vtkIdType>{1, 2, 3}));
    verifyValuesInCellOrder(rows.values);
  }

  void forwardCellOverrideExportsOneRowPerCell() {
    auto& pm = Module::ProjectManager::instance();
    setUpHomogeneousProject(pm);
    if (QTest::currentTestFailed()) return;

    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    // Only cell 1 carries an override, so the export must still go per element with values for every cell.
    const auto rows = pm.materialData().simulationMaterialRows(
        mesh, true, [](vtkIdType cell) { return cell == 1; }, valuesForCell);
    QCOMPARE(rows.rows.size(), size_t(3));
    QVERIFY(rows.cellRowNumbers == (std::vector<vtkIdType>{1, 2, 3}));
    verifyValuesInCellOrder(rows.values);
  }

  void inverseExportsOneRowPerCellWithoutValues() {
    auto& pm = Module::ProjectManager::instance();
    setUpHomogeneousProject(pm);
    if (QTest::currentTestFailed()) return;

    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    const auto rows = pm.materialData().simulationMaterialRows(
        mesh, /*isForward*/ false, [](vtkIdType) { return false; }, [](vtkIdType) { return Model::HydroPropertySet{}; });
    QCOMPARE(rows.rows.size(), size_t(3));
    QVERIFY(rows.cellRowNumbers == (std::vector<vtkIdType>{1, 2, 3}));
    QVERIFY(rows.values.empty());
  }

  void missingCallbackIsRefusedInEveryBuild() {
    auto& pm = Module::ProjectManager::instance();
    setUpHomogeneousProject(pm);
    if (QTest::currentTestFailed()) return;

    // A homogeneous forward run never calls cellValues, so only an up-front check catches the missing one.
    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, pm.materialData().simulationMaterialRows(
                                                        mesh, true, [](vtkIdType) { return false; }, {}));
  }
};

QTEST_GUILESS_MAIN(TstSimulationMaterialRows)
#include "tst_simulation_material_rows.moc"
