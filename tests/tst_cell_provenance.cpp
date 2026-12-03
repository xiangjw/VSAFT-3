#include <QtTest/QtTest>
#include "CellProvenance.h"

using Model::HydroProperty;

class TstCellProvenance : public QObject {
  Q_OBJECT

  static double kx(const Model::HydroPropertySet& p) { return p.getValue(HydroProperty::Kx); }

  static int addMaterial(Model::MaterialData& materials, double kxValue, double kyValue) {
    Model::MaterialDefinition mat(0, "m");
    mat.setProperty(HydroProperty::Kx, kxValue);
    mat.setProperty(HydroProperty::Ky, kyValue);
    return materials.addMaterial(mat);
  }

private slots:
  void resetToMaterialTakesTheMaterialValueAndClearsTheMask() {
    Model::MaterialData materials;
    const int id = addMaterial(materials, 2.0, 3.0);
    const auto cell = Module::resetToMaterial(materials, 0, id, false);
    QCOMPARE(kx(cell.properties), 2.0);
    QCOMPARE(cell.properties.getValue(HydroProperty::Ky), 3.0);
    QVERIFY(cell.mask.none());
  }

  void inheritFollowsTheMaterialAndKeepsOverrides() {
    Model::MaterialData materials;
    const int id = addMaterial(materials, 5.0, 6.0);
    Model::HydroPropertySet saved;
    saved.setValue(HydroProperty::Kx, 1.0); // hand-edited
    saved.setValue(HydroProperty::Ky, 2.0); // stale inherited value
    Model::CellPropertyMask overridden;
    overridden.set(static_cast<size_t>(HydroProperty::Kx));

    const auto result = Module::inheritMaterial(Model::HydroPropertySet{}, saved, overridden, materials, 0, id, false);
    QCOMPARE(kx(result), 1.0); // override kept
    QCOMPARE(result.getValue(HydroProperty::Ky), 6.0); // inherited follows the Material
  }

  void unassignedCellKeepsItsStartValue() {
    Model::MaterialData materials;
    Model::HydroPropertySet start;
    start.setValue(HydroProperty::Kx, 9.0);
    const auto result =
        Module::inheritMaterial(start, Model::HydroPropertySet{}, Model::CellPropertyMask{}, materials, 0, 0, false);
    QCOMPARE(kx(result), 9.0);
  }
};

QTEST_GUILESS_MAIN(TstCellProvenance)
#include "tst_cell_provenance.moc"
