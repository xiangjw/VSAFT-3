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
};

QTEST_APPLESS_MAIN(TstRandomFieldGrid)
#include "tst_random_field_grid.moc"
