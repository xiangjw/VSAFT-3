// The Input contract: Input files exported for every Simulation type must pass the
// solver's own check_input, reached through SLE3D's check_input_files.
#include <QtTest/QtTest>
#include "ModelSettings.h"
#include "ProjectManager.h"
#include "ProjectFile.h"

extern "C" void check_input_files(long long* flag);

using Model::ModelSettings;

class TstInputContract : public QObject {
  Q_OBJECT
private slots:
  void exportedInputPassesSolverCheck_data() {
    QTest::addColumn<int>("simulationType");
    QTest::addColumn<bool>("inverse");
    using T = ModelSettings::SimulationType;
    QTest::newRow("forward steady flow") << int(T::SteadyStateFlow) << false;
    QTest::newRow("forward transient flow") << int(T::TransientFlow) << false;
    QTest::newRow("forward steady flow, transient transport") << int(T::SteadyFlowTransientTransport) << false;
    QTest::newRow("forward transient flow, transient transport")
        << int(T::TransientFlowTransientTransport) << false;
    QTest::newRow("inverse steady flow") << int(T::SteadyStateFlow) << true;
    QTest::newRow("inverse transient flow") << int(T::TransientFlow) << true;
  }
  void exportedInputPassesSolverCheck() {
    QFETCH(int, simulationType);
    QFETCH(bool, inverse);
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(Module::loadProjectFile(QStringLiteral(VSAFT_EXAMPLES_DIR "/test1.vsp")).ok());
    // The solver rejects saturated water content above porosity + 0.1 (the GUI only warns), and the
    // example's materials break that. This test checks the file contract, not the example's data.
    for (auto material : pm.materialData().getAllMaterials()) {
      material.setProperty(Model::HydroProperty::Porosity, 0.45);
      QVERIFY(pm.updateMaterial(material.id(), material));
    }
    if (inverse) { // an inverse run needs measured data to estimate from
      Model::WellDefinition well;
      well.setName("Observation");
      well.setX(1.0);
      well.setY(1.0);
      well.setZ(1.0);
      const int wellId = pm.addWell(well);
      QVERIFY(wellId >= 0);
      Model::WellStressAssignment observation;
      observation.setActive(true);
      observation.setMonitoring(true);
      observation.setMeasuredHeads({{1.0, 10.0}});
      pm.assignWellToStress(pm.stressData().getCurrentStressId(), wellId, observation);
    }
    auto settings = pm.modelSettings();
    settings.setSimulationType(static_cast<ModelSettings::SimulationType>(simulationType));
    settings.setModelType(inverse ? ModelSettings::ModelType::Inverse : ModelSettings::ModelType::Forward);
    pm.updateModelSettings(settings);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::string error;
    QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());

    const QString previous = QDir::currentPath();
    QVERIFY(QDir::setCurrent(dir.path()));
    long long flag = -1;
    check_input_files(&flag);
    QDir::setCurrent(previous);

    QFile errors(dir.filePath("O-error message.dat"));
    const QByteArray detail = errors.open(QIODevice::ReadOnly) ? errors.readAll() : QByteArray();
    dir.setAutoRemove(flag == 0); // keep a failing export for inspection
    QVERIFY2(flag == 0, (dir.path().toStdString() + "\n" + detail.toStdString()).c_str());
  }
};

QTEST_MAIN(TstInputContract)
#include "tst_input_contract.moc"
