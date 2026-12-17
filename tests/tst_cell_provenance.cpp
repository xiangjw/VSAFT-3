#include <QtTest/QtTest>
#include "CellProvenance.h"
#include "GridEditLifecycle.h"
#include <limits>
#include <unordered_map>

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

  static int addRandomMaterial(Model::MaterialData& materials, const bool estimated = false) {
    Model::MaterialDefinition mat(0, "random");
    mat.setHomogeneous(false);
    mat.setProperty(HydroProperty::Kx, Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0,
                                                          1.0, 1.0, HydroProperty::Kx));
    mat.setPropertyEstimation(HydroProperty::Kx, estimated);
    const int id = materials.addMaterial(mat);
    materials.regenerateAllRandomFields(Model::MaterialData::fieldGridFor(2, 1, 1, {1.0}, {1.0}, {1.0}));
    return id;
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
    // Base cells 0 and 1 hold different random values, so the sample a refined cell takes shows through.
    Model::MaterialData materials;
    const int id = addRandomMaterial(materials);
    const double sample0 = kx(materials.getCellProperties(0, id, false));
    const double sample1 = kx(materials.getCellProperties(1, id, false));
    QVERIFY(sample0 != sample1);

    // Base cell 0 is split into cells 0 and 1; base cell 1 is cell 2.
    const std::vector<unsigned char> refinement[3] = {{2, 1}, {1}, {1}};
    const auto refined = Module::CellBase::snapshot(materials, refinement, settings(false));
    QCOMPARE(kx(refined.resetToMaterial(0, id).properties), sample0);
    QCOMPARE(kx(refined.resetToMaterial(1, id).properties), sample0);
    QCOMPARE(kx(refined.resetToMaterial(2, id).properties), sample1);
  }

  void inverseFlagReachesTheMaterialLookup() {
    // An estimated property uses its mean in an inverse run and its random field in a forward run.
    Model::MaterialData materials;
    const int id = addRandomMaterial(materials, true);
    const double forward = kx(base(materials, false).baseProperties(0, id));
    const double inverse = kx(base(materials, true).baseProperties(0, id));
    QCOMPARE(inverse, 1e-3);
    QVERIFY(forward != inverse);
  }

  void captureBuildsMaterialRunsAndKeepsOnlyEditedCells() {
    Model::MaterialData materials;
    const int a = addMaterial(materials, 2.0, 3.0);
    const int b = addMaterial(materials, 4.0, 5.0);
    const auto cells = base(materials);
    const std::unordered_map<long, int> assignments{{0, a}, {1, a}, {2, b}, {4, a}, {9, b}};
    std::vector<Model::HydroPropertySet> props(5); // cell 3 has no material
    for (const auto& [id, materialId] : assignments) {
      if (id < 5) props[id] = cells.resetToMaterial(id, materialId).properties;
    }
    props[1].setValue(HydroProperty::Kx, 7.0);

    Module::GridState state;
    state.captureCells(cells, props, assignments, {});

    QCOMPARE(state.cellCount, 5);
    QCOMPARE(state.materialAssignments.size(), size_t{4});
    const auto& runs = state.materialAssignments;
    QCOMPARE(runs[0].firstCell, 0L); // merged
    QCOMPARE(runs[0].lastCell, 1L);
    QCOMPARE(runs[0].materialId, a);
    QCOMPARE(runs[1].firstCell, 2L);
    QCOMPARE(runs[1].lastCell, 2L);
    QCOMPARE(runs[1].materialId, b);
    QCOMPARE(runs[2].firstCell, 4L);
    QCOMPARE(runs[2].lastCell, 4L);
    QCOMPARE(runs[2].materialId, a);
    QCOMPARE(runs[3].firstCell, 9L); // outside the grid, kept as is
    QCOMPARE(runs[3].lastCell, 9L);
    QCOMPARE(runs[3].materialId, b);
    QCOMPARE(state.cellOverrides.size(), size_t{1});
    QCOMPARE(state.cellOverrides[0].cellId, 1);
    QVERIFY(state.cellOverrides[0].manual.test(static_cast<size_t>(HydroProperty::Kx)));
    QVERIFY(!state.cellOverrides[0].manual.test(static_cast<size_t>(HydroProperty::Ky)));
  }

  void captureKeepsAnEditedCellWithNoMaterial() {
    // A cell with no material owns every property, so any value that differs from the defaults is an override.
    Model::MaterialData materials;
    std::vector<Model::HydroPropertySet> props(2);
    props[0].setValue(HydroProperty::Kx, 7.0);

    Module::GridState state;
    state.captureCells(base(materials), props, {}, {});

    QCOMPARE(state.materialAssignments.size(), size_t{0});
    QCOMPARE(state.cellOverrides.size(), size_t{1});
    QCOMPARE(state.cellOverrides[0].cellId, 0);
    QVERIFY(state.cellOverrides[0].manual.all());
    QCOMPARE(kx(state.cellOverrides[0].values), 7.0);
  }

  void restoreRebuildsEditedCellsFromTheBase() {
    Model::MaterialData materials;
    const int a = addMaterial(materials, 2.0, 3.0);
    const auto cells = base(materials);
    Module::GridState state;
    state.cellCount = 3;
    Model::HydroPropertySet saved = cells.resetToMaterial(1, a).properties;
    saved.setValue(HydroProperty::Kx, 7.0);
    Model::CellPropertyMask manual;
    manual.set(static_cast<size_t>(HydroProperty::Kx));
    state.cellOverrides.push_back({1, manual, manual, saved});

    const std::unordered_map<long, int> assignments{{0, a}, {1, a}};
    std::vector<Model::HydroPropertySet> props(3);
    Model::CellPropertyMasks masks;
    state.restoreProperties(cells, assignments, props, masks);

    QCOMPARE(kx(props[0]), 2.0); // follows the Material
    QCOMPARE(kx(props[1]), 7.0); // override kept
    QCOMPARE(props[1].getValue(HydroProperty::Ky), 3.0); // inherited follows the Material
    QCOMPARE(kx(props[2]), kx(Model::HydroPropertySet{})); // no Material, untouched
    QCOMPARE(masks.size(), size_t{1});
    QVERIFY(masks.at(1).test(static_cast<size_t>(HydroProperty::Kx)));
  }
};

QTEST_GUILESS_MAIN(TstCellProvenance)
#include "tst_cell_provenance.moc"
