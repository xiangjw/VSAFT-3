#include <QtTest/QtTest>
#include "HydroProperties.h"

class TstHydroProperties : public QObject {
  Q_OBJECT
private slots:
  void catalogueListsEveryPropertyInEnumOrder() {
    const auto all = Model::allHydroProperties();
    QCOMPARE(static_cast<int>(all.size()), Model::HYDRO_PROPERTY_COUNT);
    for (int i = 0; i < Model::HYDRO_PROPERTY_COUNT; ++i) {
      const auto property = all[i];
      QCOMPARE(static_cast<int>(property), i);
      QVERIFY(!Model::hydroPropertyToString(property).empty());
      QVERIFY(!Model::getHydroPropertyDisplayName(property).empty());
      QCOMPARE(Model::stringToHydroProperty(Model::hydroPropertyToString(property)), property);
    }
  }

  void onlyTheLastFivePropertiesAreTransport() {
    for (const auto property : Model::allHydroProperties()) {
      QCOMPARE(Model::isTransportProperty(property), static_cast<int>(property) >= 15);
    }
  }

  void namesAndDefaultsMatchTheSavedFormat() {
    QCOMPARE(Model::hydroPropertyToString(Model::HydroProperty::DistributionCoef), std::string("DistributionCoef"));
    QCOMPARE(Model::getHydroPropertyDisplayName(Model::HydroProperty::Kx), std::string("Hydraulic Conductivity X"));
    const Model::HydroPropertySet defaults;
    // Spec: the starting values MaterialDefinition::initializeDefaultProperties used before the table
    // (Kz 1e-6, BulkDensity 1650); the table replaced those literals, so they must not drift.
    QCOMPARE(defaults.getValue(Model::HydroProperty::Kz), 1e-6);
    QCOMPARE(defaults.getValue(Model::HydroProperty::BulkDensity), 1650.0);
    QVERIFY(Model::isEstimatedProperty(Model::HydroProperty::Ss));
    QVERIFY(!Model::isEstimatedProperty(Model::HydroProperty::Diffusion));
  }
};
QTEST_APPLESS_MAIN(TstHydroProperties)
#include "tst_hydro_properties.moc"
