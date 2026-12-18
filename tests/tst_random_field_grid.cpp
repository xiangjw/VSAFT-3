#include <QtTest/QtTest>
#include "MaterialData.h"

using Model::MaterialData;

// The base-grid inputs a random field needs come from one rule: dimensions plus the first spacing of each axis.
class TstRandomFieldGrid : public QObject {
  Q_OBJECT

private slots:
  void takesDimensionsAndFirstSpacingOfEachAxis() {
    const auto f = MaterialData::fieldGridFor(2, 3, 4, {1.0, 1.5}, {2.0, 2.0, 2.0}, {3.0, 3.0, 3.0, 3.0});
    QCOMPARE(f.nx, 2);
    QCOMPARE(f.ny, 3);
    QCOMPARE(f.nz, 4);
    QCOMPARE(f.dx, 1.0);
    QCOMPARE(f.dy, 2.0);
    QCOMPARE(f.dz, 3.0);
  }

  void emptySpacingGivesZeroSpacingAndKeepsDimensions() {
    const auto f = MaterialData::fieldGridFor(2, 3, 4, {}, {2.0}, {3.0});
    QCOMPARE(f.nx, 2);
    QCOMPARE(f.ny, 3);
    QCOMPARE(f.nz, 4);
    QCOMPARE(f.dx, 0.0);
    QCOMPARE(f.dy, 0.0);
    QCOMPARE(f.dz, 0.0);
  }

  // A grid with no spacing (or no cells) cannot carry a random field: generation must refuse, not cache garbage.
  void generationRefusesAGridWithoutSpacingOrCells() {
    MaterialData data;
    Model::MaterialDefinition material(0, "random");
    const int id = data.addMaterial(material);
    material.setHomogeneous(false);
    material.setProperty(Model::HydroProperty::Kx,
                         Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                                            Model::HydroProperty::Kx));
    QVERIFY(data.updateMaterial(id, material));
    QVERIFY(!data.generateRandomFieldForSingleProperty(id, Model::HydroProperty::Kx, 4, 1, 1, 1.0, 0.0, 1.0));
    QVERIFY(!data.generateRandomFieldForSingleProperty(id, Model::HydroProperty::Kx, 0, 1, 1, 1.0, 1.0, 1.0));
    QVERIFY(data.cachedRandomFields().empty());
    QVERIFY(data.generateRandomFieldForSingleProperty(id, Model::HydroProperty::Kx, 4, 1, 1, 1.0, 1.0, 1.0));
  }

  // One call generates a field for every property that needs one and none for the rest.
  void regenerateAllGeneratesOnlyWhatNeedsAField() {
    MaterialData data;
    const auto random = Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                                           Model::HydroProperty::Kx);
    Model::MaterialDefinition fieldMaterial(0, "field");
    const int fieldId = data.addMaterial(fieldMaterial);
    fieldMaterial.setHomogeneous(false);
    fieldMaterial.setProperty(Model::HydroProperty::Kx, random);
    QVERIFY(data.updateMaterial(fieldId, fieldMaterial));

    Model::MaterialDefinition homogeneous(0, "homogeneous");  // random property, but homogeneous: no field
    homogeneous.setProperty(Model::HydroProperty::Kx, random);
    data.addMaterial(homogeneous);

    const auto grid = MaterialData::fieldGridFor(4, 1, 1, {1.0}, {1.0}, {1.0});
    const auto count = data.regenerateAllRandomFields(grid);
    QVERIFY(count.has_value());
    QCOMPARE(*count, 1);
    QCOMPARE(data.cachedRandomFields().size(), size_t(1));
  }

  void regenerateAllAcceptsAnyGridWhenNoFieldIsNeeded() {
    MaterialData data;
    data.addMaterial(Model::MaterialDefinition(0, "homogeneous"));
    const auto count = data.regenerateAllRandomFields(MaterialData::fieldGridFor(4, 1, 1, {}, {}, {}));
    QVERIFY(count.has_value());
    QCOMPARE(*count, 0);
  }

  void regenerateAllReportsFailureOnAGridWithoutSpacing() {
    MaterialData data;
    Model::MaterialDefinition material(0, "field");
    const int id = data.addMaterial(material);
    material.setHomogeneous(false);
    material.setProperty(Model::HydroProperty::Kx,
                         Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                                            Model::HydroProperty::Kx));
    QVERIFY(data.updateMaterial(id, material));
    QVERIFY(!data.regenerateAllRandomFields(MaterialData::fieldGridFor(4, 1, 1, {}, {1.0}, {1.0})).has_value());
    QVERIFY(data.cachedRandomFields().empty());

    // A failed regeneration keeps the fields from the last good one.
    QVERIFY(data.regenerateAllRandomFields(MaterialData::fieldGridFor(4, 1, 1, {1.0}, {1.0}, {1.0})).has_value());
    const auto before = data.cachedRandomFields();
    QVERIFY(!data.regenerateAllRandomFields(MaterialData::fieldGridFor(4, 1, 1, {}, {1.0}, {1.0})).has_value());
    const auto after = data.cachedRandomFields();
    QCOMPARE(after.size(), before.size());
    QCOMPARE(after.front().values, before.front().values);
  }

  // An update to a grid that exists but has no spacing still succeeds and drops the stale field for the changed property.
  void updateWithAGridWithoutSpacingSucceedsAndClearsTheStaleField() {
    MaterialData data;
    Model::MaterialDefinition material(0, "field");
    const int id = data.addMaterial(material);
    material.setHomogeneous(false);
    material.setProperty(Model::HydroProperty::Kx,
                         Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                                            Model::HydroProperty::Kx));
    QVERIFY(data.updateMaterial(id, material, MaterialData::FieldGrid{4, 1, 1, 1.0, 1.0, 1.0}));
    QCOMPARE(data.cachedRandomFields().size(), size_t(1));

    material.setProperty(Model::HydroProperty::Kx,
                         Model::RandomValue(2e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                                            Model::HydroProperty::Kx));
    QVERIFY(data.updateMaterial(id, material, MaterialData::FieldGrid{4, 1, 1, 1.0, 1.0, 0.0}));
    QVERIFY(data.cachedRandomFields().empty());
  }

  // Without a grid there is nothing to regenerate on, so an update leaves the existing fields as they are.
  void updateWithoutAGridLeavesTheExistingFieldAlone() {
    MaterialData data;
    Model::MaterialDefinition material(0, "field");
    const int id = data.addMaterial(material);
    material.setHomogeneous(false);
    material.setProperty(Model::HydroProperty::Kx,
                         Model::RandomValue(1e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                                            Model::HydroProperty::Kx));
    QVERIFY(data.updateMaterial(id, material, MaterialData::FieldGrid{4, 1, 1, 1.0, 1.0, 1.0}));
    const auto before = data.cachedRandomFields();
    QCOMPARE(before.size(), size_t(1));

    material.setProperty(Model::HydroProperty::Kx,
                         Model::RandomValue(2e-3, 0.5, 12345, Model::CovarianceType::Exponential, 1.0, 1.0, 1.0,
                                            Model::HydroProperty::Kx));
    QVERIFY(data.updateMaterial(id, material));
    const auto after = data.cachedRandomFields();
    QCOMPARE(after.size(), before.size());
    QCOMPARE(after.front().values, before.front().values);
  }
};

QTEST_APPLESS_MAIN(TstRandomFieldGrid)
#include "tst_random_field_grid.moc"
