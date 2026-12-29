// The Input contract: Input files exported for every Simulation type must pass the
// solver's own check_input, reached through SLE3D's check_input_files.
#include <QtTest/QtTest>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <cmath>
#include <set>
#include "ModelSettings.h"
#include "OutputTimesFile.h"
#include "CellEdit.h"
#include "ProjectManager.h"
#include "ProjectFile.h"
#include "TimeStepData.h"

extern "C" void check_input_files(long long* flag);
extern "C" void slemain(const long long* processCount, const long long* rank);

using Model::ModelSettings;

class TstInputContract : public QObject {
  Q_OBJECT
private slots:
  void inverseControlLimitsAreInclusive() {
    using Control = ModelSettings::InverseControl;
    const auto valid = [](auto set) { Control c; set(c); return c.isValid(); };
    const auto& iterations = Control::kMaxIterations;
    QVERIFY(valid([&](Control& c) { c.maxIterations = iterations.min; }));
    QVERIFY(valid([&](Control& c) { c.maxIterations = iterations.max; }));
    QVERIFY(!valid([&](Control& c) { c.maxIterations = iterations.min - 1; }));
    QVERIFY(!valid([&](Control& c) { c.maxIterations = iterations.max + 1; }));
    for (const double v : {Control::kTolerance.min, Control::kTolerance.max}) {
      QVERIFY(valid([&](Control& c) { c.varianceTolerance = c.headTolerance = v; }));
    }
    for (const double v : {Control::kTolerance.min / 2, Control::kTolerance.max * 2}) {
      QVERIFY(!valid([&](Control& c) { c.varianceTolerance = v; }));
      QVERIFY(!valid([&](Control& c) { c.headTolerance = v; }));
    }
    for (const double v : {Control::kStabilizer.min, Control::kStabilizer.max}) {
      QVERIFY(valid([&](Control& c) { c.conductivityStabilizer = c.headStabilizer = c.dynamicStabilizer = v; }));
    }
    for (const double v : {Control::kStabilizer.min / 2, Control::kStabilizer.max * 2}) {
      QVERIFY(!valid([&](Control& c) { c.conductivityStabilizer = v; }));
      QVERIFY(!valid([&](Control& c) { c.headStabilizer = v; }));
      QVERIFY(!valid([&](Control& c) { c.dynamicStabilizer = v; }));
    }
  }

