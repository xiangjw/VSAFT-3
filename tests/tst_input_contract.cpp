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
  void inverseControlsReachSolverFiles() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    auto settings = pm.modelSettings();
    settings.setModelType(ModelSettings::ModelType::Inverse);
    settings.setSimulationType(ModelSettings::SimulationType::TransientFlow);
    ModelSettings::InverseControl control{42, 0.125, 0.25, 3.0, 4.0, 5.0, false, true};
    settings.setInverseControl(control);
    pm.updateModelSettings(settings);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto path = dir.filePath("inverse.vsp");
    QVERIFY(Module::saveProjectFile(path, {}).ok());
    pm.newProject();
    QVERIFY(Module::loadProjectFile(path).ok());
    QVERIFY(pm.modelSettings().inverseControl() == control);

    std::string error;
    for (const bool invertK : {false, true}) {
      for (const bool invertSs : {false, true}) {
        settings = pm.modelSettings();
        control.invertConductivity = invertK;
        control.invertStorage = invertSs;
        settings.setInverseControl(control);
        QVERIFY2(settings.exportInverseFiles(dir.path().toStdString(), error), error.c_str());
        QFile sle(dir.filePath("sle.con"));
        QVERIFY(sle.open(QIODevice::ReadOnly | QIODevice::Text));
        QCOMPARE(sle.readAll(), QByteArray("0\n0\n0\n0\n2\n1\n0\n42\n0.125\n0.25\n1\n1\n3\n4\n5\n"));
        QFile prior(dir.filePath("prior.con"));
        QVERIFY(prior.open(QIODevice::ReadOnly | QIODevice::Text));
        const auto lines = prior.readAll().split('\n');
        QCOMPARE(lines.value(2), QByteArray::number(invertK) + ' ' + QByteArray::number(invertK)
                                 + " 0 " + QByteArray::number(invertSs));
        QCOMPARE(lines.value(3), QByteArray("0 0 0 0"));
        QCOMPARE(lines.value(4), QByteArray("0 0 0 0"));
        QCOMPARE(lines.value(8), QByteArray("1 1 50 ") + QByteArray::number(invertSs) + " 6");
      }
    }
  }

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
    QVERIFY(pm.modelSettings().inverseControl() == ModelSettings::InverseControl{});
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
    if (inverse) {
      auto control = settings.inverseControl();
      control.maxIterations = 42;
      control.invertConductivity = !settings.isTransient();
      control.invertStorage = true;
      settings.setInverseControl(control);
    }
    pm.updateModelSettings(settings);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::string error;
    QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
    if (inverse) {
      QFile prior(dir.filePath("prior.con"));
      QVERIFY(prior.open(QIODevice::ReadOnly | QIODevice::Text));
      QCOMPARE(prior.readAll().split('\n').value(2),
               settings.isTransient() ? QByteArray("0 0 0 1") : QByteArray("1 1 0 0"));
    }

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
