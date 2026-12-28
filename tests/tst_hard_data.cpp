#include "HardData.h"
#include "MaterialDefinition.h"
#include <QTemporaryFile>
#include <QtTest/QtTest>
#include <cmath>
#include <iterator>
#include <set>

class HardDataTest : public QObject {
    Q_OBJECT
private slots:
    void valueReturnsTheNamedField() {
        using P = Model::HydroProperty;
        Model::HardDataPoint p;
        p.hydraulicConductivityX = 1; p.hydraulicConductivityY = 2; p.hydraulicConductivityZ = 3;
        p.porosity = 4; p.specificStorage = 5; p.alphaX = 6; p.betaX = 7; p.alphaY = 8; p.betaY = 9;
        p.alphaZ = 10; p.betaZ = 11; p.alphaM = 12; p.betaM = 13; p.saturatedContent = 14;
        p.residualContent = 15; p.longitudinalDispersivity = 16; p.transverseDispersivity = 17;
        p.diffusionCoefficient = 18; p.bulkDensity = 19; p.distributionCoefficient = 20;
        const P order[] = {P::Kx, P::Ky, P::Kz, P::Porosity, P::Ss, P::AlphaX, P::BetaX, P::AlphaY,
                           P::BetaY, P::AlphaZ, P::BetaZ, P::AlphaM, P::BetaM, P::SaturatedContent,
                           P::ResidualContent, P::Longitudinal, P::Transverse, P::Diffusion,
                           P::BulkDensity, P::DistributionCoef};
        static_assert(std::size(order) == Model::HYDRO_PROPERTY_COUNT);
        for (size_t i = 0; i < std::size(order); ++i) QCOMPARE(p.value(order[i]).value_or(-1), double(i + 1));
    }

    void valueRejectsAnUnknownProperty() {
        Model::HardDataPoint p;
        const auto bad = static_cast<Model::HydroProperty>(Model::HYDRO_PROPERTY_COUNT);
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, p.value(bad));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, p.value(static_cast<Model::HydroProperty>(-1)));
    }

    void everyPropertyHasItsOwnField() {
        Model::HardDataPoint p;
        std::set<const void*> seen;
        for (const auto property : Model::allHydroProperties())
            QVERIFY(seen.insert(&p.value(property)).second);
        QCOMPARE(int(seen.size()), Model::HYDRO_PROPERTY_COUNT);
    }

    void catalogueEntriesAreWellFormed() {
        std::set<std::string> abbreviations;
        const Model::HydroPropertySet defaults;
        for (const auto property : Model::allHydroProperties()) {
            QVERIFY(!Model::getHydroPropertyDisplayName(property).empty());
            const auto abbreviation = Model::hydroPropertyAbbreviation(property);
            QVERIFY(!abbreviation.empty());
            QVERIFY(abbreviations.insert(abbreviation).second);

            const auto range = Model::hydroPropertyRange(property);
            QVERIFY(range.decimals >= 0);
            QVERIFY(range.minValue <= range.maxValue);
            // A spin box rounds to its decimals; a smaller minimum would silently become 0.
            if (range.minValue > 0.0) QVERIFY(range.minValue >= std::pow(10.0, -range.decimals));
            QVERIFY(defaults[property].mean >= range.minValue);
            QVERIFY(defaults[property].mean <= range.maxValue);
        }
    }

    // Saved projects load through isValid(), so it must stay as lenient as it was
    // before the property table existed: finite, non-negative, porosity <= 1.
    void outOfTableRangeValueStaysLoadable() {
        const auto range = Model::hydroPropertyRange(Model::HydroProperty::Kx);
        Model::HardDataPoint p;
        p.x = p.y = p.z = 0.0;
        p.hydraulicConductivityX = range.maxValue * 10.0;
        QVERIFY(p.isValid());
        p.hydraulicConductivityX = 0.0;
        QVERIFY(p.isValid());
    }

    void newEntryMustLieWithinTheTableRange() {
        const auto range = Model::hydroPropertyRange(Model::HydroProperty::Kx);
        Model::HardDataPoint p;
        p.x = p.y = p.z = 0.0;
        p.hydraulicConductivityX = range.maxValue * 10.0;
        QVERIFY(p.entryMessage().find("Kx") != std::string::npos);
        p.hydraulicConductivityX = range.maxValue;
        QVERIFY(p.entryMessage().empty());
        p.hydraulicConductivityX = -1.0;
        QCOMPARE(p.entryMessage(), p.validationMessage());
    }

    // NaN fails every comparison, so a plain "< min || > max" check lets it through.
    void rangeMessageRejectsNaN() {
        Model::HardDataPoint p;
        p.x = p.y = p.z = 0.0;
        p.hydraulicConductivityX = std::nan("");
        QVERIFY(!p.rangeMessage().empty());
    }

    void csvImportRejectsAValueAboveTheTableMaximum() {
        const auto range = Model::hydroPropertyRange(Model::HydroProperty::Kx);
        QTemporaryFile file;
        QVERIFY(file.open());
        file.write(QByteArray("X,Y,Z,Kx\n0,0,0,") + QByteArray::number(range.maxValue * 10.0) + "\n");
        file.close();
        Model::HardData data;
        std::string error;
        QVERIFY(!data.importFromCSV(file.fileName().toStdString(), error));
        QVERIFY(error.find("Kx") != std::string::npos);
        QVERIFY(data.isEmpty());
    }

    void newMaterialStartsFromTheTableDefaults() {
        const Model::HydroPropertySet defaults;
        const Model::MaterialDefinition material(1, "m");
        for (const auto property : Model::allHydroProperties())
            QCOMPARE(material.getPropertyValue(property), defaults[property].mean);
    }
};

QTEST_GUILESS_MAIN(HardDataTest)
#include "tst_hard_data.moc"