  void inverseControlsReachSolverFiles() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    auto settings = pm.modelSettings();
    settings.setModelType(ModelSettings::ModelType::Inverse);
    settings.setSimulationType(ModelSettings::SimulationType::TransientFlow);
    ModelSettings::InverseControl control{42, 0.125, 0.25, 3.0, 4.0, 5.0, false, true};
    settings.setInverseControl(control);
    QVERIFY(pm.updateModelSettings(settings));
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
    QTest::addColumn<std::vector<double>>("times");
    QTest::addColumn<QByteArray>("tail");
    using M = Model::TimeStepData::OutputMode;
    const std::vector<double> times{5.0, 20.0};
    QTest::newRow("final time only") << int(M::FinalTime) << 10.0 << times << QByteArray("-1\n100\n");
    QTest::newRow("every interval") << int(M::Interval) << 12.5 << times << QByteArray("12.5\n");
    QTest::newRow("user specified") << int(M::UserSpecified) << 10.0 << times << QByteArray("-2\n5\n20\n");
    QTest::newRow("empty user specified") << int(M::UserSpecified) << 10.0 << std::vector<double>{} << QByteArray("0\n");
  }
  void outputControlReachesTimeDat() {
    QFETCH(int, mode);
    QFETCH(double, interval);
    QFETCH(std::vector<double>, times);
    QFETCH(QByteArray, tail);
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.updateTimeStepSettings(0.01, 5.0, 1.01, 100.0, 6));
    for (const double time : times) QVERIFY(pm.addOutputTime(time));
    QVERIFY(pm.setOutputControl(static_cast<Model::TimeStepData::OutputMode>(mode), interval));
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto path = dir.filePath("output.vsp");
    QVERIFY(Module::saveProjectFile(path, {}).ok());
    pm.newProject();
    QVERIFY(Module::loadProjectFile(path).ok());
    QCOMPARE(int(pm.timeStepData().outputMode()), mode);
    QCOMPARE(pm.timeStepData().outputInterval(), interval);
    QCOMPARE(pm.timeStepData().outputTimes(), times);

    std::string error;
    QVERIFY2(pm.timeStepData().exportToFile(dir.filePath("time.dat").toStdString(), true, true, error), error.c_str());
    QFile time(dir.filePath("time.dat"));
    QVERIFY(time.open(QIODevice::ReadOnly | QIODevice::Text));
    QVERIFY2(time.readAll().endsWith("6\n" + tail), "time.dat tail");
  }

  // The open step is shared (openSimulationFile): a writer that cannot create its file names that file.
  void solverFileWriterNamesTheFileItCannotCreate() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::string error;
    QVERIFY(!pm.wellData().exportToFile(dir.filePath("missing/wells.dat").toStdString(), error));
    QCOMPARE(error, std::string("Cannot create wells.dat"));
    error.clear();
    QVERIFY(!pm.timeStepData().exportToFile(dir.filePath("missing/time.dat").toStdString(), true, true, error));
    QCOMPARE(error, std::string("Cannot create time.dat"));
  }

  // Regression: a wells.dat write that fails after the open is reported, not taken as success.
  void wellsFileWriteFailureIsReported() {
    struct FailingFile : QFile {
      using QFile::QFile;
      qint64 writeData(const char*, qint64) override { return -1; }
    };
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    FailingFile file(dir.filePath("wells.dat"));
    std::string error;
    QVERIFY(!Model::WellData().exportToFile(file, error));
    QVERIFY2(error.rfind("Cannot finish writing", 0) == 0, error.c_str());
  }

  // Regression: the edit-time guard must be the same rule eligibility applies at Run, so a value the solver
  // would refuse never lands in the model.
  void timeStepEditsUseTheEligibilityRule() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 6));
    QVERIFY(!pm.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 1));   // reduction factor must exceed 1
    QVERIFY(!pm.updateTimeStepSettings(200.0, 500.0, 1.01, 100.0, 6)); // initial step beyond total time
    QVERIFY(!pm.updateTimeStepSettings(std::numeric_limits<double>::quiet_NaN(), 5.0, 1.01, 100.0, 6));
    QVERIFY(!pm.updateTimeStepSettings(0.5, 5.0, 1.01, std::numeric_limits<double>::infinity(), 6));
    QCOMPARE(pm.timeStepData().reductionFactor(), 6);
    QCOMPARE(pm.timeStepData().initialTimeStep(), 0.5);
    QCOMPARE(pm.timeStepData().totalSimulationTime(), 100.0);
    std::string message;
    QVERIFY(!pm.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 1, &message));
    QCOMPARE(message, std::string("Reduction factor must be greater than 1"));
    QVERIFY(pm.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 2, &message));
    QVERIFY(message.empty());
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
    std::string addMessage;
    QVERIFY(!pm.addOutputTime(0.25, &addMessage));
    QCOMPARE(addMessage, std::string("Output times must be between the initial time step and the total simulation time"));
    QVERIFY(pm.addOutputTime(0.75, &addMessage));
    QVERIFY(addMessage.empty());
    using M = Model::TimeStepData::OutputMode;
    QVERIFY(!pm.setOutputControl(M::Interval, 0.0));
    QVERIFY(!pm.setOutputControl(M::Interval, 101.0));
    QVERIFY(pm.setOutputControl(M::Interval, 100.0));
    std::string message;
    QVERIFY(!pm.setOutputControl(M::Interval, 0.0, &message));
    QCOMPARE(message, std::string("Output interval must be positive and no more than the total simulation time"));
    QVERIFY(pm.setOutputControl(M::Interval, 50.0, &message));
    QVERIFY(message.empty());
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
    std::string message;
    QVERIFY(!pm.replaceOutputTimes({1.0, 100.5, 0.25}, &message));
    QCOMPARE(message, std::string("Output time 100.5 is outside [0.5, 100]."));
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

  void finalTimeOnlyWritesOneResultPerStress_data() {
    QTest::addColumn<double>("initialStep");
    QTest::addColumn<double>("finalTime");
    QTest::addColumn<int>("stressCount");
    QTest::newRow("transient flow") << 0.5 << 2.5 << 1;
    QTest::newRow("time just beyond step end") << 1.0 << 1.0005 << 1;
    QTest::newRow("one step") << 1.0 << 1.0 << 1;
    QTest::newRow("shortened last step") << 1.0 << 2.5 << 1;
    QTest::newRow("two stresses") << 0.5 << 2.5 << 2;
  }

  void finalTimeOnlyWritesOneResultPerStress() {
    QFETCH(double, initialStep);
    QFETCH(double, finalTime);
    QFETCH(int, stressCount);
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
    auto settings = pm.modelSettings();
    settings.setSimulationType(ModelSettings::SimulationType::TransientFlow);
    QVERIFY(pm.updateModelSettings(settings));
    Model::BoundaryCondition headBoundary("Head", Model::BCType::Head);
    headBoundary.getFlowBC().setConstantValue(100.0);
    const int bc = pm.bcData().addBC(headBoundary);
    QCOMPARE(pm.assignBCToNodes(bc, {6, 7, 8, 15, 16, 17, 24, 25, 26}), Module::BCEditResult::Changed);
    Model::BoundaryCondition lowerHead("Lower head", Model::BCType::Head);
    lowerHead.getFlowBC().setConstantValue(99.0);
    const int lowerBc = pm.bcData().addBC(lowerHead);
    QCOMPARE(pm.assignBCToNodes(lowerBc, {0, 1, 2, 9, 10, 11, 18, 19, 20}), Module::BCEditResult::Changed);
    using Property = Model::HydroProperty;
    for (auto material : pm.materialData().getAllMaterials()) {
      for (const auto conductivity : {Property::Kx, Property::Ky, Property::Kz})
        material.setProperty(conductivity, 1.0);
      material.setProperty(Property::Ss, 0.001);
      material.setProperty(Property::BetaX, 0.0);
      material.setProperty(Property::BetaM, 0.0);
      material.setProperty(Property::SaturatedContent, 0.39);
      material.setProperty(Property::ResidualContent, 0.15);
      QVERIFY(pm.updateMaterial(material.id(), material));
    }
    QVERIFY(pm.updateTimeStepSettings(initialStep, 1.0, 1.0, finalTime, 6));
    QVERIFY(pm.setOutputControl(Model::TimeStepData::OutputMode::FinalTime, 1.0));

    Model::WellDefinition well;
    well.setName("Observation");
    well.setX(1.0);
    well.setY(1.0);
    well.setZ(1.0);
    const int wellId = pm.addWell(well);
    QVERIFY(wellId >= 0);
    Model::WellStressAssignment watch;
    watch.setActive(true);
    watch.setMonitoring(true);
    const int stressId = pm.stressData().getCurrentStressId();
    pm.assignWellToStress(stressId, wellId, watch);
    well.setName("Pumping");
    well.setX(0.0);
    const int pumpId = pm.addWell(well);
    QVERIFY(pumpId >= 0);
    Model::WellStressAssignment pump;
    pump.setActive(true);
    pump.setPumpingRates({{0.0, -0.001}, {1.0, -0.002}});
    pm.assignWellToStress(stressId, pumpId, pump);
    const auto stress = pm.stressData().getAllStresses().front();
    for (int i = 1; i < stressCount; ++i) {
      auto next = stress;
      next.name = "Second stress";
      QVERIFY(pm.addStress(next) >= 0);
    }

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::string error;
    QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
    // SLE3D uses process-wide state and leaves a log file open until exit.
    QProcess solver;
    solver.setWorkingDirectory(dir.path());
    solver.setProcessChannelMode(QProcess::MergedChannels);
    solver.start(QCoreApplication::applicationFilePath(), {QStringLiteral("--run-sle3d")});
    QVERIFY2(solver.waitForFinished(), qPrintable(solver.errorString()));
    const auto log = solver.readAll();
    QVERIFY2(solver.exitStatus() == QProcess::NormalExit && solver.exitCode() == 0, log.constData());

    const QRegularExpression zone(R"(solutiontime=\s*(\S+))", QRegularExpression::CaseInsensitiveOption);
    for (int i = 1; i <= stressCount; ++i) {
      QFile plot(dir.filePath(QString("O-Plot-Stress%1.dat").arg(i)));
      QVERIFY2(plot.open(QIODevice::ReadOnly | QIODevice::Text), log.constData());
      auto snapshots = zone.globalMatch(QString::fromLatin1(plot.readAll()));
      QVERIFY(snapshots.hasNext());
      QCOMPARE(snapshots.next().captured(1).toDouble(), finalTime);
      QVERIFY(!snapshots.hasNext());

      QFile observations(dir.filePath(QString("O-FwdObs-Stress%1.dat").arg(i)));
      QVERIFY(observations.open(QIODevice::ReadOnly | QIODevice::Text));
      const auto rows = observations.readAll().trimmed().split('\n');
      QCOMPARE(rows.size(), 4); // title, variables, well zone, result
      const auto values = rows.last().simplified().split(' ');
      QCOMPARE(values.first().toDouble(), finalTime);
      bool numeric = false;
      const double head = values.value(2).toDouble(&numeric);
      QVERIFY(numeric && std::isfinite(head));
    }
  }

  // A forward run reads only material.dat, so a heterogeneous material must reach it as per-element values.
  void forwardExportCarriesRandomFieldPerElement() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
    auto settings = pm.modelSettings();
    settings.setSimulationType(ModelSettings::SimulationType::SteadyStateFlow);
    QVERIFY(pm.updateModelSettings(settings));
    Model::BoundaryCondition headBoundary("Head", Model::BCType::Head);
    headBoundary.getFlowBC().setConstantValue(100.0);
    const int bc = pm.bcData().addBC(headBoundary);
    QCOMPARE(pm.assignBCToNodes(bc, {6, 7, 8, 15, 16, 17, 24, 25, 26}), Module::BCEditResult::Changed);
    Model::BoundaryCondition lowerHead("Lower head", Model::BCType::Head);
    lowerHead.getFlowBC().setConstantValue(99.0);
    const int lowerBc = pm.bcData().addBC(lowerHead);
    QCOMPARE(pm.assignBCToNodes(lowerBc, {0, 1, 2, 9, 10, 11, 18, 19, 20}), Module::BCEditResult::Changed);
    using Property = Model::HydroProperty;
    for (auto material : pm.materialData().getAllMaterials()) {
      for (const auto conductivity : {Property::Ky, Property::Kz})
        material.setProperty(conductivity, 1.0);
      material.setProperty(Property::Ss, 0.001);
      material.setProperty(Property::BetaX, 0.0);
      material.setProperty(Property::BetaM, 0.0);
      material.setProperty(Property::SaturatedContent, 0.39);
      material.setProperty(Property::ResidualContent, 0.15);
      material.setHomogeneous(false);
      material.setProperty(Property::Kx, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential,
                                                            1.0, 1.0, 1.0, Property::Kx));
      QVERIFY(pm.updateMaterial(material.id(), material));
    }
    Model::WellDefinition well;
    well.setName("Observation");
    well.setX(1.0);
    well.setY(1.0);
    well.setZ(1.0);
    const int wellId = pm.addWell(well);
    QVERIFY(wellId >= 0);
    Model::WellStressAssignment watch;
    watch.setActive(true);
    watch.setMonitoring(true);
    pm.assignWellToStress(pm.stressData().getCurrentStressId(), wellId, watch);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::string error;
    QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
    QFile file(dir.filePath("material.dat"));
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const auto lines = QString::fromLatin1(file.readAll()).split('\n', Qt::SkipEmptyParts);
    const int rows = lines.first().trimmed().toInt();
    QCOMPARE(rows, 8); // one row per element
    std::set<double> kx;
    for (int i = 1; i <= rows; ++i)
      kx.insert(lines.at(i).simplified().split(' ').first().toDouble());
    QVERIFY2(kx.size() > 1, "Every element was exported with the same Kx");
  }

  // A random material no cell uses must not turn the export into one row per element.
  void unusedRandomMaterialKeepsOneRowPerMaterial() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
    auto settings = pm.modelSettings();
    settings.setSimulationType(ModelSettings::SimulationType::SteadyStateFlow);
    QVERIFY(pm.updateModelSettings(settings));
    Model::BoundaryCondition headBoundary("Head", Model::BCType::Head);
    headBoundary.getFlowBC().setConstantValue(100.0);
    const int bc = pm.bcData().addBC(headBoundary);
    QCOMPARE(pm.assignBCToNodes(bc, {6, 7, 8, 15, 16, 17, 24, 25, 26}), Module::BCEditResult::Changed);
    Model::BoundaryCondition lowerHead("Lower head", Model::BCType::Head);
    lowerHead.getFlowBC().setConstantValue(99.0);
    const int lowerBc = pm.bcData().addBC(lowerHead);
    QCOMPARE(pm.assignBCToNodes(lowerBc, {0, 1, 2, 9, 10, 11, 18, 19, 20}), Module::BCEditResult::Changed);
    using Property = Model::HydroProperty;
    for (auto material : pm.materialData().getAllMaterials()) {
      for (const auto conductivity : {Property::Kx, Property::Ky, Property::Kz})
        material.setProperty(conductivity, 1.0);
      material.setProperty(Property::Ss, 0.001);
      material.setProperty(Property::BetaX, 0.0);
      material.setProperty(Property::BetaM, 0.0);
      material.setProperty(Property::SaturatedContent, 0.39);
      material.setProperty(Property::ResidualContent, 0.15);
      QVERIFY(pm.updateMaterial(material.id(), material));
    }
    Model::MaterialDefinition unused(0, "unused random");
    const int unusedId = pm.addMaterial(unused);
    unused.setHomogeneous(false);
    unused.setProperty(Property::Kx, Model::RandomValue(1.0, 0.5, 12345, Model::CovarianceType::Exponential,
                                                        1.0, 1.0, 1.0, Property::Kx));
    QVERIFY(pm.updateMaterial(unusedId, unused));
    Model::WellDefinition well;
    well.setName("Observation");
    well.setX(1.0);
    well.setY(1.0);
    well.setZ(1.0);
    const int wellId = pm.addWell(well);
    QVERIFY(wellId >= 0);
    Model::WellStressAssignment watch;
    watch.setActive(true);
    watch.setMonitoring(true);
    pm.assignWellToStress(pm.stressData().getCurrentStressId(), wellId, watch);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::string error;
    QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
    QFile file(dir.filePath("material.dat"));
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    // Forward keeps a row per defined material (here 2), not one per element (8).
    QCOMPARE(QString::fromLatin1(file.readLine()).trimmed().toInt(), 2);
  }

  // A per-cell override on a homogeneous material must reach a forward run's material.dat.
  void forwardExportCarriesCellOverrideWithoutRandomField() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
    auto settings = pm.modelSettings();
    settings.setSimulationType(ModelSettings::SimulationType::SteadyStateFlow);
    QVERIFY(pm.updateModelSettings(settings));
    Model::BoundaryCondition headBoundary("Head", Model::BCType::Head);
    headBoundary.getFlowBC().setConstantValue(100.0);
    const int bc = pm.bcData().addBC(headBoundary);
    QCOMPARE(pm.assignBCToNodes(bc, {6, 7, 8, 15, 16, 17, 24, 25, 26}), Module::BCEditResult::Changed);
    Model::BoundaryCondition lowerHead("Lower head", Model::BCType::Head);
    lowerHead.getFlowBC().setConstantValue(99.0);
    const int lowerBc = pm.bcData().addBC(lowerHead);
    QCOMPARE(pm.assignBCToNodes(lowerBc, {0, 1, 2, 9, 10, 11, 18, 19, 20}), Module::BCEditResult::Changed);
    using Property = Model::HydroProperty;
    for (auto material : pm.materialData().getAllMaterials()) {
      for (const auto conductivity : {Property::Kx, Property::Ky, Property::Kz})
        material.setProperty(conductivity, 1.0);
      material.setProperty(Property::Ss, 0.001);
      material.setProperty(Property::BetaX, 0.0);
      material.setProperty(Property::BetaM, 0.0);
      material.setProperty(Property::SaturatedContent, 0.39);
      material.setProperty(Property::ResidualContent, 0.15);
      QVERIFY(pm.updateMaterial(material.id(), material));
    }
    CellEdit::setProperty(pm, 3, Property::Kx, 5.0);
    Model::WellDefinition well;
    well.setName("Observation");
    well.setX(1.0);
    well.setY(1.0);
    well.setZ(1.0);
    const int wellId = pm.addWell(well);
    QVERIFY(wellId >= 0);
    Model::WellStressAssignment watch;
    watch.setActive(true);
    watch.setMonitoring(true);
    pm.assignWellToStress(pm.stressData().getCurrentStressId(), wellId, watch);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::string error;
    QVERIFY2(pm.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
    QFile file(dir.filePath("material.dat"));
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const auto lines = QString::fromLatin1(file.readAll()).split('\n', Qt::SkipEmptyParts);
    const int rows = lines.first().trimmed().toInt();
    std::set<double> kx;
    for (int i = 1; i <= rows; ++i)
      kx.insert(lines.at(i).simplified().split(' ').first().toDouble());
    QVERIFY2(kx.contains(5.0), "The cell override for Kx never reached material.dat");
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
    QVERIFY(pm.updateModelSettings(settings));
    if (settings.hasTransport()) { // transport BCs set boundary.dat's kodec and bc.dat's concentration columns
      Model::BoundaryCondition concentration("Conc", Model::BCType::HeadConc);
      concentration.getFlowBC().setConstantValue(10.0);
      concentration.getTransportBC().setConstantValue(2.0);
      Model::BoundaryCondition concentrationFlux("ConcFlux", Model::BCType::ConcFlux);
      concentrationFlux.getTransportBC().setConstantValue(1.0);
      // Two nodes without a BC, so the example's own BCs stay as they are.
      const auto& assigned = pm.stressData().getCurrentStress()->nodeBCAssignments;
      std::vector<long> free;
      for (long node = 0; free.size() < 2 && node < pm.gridData().totalRefinedNodes(); ++node)
        if (!assigned.count(node)) free.push_back(node);
      QCOMPARE(free.size(), size_t(2));
      QCOMPARE(pm.assignBCToNodes(pm.bcData().addBC(concentration), {free[0]}), Module::BCEditResult::Changed);
      QCOMPARE(pm.assignBCToNodes(pm.bcData().addBC(concentrationFlux), {free[1]}), Module::BCEditResult::Changed);
    }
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
    if (settings.hasTransport()) { // both transport BCs reached the files, not dropped as nodes outside the mesh
      const auto fields = [&dir](const char* name) { // each row without its node number
        QFile file(dir.filePath(name));
        QList<QByteArray> rows;
        if (file.open(QIODevice::ReadOnly | QIODevice::Text))
          for (const auto& line : file.readAll().split('\n').mid(1))
            rows << line.simplified().split(' ').mid(1).join(' ');
        return rows;
      };
      QCOMPARE(fields("boundary.dat").count("1 1 0 0 0"), 1); // Head/Conc.: kode 1, kodec 1
      const auto values = fields("bc.dat");
      QVERIFY(values.contains("10 0 2 0")); // Head/Conc.: head 10, concentration 2
      QVERIFY(values.contains("0 0 0 1"));  // Conc. Flux: concentration flux 1
    }
    if (!inverse && settings.usesTimeFile() && outputMode == int(Model::TimeStepData::OutputMode::FinalTime)) {
      QFile time(dir.filePath("time.dat"));
      QVERIFY(time.open(QIODevice::ReadOnly | QIODevice::Text));
      const auto lines = time.readAll().split('\n');
      QCOMPARE(lines.mid(5), (QList<QByteArray>{"-1", lines.value(3), ""}));
    }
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

  void chenSoluteTransportCaseCompletes() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QDir source(QStringLiteral(VSAFT_SOLUTE_TRANSPORT_CASE_DIR));
    QVERIFY2(source.exists(), qPrintable(source.absolutePath()));
    const auto files = source.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
    QVERIFY(!files.isEmpty());
    for (const QFileInfo& file : files)
      QVERIFY2(QFile::copy(file.absoluteFilePath(), dir.filePath(file.fileName())),
               qPrintable(file.fileName()));

    QProcess solver;
    solver.setProgram(QCoreApplication::applicationDirPath() + QStringLiteral("/RUNSLE3D.exe"));
    solver.setArguments({dir.path()});
    solver.setProcessChannelMode(QProcess::MergedChannels);
    solver.start();
    QVERIFY2(solver.waitForFinished(120000), qPrintable(solver.errorString()));
    const auto output = solver.readAll();
    QVERIFY2(solver.exitStatus() == QProcess::NormalExit && solver.exitCode() == 0, output.constData());
  }
};

int main(int argc, char* argv[]) {
  QCoreApplication app(argc, argv);
  const auto args = app.arguments();
  if (args.size() == 2 && args.at(1) == QStringLiteral("--run-sle3d")) {
    const long long processCount = 1, rank = 0;
    slemain(&processCount, &rank);
    return 0;
  }
  TstInputContract test;
  return QTest::qExec(&test, argc, argv);
}

#include "tst_input_contract.moc"
