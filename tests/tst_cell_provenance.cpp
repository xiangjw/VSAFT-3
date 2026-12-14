#include <QtTest/QtTest>
#include "CellProvenance.h"
#include <limits>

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

  static Model::ModelSettings settings(const bool inverse) {
    Model::ModelSettings s;
    s.setModelType(inverse ? Model::ModelSettings::ModelType::Inverse : Model::ModelSettings::ModelType::Forward);
    return s;
  }

  static Module::CellBase base(const Model::MaterialData& materials, const bool inverse = false) {
    const std::vector<unsigned char> none[3];
    return Module::CellBase::snapshot(materials, none, settings(inverse));
  }

private slots:
  void resetToMaterialTakesTheMaterialValueAndClearsTheMask() {
    Model::MaterialData materials;
    const int id = addMaterial(materials, 2.0, 3.0);
    const auto cell = base(materials).resetToMaterial(0, id);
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

    const auto result = base(materials).inheritMaterial(Model::HydroPropertySet{}, saved, overridden, 0, id);
    QCOMPARE(kx(result), 1.0); // override kept
    QCOMPARE(result.getValue(HydroProperty::Ky), 6.0); // inherited follows the Material
  }

  void unassignedCellKeepsItsStartValue() {
    Model::MaterialData materials;
    Model::HydroPropertySet start;
    start.setValue(HydroProperty::Kx, 9.0);
    const auto result =
        base(materials).inheritMaterial(start, Model::HydroPropertySet{}, Model::CellPropertyMask{}, 0, 0);
    QCOMPARE(kx(result), 9.0);
  }

  void unassignedCellOwnsEveryProperty() {
    Model::MaterialData materials;
    const auto mask = base(materials).overridden(Model::HydroPropertySet{}, Model::CellPropertyMask{}, 0, 0);
    QVERIFY(mask.all());
  }

  void inheritedNanIsNotAnOverride() {
    Model::MaterialData materials;
    const int id = addMaterial(materials, std::numeric_limits<double>::quiet_NaN(), 3.0);
    const auto cells = base(materials);
    const auto inherited = cells.baseProperties(0, id);
    QVERIFY(cells.overridden(inherited, Model::CellPropertyMask{}, 0, id).none());

    auto edited = inherited;
    edited.setValue(HydroProperty::Ky, 4.0);
    const auto mask = cells.overridden(edited, Model::CellPropertyMask{}, 0, id);
    QVERIFY(mask.test(static_cast<size_t>(HydroProperty::Ky)));
    QVERIFY(!mask.test(static_cast<size_t>(HydroProperty::Kx)));
  }

  void refinedCellsTakeTheirBaseCellsSample() {
    // A Material sample varies by base cell, so the sample chosen for a refined cell shows which base cell was used.
    Model::MaterialData materials;
    const int id = addMaterial(materials, 2.0, 3.0);
    const std::vector<unsigned char> refinement[3] = {{2, 1}, {1}, {1}};
    const auto refined = Module::CellBase::snapshot(materials, refinement, settings(false));
    // Cells 0 and 1 are the two halves of base cell 0; cell 2 is base cell 1. Same Material, so same value,
    // and the lookup must not run past the base grid.
    for (long cell = 0; cell < 3; ++cell) {
      QCOMPARE(kx(refined.resetToMaterial(cell, id).properties), 2.0);
    }
  }

  void inverseFlagReachesTheMaterialLookup() {
    Model::MaterialData materials;
    const int id = addMaterial(materials, 2.0, 3.0);
    const auto forward = base(materials, false).baseProperties(0, id);
    const auto inverse = base(materials, true).baseProperties(0, id);
    QCOMPARE(forward.getValue(HydroProperty::Kx), materials.getCellProperties(0, id, false).getValue(HydroProperty::Kx));
    QCOMPARE(inverse.getValue(HydroProperty::Kx), materials.getCellProperties(0, id, true).getValue(HydroProperty::Kx));
  }
};

QTEST_GUILESS_MAIN(TstCellProvenance)
#include "tst_cell_provenance.moc"
