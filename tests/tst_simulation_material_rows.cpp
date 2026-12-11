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

  static void setInverse(Module::ProjectManager& pm, bool inverse) {
    auto settings = pm.modelSettings();
    settings.setModelType(inverse ? Model::ModelSettings::ModelType::Inverse
                                  : Model::ModelSettings::ModelType::Forward);
    QVERIFY(pm.updateModelSettings(settings));
  }

private slots:
  void forwardHomogeneousExportsOneRowPerMaterial() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
    Model::MaterialDefinition material(0, "homogeneous");
    material.setHomogeneous(true);
    const int id = pm.addMaterial(material);
    assignAllCellsTo(pm, id);
    setInverse(pm, false);

    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    const auto rows = pm.materialData().simulationMaterialRows(
        mesh, /*isForward*/ true, [](vtkIdType) { return false; }, {});
    // One row for the material, shared by every cell. The project's default material also gets a row.
    QVERIFY(rows.rows.size() < 3);
    QVERIFY(rows.cellRowNumbers[0] == rows.cellRowNumbers[1] && rows.cellRowNumbers[1] == rows.cellRowNumbers[2]);
    QVERIFY(rows.values.empty());
  }

  void forwardRandomFieldExportsOneRowPerCell() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
    int id = 0;
    addRandomKxMaterial(pm, id);
    assignAllCellsTo(pm, id);
    setInverse(pm, false);

    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    const auto rows = pm.materialData().simulationMaterialRows(
        mesh, true, [](vtkIdType) { return false; }, [](vtkIdType) { return Model::HydroPropertySet{}; });
    QCOMPARE(rows.rows.size(), size_t(3));
    QVERIFY(rows.cellRowNumbers == (std::vector<vtkIdType>{1, 2, 3}));
    QCOMPARE(rows.values.size(), size_t(3));
  }

  void forwardCellOverrideExportsOneRowPerCell() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
    Model::MaterialDefinition material(0, "homogeneous");
    material.setHomogeneous(true);
    const int id = pm.addMaterial(material);
    assignAllCellsTo(pm, id);
    setInverse(pm, false);

    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    // Only cell 1 carries an override, so the export must still go per element with values for every cell.
    const auto rows = pm.materialData().simulationMaterialRows(
        mesh, true, [](vtkIdType cell) { return cell == 1; }, [](vtkIdType) { return Model::HydroPropertySet{}; });
    QCOMPARE(rows.rows.size(), size_t(3));
    QVERIFY(rows.cellRowNumbers == (std::vector<vtkIdType>{1, 2, 3}));
    QCOMPARE(rows.values.size(), size_t(3));
  }

  void inverseExportsOneRowPerCellWithoutValues() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
    Model::MaterialDefinition material(0, "homogeneous");
    material.setHomogeneous(true);
    const int id = pm.addMaterial(material);
    assignAllCellsTo(pm, id);
    setInverse(pm, true);

    const Model::SimulationMesh mesh(pm.gridData().grid(), pm.materialData());
    const auto rows = pm.materialData().simulationMaterialRows(
        mesh, /*isForward*/ false, [](vtkIdType) { return false; }, [](vtkIdType) { return Model::HydroPropertySet{}; });
    QCOMPARE(rows.rows.size(), size_t(3));
    QVERIFY(rows.cellRowNumbers == (std::vector<vtkIdType>{1, 2, 3}));
    QVERIFY(rows.values.empty());
  }
};

QTEST_APPLESS_MAIN(TstSimulationMaterialRows)
#include "tst_simulation_material_rows.moc"
