#include <QtTest/QtTest>
#include "ProjectManager.h"
#include "SimulationEligibility.h"

class TstSimulationEligibility : public QObject {
  Q_OBJECT

  static void setInverse(Module::ProjectManager& pm, bool inverse) {
    auto settings = pm.modelSettings();
    settings.setModelType(inverse ? Model::ModelSettings::ModelType::Inverse
                                  : Model::ModelSettings::ModelType::Forward);
    pm.updateModelSettings(settings);
  }
  static int addMonitor(Module::ProjectManager& pm, int stressId, const char* name, double x) {
    Model::WellDefinition well;
    well.setName(name);
    well.setX(x);
    const int id = pm.addWell(well);
    Model::WellStressAssignment a;
    a.setActive(true);
    a.setMonitoring(true);
    pm.assignWellToStress(stressId, id, a);
    return id;
  }

private slots:
  void emptyGridMeshBlocks() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
    QVERIFY(pm.assignMaterialToCells({0, 1, 2}, 0)); // 0 unassigns
    const auto result = Module::assessSimulationInput(pm);
    QVERIFY2(!result.canRun(), "expected blocking");
    QCOMPARE(result.blocking.size(), 1);
    QVERIFY(result.blocking[0].contains("no Cells"));
    QVERIFY(result.advisory.isEmpty());
    std::string error;
    QTemporaryDir dir;
    QVERIFY(!pm.exportSimulationFiles(dir.path().toStdString(), error));
    QVERIFY(QString::fromStdString(error).contains("no Cells"));
  }
  void advisoryWarningsDoNotBlock() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
    QVERIFY(pm.assignMaterialToCells({0, 1, 2}, 1));
    const auto result = Module::assessSimulationInput(pm);
    QVERIFY2(result.canRun(), qPrintable(result.all().join("; ")));
    QVERIFY(!result.advisory.isEmpty());
    QVERIFY(result.advisory.back().contains("boundary-condition Nodes"));
  }
  void inverseWellNodeCollisionBlocksAndNamesWells() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
    QVERIFY(pm.assignMaterialToCells({0, 1, 2}, 1));
    const int stress = pm.stressData().getCurrentStressId();
    addMonitor(pm, stress, "WellA", 1.0);
    addMonitor(pm, stress, "WellB", 1.1);

    setInverse(pm, false);
    QVERIFY2(Module::assessSimulationInput(pm).canRun(), qPrintable(Module::assessSimulationInput(pm).all().join("; ")));

    setInverse(pm, true);
    const auto result = Module::assessSimulationInput(pm);
    QVERIFY2(!result.canRun(), "expected blocking");
    QCOMPARE(result.blocking.size(), 1);
    QVERIFY(result.blocking[0].contains("WellA"));
    QVERIFY(result.blocking[0].contains("WellB"));
    QVERIFY(result.blocking[0].contains(QString::fromStdString(pm.stressData().getStress(stress)->name)));
    QVERIFY(result.all().size() >= 2);

    std::string error;
    QTemporaryDir dir;
    QVERIFY(!pm.exportSimulationFiles(dir.path().toStdString(), error));
    QVERIFY(QString::fromStdString(error).contains("WellA"));
  }
  // The solver rejects InvObs.dat when one name maps to two nodes in a pumping event.
  void inverseDuplicateMonitoringWellNameBlocks() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));
    QVERIFY(pm.assignMaterialToCells({0, 1, 2}, 1));
    const int stress = pm.stressData().getCurrentStressId();
    addMonitor(pm, stress, "Twin", 0.0);
    addMonitor(pm, stress, "Twin", 3.0);
    setInverse(pm, true);
    const auto result = Module::assessSimulationInput(pm);
    QVERIFY2(!result.canRun(), "expected blocking");
    QCOMPARE(result.blocking.size(), 1);
    QVERIFY(result.blocking[0].contains("\"Twin\""));
  }

  void forwardOutputTimeInvalidatedByLaterEditBlocksExport() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    auto settings = pm.modelSettings();
    settings.setSimulationType(Model::ModelSettings::SimulationType::TransientFlow);
    pm.updateModelSettings(settings);
    QVERIFY(pm.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 6));
    QVERIFY(pm.addOutputTime(0.5));
    QVERIFY(pm.setOutputControl(Model::TimeStepData::OutputMode::UserSpecified, 10.0));
    QVERIFY(Module::assessSimulationInput(pm).canRun());

    QVERIFY(pm.updateTimeStepSettings(1.0, 5.0, 1.01, 100.0, 6));
    const auto result = Module::assessSimulationInput(pm);
    QVERIFY(!result.canRun());
    QVERIFY(result.blocking.join("; ").contains("Output times"));
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::string error;
    QVERIFY(!pm.exportSimulationFiles(dir.path().toStdString(), error));
    QVERIFY(QString::fromStdString(error).contains("Output times"));
    QVERIFY(QDir(dir.path()).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).isEmpty());
  }

  void baseTimeSteppingFollowsSimulationType_data() {
    QTest::addColumn<int>("simulationType");
    QTest::addColumn<bool>("inverse");
    QTest::addColumn<double>("totalTime");
    QTest::addColumn<int>("reductionFactor");
    QTest::addColumn<QString>("reason");
    using T = Model::ModelSettings::SimulationType;
    QTest::newRow("forward transient flow") << int(T::TransientFlow) << false << 100.0 << 1
                                             << QString("Reduction factor");
    QTest::newRow("inverse transient flow") << int(T::TransientFlow) << true << 0.5 << 6
                                             << QString("Initial time step");
    QTest::newRow("steady flow with transport") << int(T::SteadyFlowTransientTransport) << false << 0.5 << 6
                                                 << QString("Initial time step");
    QTest::newRow("transient flow with transport") << int(T::TransientFlowTransientTransport) << false << 100.0 << 1
                                                   << QString("Reduction factor");
    QTest::newRow("steady flow without transport") << int(T::SteadyStateFlow) << false << 0.5 << 1 << QString();
  }

  void baseTimeSteppingFollowsSimulationType() {
    QFETCH(int, simulationType);
    QFETCH(bool, inverse);
    QFETCH(double, totalTime);
    QFETCH(int, reductionFactor);
    QFETCH(QString, reason);
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    QVERIFY(pm.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    auto settings = pm.modelSettings();
    settings.setSimulationType(static_cast<Model::ModelSettings::SimulationType>(simulationType));
    pm.updateModelSettings(settings);
    setInverse(pm, inverse);
    // Edits now refuse invalid time steps, so set them directly: eligibility still guards loaded or imported projects.
    auto& steps = pm.timeStepData();
    steps.setInitialTimeStep(1.0);
    steps.setMaximumTimeStep(5.0);
    steps.setTimeStepMultiplier(1.01);
    steps.setTotalSimulationTime(totalTime);
    steps.setReductionFactor(reductionFactor);
    const auto result = Module::assessSimulationInput(pm);
    QCOMPARE(result.canRun(), reason.isEmpty());
    if (!reason.isEmpty()) QVERIFY(result.blocking.join("; ").contains(reason));
  }

  void runAndSaveStepsFollowThePolicy() {
    using Module::EligibilityStep;
    Module::SimulationEligibility clean, advisory, blocked;
    advisory.advisory << "w";
    blocked.blocking << "b";
    blocked.advisory << "w";
    QCOMPARE(Module::runStep(clean), EligibilityStep::Proceed);
    QCOMPARE(Module::runStep(advisory), EligibilityStep::Confirm);
    QCOMPARE(Module::runStep(blocked), EligibilityStep::Stop);
    QCOMPARE(Module::saveStep(clean), EligibilityStep::Proceed);
    QCOMPARE(Module::saveStep(advisory), EligibilityStep::Confirm);
    QCOMPARE(Module::saveStep(blocked), EligibilityStep::Confirm); // a draft may be blocked
  }
};

QTEST_GUILESS_MAIN(TstSimulationEligibility)
#include "tst_simulation_eligibility.moc"
