// The Input contract: Input files exported for every Simulation type must pass the
// solver's own check_input, reached through SLE3D's check_input_files.
#include <QtTest/QtTest>
#include "ModelSettings.h"
#include "OutputTimesFile.h"
#include "ProjectManager.h"
#include "ProjectFile.h"
#include "TimeStepData.h"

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

  void outputControlReachesTimeDat_data() {
    QTest::addColumn<int>("mode");
    QTest::addColumn<double>("interval");
    QTest::addColumn<QByteArray>("tail");
    using M = Model::TimeStepData::OutputMode;
    QTest::newRow("final time only") << int(M::FinalTime) << 10.0 << QByteArray("0\n");
    QTest::newRow("every interval") << int(M::Interval) << 12.5 << QByteArray("12.5\n");
    QTest::newRow("user specified") << int(M::UserSpecified) << 10.0 << QByteArray("-2\n5\n20\n");
  }
  void outputControlReachesTimeDat() {
    QFETCH(int, mode);
    QFETCH(double, interval);
    QFETCH(QByteArray, tail);
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.updateTimeStepSettings(0.01, 5.0, 1.01, 100.0, 6));
    QVERIFY(pm.addOutputTime(20.0));
    QVERIFY(pm.addOutputTime(5.0));
    QVERIFY(pm.setOutputControl(static_cast<Model::TimeStepData::OutputMode>(mode), interval));
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto path = dir.filePath("output.vsp");
    QVERIFY(Module::saveProjectFile(path, {}).ok());
    pm.newProject();
    QVERIFY(Module::loadProjectFile(path).ok());
    QCOMPARE(int(pm.timeStepData().outputMode()), mode);
    QCOMPARE(pm.timeStepData().outputInterval(), interval);
    QCOMPARE(pm.timeStepData().outputTimes(), (std::vector<double>{5.0, 20.0}));

    std::string error;
    QVERIFY2(pm.timeStepData().exportToFile(dir.filePath("time.dat").toStdString(), true, true, error), error.c_str());
    QFile time(dir.filePath("time.dat"));
    QVERIFY(time.open(QIODevice::ReadOnly | QIODevice::Text));
    QVERIFY2(time.readAll().endsWith("6\n" + tail), "time.dat tail");
  }

  void outputControlRejectsUnreachableValues() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 6));
    QVERIFY(!pm.addOutputTime(0.25));  // below dt: the solver's check_input rejects it
    QVERIFY(!pm.addOutputTime(100.5)); // beyond tmax
    QVERIFY(!pm.addOutputTime(std::numeric_limits<double>::quiet_NaN())); // compares false both ways
    QVERIFY(!pm.addOutputTime(std::numeric_limits<double>::infinity()));
    QVERIFY(pm.timeStepData().outputTimes().empty());
    QVERIFY(pm.addOutputTime(0.5));
    using M = Model::TimeStepData::OutputMode;
    QVERIFY(!pm.setOutputControl(M::Interval, 0.0));
    QVERIFY(!pm.setOutputControl(M::Interval, 101.0));
    QVERIFY(pm.setOutputControl(M::Interval, 100.0));
  }

  void outputTimesFileFormat_data() {
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("error");
    QTest::addColumn<std::vector<double>>("times");
    QTest::newRow("good") << "3\n5\n 2.5 \n5\n" << QString() << std::vector<double>{5.0, 2.5, 5.0};
    QTest::newRow("CRLF and trailing lines ignored") << "1\r\n7\r\nextra\r\n" << QString() << std::vector<double>{7.0};
    QTest::newRow("zero clears") << "0\n" << QString() << std::vector<double>{};
    QTest::newRow("blank file") << "" << "Invalid number of times." << std::vector<double>{};
    QTest::newRow("negative count") << "-1\n" << "Invalid number of times." << std::vector<double>{};
    QTest::newRow("bad count") << "two\n1\n2\n" << "Invalid number of times." << std::vector<double>{};
    QTest::newRow("missing line") << "2\n1\n" << "Missing data for item 2." << std::vector<double>{};
    QTest::newRow("blank line") << "2\n\n1\n" << "Missing data for item 1." << std::vector<double>{};
    QTest::newRow("not a number") << "2\n1\nx\n" << "Invalid float value for item 2." << std::vector<double>{};
  }
  void outputTimesFileFormat() {
    QFETCH(QString, text);
    QFETCH(QString, error);
    QFETCH(std::vector<double>, times);
    const auto parsed = Module::parseOutputTimes(text);
    QCOMPARE(parsed.error, error);
    QCOMPARE(parsed.times, times);
  }

  void replaceOutputTimesIsAllOrNothing() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 6));
    QVERIFY(pm.addOutputTime(7.0));
    double rejected = 0.0;
    QVERIFY(!pm.replaceOutputTimes({1.0, 100.5, 0.25}, &rejected));
    QCOMPARE(rejected, 100.5);
    const auto nan = Module::parseOutputTimes("1\nnan\n");
    QVERIFY(!nan.error.isEmpty() || !pm.replaceOutputTimes(nan.times)); // a "nan" line never reaches the list
    QCOMPARE(pm.timeStepData().outputTimes(), std::vector<double>{7.0});
    QVERIFY(pm.replaceOutputTimes({20.0, 0.5, 20.0}));
    QCOMPARE(pm.timeStepData().outputTimes(), (std::vector<double>{0.5, 20.0}));
    QVERIFY(pm.replaceOutputTimes({}));
    QVERIFY(pm.timeStepData().outputTimes().empty());
  }

  void projectWithoutOutputSectionKeepsItsList() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.addOutputTime(7.0));
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto path = dir.filePath("legacy.vsp");
    QVERIFY(Module::saveProjectFile(path, {}).ok());
    pm.newProject();
    QVERIFY(Module::loadProjectFile(path).ok());
    QCOMPARE(int(pm.timeStepData().outputMode()), int(Model::TimeStepData::OutputMode::UserSpecified));
  }

  void exportedInputPassesSolverCheck_data() {
    QTest::addColumn<int>("simulationType");
    QTest::addColumn<bool>("inverse");
    QTest::addColumn<int>("outputMode");
    using T = ModelSettings::SimulationType;
    using M = Model::TimeStepData::OutputMode;
    QTest::newRow("forward steady flow") << int(T::SteadyStateFlow) << false << int(M::FinalTime);
    QTest::newRow("forward transient flow") << int(T::TransientFlow) << false << int(M::FinalTime);
    QTest::newRow("forward steady flow, transient transport")
        << int(T::SteadyFlowTransientTransport) << false << int(M::FinalTime);
    QTest::newRow("forward transient flow, transient transport")
        << int(T::TransientFlowTransientTransport) << false << int(M::FinalTime);
    QTest::newRow("forward transient flow, every interval")
        << int(T::TransientFlow) << false << int(M::Interval);
    QTest::newRow("forward transient flow, user specified")
        << int(T::TransientFlow) << false << int(M::UserSpecified);
    QTest::newRow("inverse steady flow") << int(T::SteadyStateFlow) << true << int(M::FinalTime);
    QTest::newRow("inverse transient flow with stale Forward output times")
        << int(T::TransientFlow) << true << int(M::UserSpecified);
  }
  void exportedInputPassesSolverCheck() {
    QFETCH(int, simulationType);
    QFETCH(bool, inverse);
    QFETCH(int, outputMode);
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
    {
      const double dt = pm.timeStepData().initialTimeStep();
      const double tmax = pm.timeStepData().totalSimulationTime();
      pm.timeStepData().clearOutputTimes();
      QVERIFY(pm.addOutputTime(dt));
      QVERIFY(pm.addOutputTime(tmax / 2));
      QVERIFY(pm.setOutputControl(static_cast<Model::TimeStepData::OutputMode>(outputMode), tmax / 4));
      if (inverse && settings.isTransient()) {
        QVERIFY(pm.updateTimeStepSettings(dt * 2, pm.timeStepData().maximumTimeStep(),
                                          pm.timeStepData().timeStepMultiplier(), tmax,
                                          pm.timeStepData().reductionFactor()));
        QCOMPARE(pm.timeStepData().outputTimes().front(), dt);
      }
    }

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
    if (inverse && settings.isTransient()) {
      QFile time(dir.filePath("time.dat"));
      QVERIFY(time.open(QIODevice::ReadOnly | QIODevice::Text));
      QCOMPARE(time.readAll().split('\n').mid(5), (QList<QByteArray>{"0", ""}));
      QCOMPARE(int(pm.timeStepData().outputMode()), outputMode);
      QCOMPARE(pm.timeStepData().outputTimes().size(), size_t(2));
    }
  }
};

QTEST_MAIN(TstInputContract)
#include "tst_input_contract.moc"
