#include <QtTest/QtTest>
#include "ProjectManager.h"
#include "Stress.h"
#include "StressData.h"
#include "WellAssignmentSession.h"
#include "WellData.h"

// The Well assignment edit session: a working copy that only ProjectManager::updateStress commits.
// These pin the rules the dialog used to hold itself (save before switching, rows left out, inactive new wells).
class TstWellAssignmentSession : public QObject {
  Q_OBJECT

  using TV = Model::TimeValue;
  static const Model::WellStressAssignment::WellSeries& pumpingSeries() { return Model::WellStressAssignment::series()[0]; }
  static const Model::WellStressAssignment::WellSeries& headSeries() { return Model::WellStressAssignment::series()[2]; }

  // One stress with two wells; the first already pumps with rates 0 -> -1.
  struct Fixture {
    int stressId{-1};
    int pumpWell{-1};
    int newWell{-1};
  };
  static Fixture makeProject() {
    auto& pm = Module::ProjectManager::instance();
    pm.newProject();
    Fixture f;
    f.stressId = pm.addStress(Model::Stress());
    Model::WellDefinition a;
    a.setName("A");
    f.pumpWell = pm.addWell(a);
    Model::WellDefinition b;
    b.setName("B");
    f.newWell = pm.addWell(b);
    Model::WellStressAssignment pumping;
    pumping.setWellId(f.pumpWell);
    pumping.setPumpingRates({TV(0, 0), TV(1, -1)});
    Model::Stress edited = *pm.stressData().getStress(f.stressId);
    edited.assignWell(f.pumpWell, pumping);
    std::string whyNot;
    QVERIFY2(pm.updateStress(f.stressId, edited, &whyNot), whyNot.c_str());
    return f;
  }
  static Module::WellAssignmentSession open(const Fixture& f) {
    auto& pm = Module::ProjectManager::instance();
    return Module::WellAssignmentSession(pm.stressData(), pm.wellData(), f.stressId);
  }

private slots:
  void newWellsStartInactiveAndStoredOnesKeepTheirRates() {
    const auto f = makeProject();
    auto session = open(f);
    QVERIFY(session.stressExists());
    QVERIFY(!session.assignment(f.newWell)->isActive());
    QCOMPARE(session.assignment(f.pumpWell)->pumpingRates().size(), size_t(2));
    QVERIFY(session.assignment(999) == nullptr);
  }

  void savingASeriesWritesOutgoingRowsIntoTheWorkingCopyOnly() {
    const auto f = makeProject();
    auto session = open(f);
    session.saveSeries(f.pumpWell, pumpingSeries(), {TV(0, 0), TV(1, -1), TV(2, -5)});
    const auto result = session.loadSeries(f.pumpWell, headSeries());
    QCOMPARE(result.rows.size(), size_t(0));
    QCOMPARE(session.assignment(f.pumpWell)->pumpingRates().size(), size_t(3));
    // Not committed: the stored stress is unchanged.
    const auto& stored = Module::ProjectManager::instance().stressData().getStress(f.stressId)->wellAssignments;
    QCOMPARE(stored.at(f.pumpWell).pumpingRates().size(), size_t(2));
  }

  void openingWithNothingOpenChangesNothing() {
    const auto f = makeProject();
    auto session = open(f);
    session.saveSeries(-1, pumpingSeries(), {TV(0, 7)});
    QCOMPARE(session.assignment(f.pumpWell)->pumpingRates().size(), size_t(2));
    session.loadSeries(f.pumpWell, pumpingSeries());
    session.saveSeries(-1, pumpingSeries(), {TV(0, 7)});
    QCOMPARE(session.assignment(f.pumpWell)->pumpingRates().size(), size_t(2));
  }

  void savingASecondSeriesTargetsTheNewSeriesNotTheOldOne() {
    const auto f = makeProject();
    auto session = open(f);
    session.loadSeries(f.pumpWell, pumpingSeries());
    session.saveSeries(f.pumpWell, pumpingSeries(), {TV(0, 0), TV(1, -1)});
    session.loadSeries(f.pumpWell, headSeries());
    session.saveSeries(f.pumpWell, headSeries(), {TV(0, 3)});
    QCOMPARE(session.assignment(f.pumpWell)->measuredHeads().size(), size_t(1));
    QCOMPARE(session.assignment(f.pumpWell)->pumpingRates().size(), size_t(2));
  }

  // Spec: WellAssignmentSession::loadSeries (Module/include/WellAssignmentSession.h) repairs loaded rows and reports
  // the dropped count through its result.
  void openingASeriesRepairsRowsAndRecordsTheWell() {
    const auto f = makeProject();
    auto session = open(f);
    session.assignment(f.pumpWell)->setPumpingRates({TV(0, 0), TV(0, 5), TV(1, -1)});
    const auto result = session.loadSeries(f.pumpWell, pumpingSeries());
    QCOMPARE(result.rows.size(), size_t(2));
    QCOMPARE(result.invalidRows, size_t(0));
    QCOMPARE(result.duplicateTimes, size_t(1));
    QCOMPARE(result.dropped(), size_t(1));
    QVERIFY(session.repairedWells().contains(f.pumpWell));
  }

  void openingACleanSeriesDoesNotRecordTheWell() {
    const auto f = makeProject();
    auto session = open(f);
    const auto result = session.loadSeries(f.pumpWell, pumpingSeries());
    QCOMPARE(result.dropped(), size_t(0));
    QVERIFY(session.repairedWells().empty());
  }

  // The former nullable-series path is covered by the explicit save-before-clear and invalid-tab handling in
  // WellAssignDialog; loading an unknown well remains a no-op at this session seam.
  void loadingAnUnknownSeriesIsSafe() {
    const auto f = makeProject();
    auto session = open(f);
    session.loadSeries(f.pumpWell, pumpingSeries());
    const auto result = session.loadSeries(999, pumpingSeries());
    QVERIFY(result.rows.empty());
    QVERIFY(session.repairedWells().empty());
  }

  void editedStressCarriesNameAndWorkingCopyAndCommitsThroughProjectManager() {
    const auto f = makeProject();
    auto session = open(f);
    session.assignment(f.newWell)->setActive(true);
    session.assignment(f.newWell)->setMonitoring(true);
    auto& pm = Module::ProjectManager::instance();
    std::string whyNot;
    const auto edited = session.editedStress("Edited");
    QVERIFY(edited.has_value());
    QVERIFY2(pm.updateStress(f.stressId, *edited, &whyNot), whyNot.c_str());
    const auto* stored = pm.stressData().getStress(f.stressId);
    QCOMPARE(stored->name, std::string("Edited"));
    QVERIFY(stored->wellAssignments.at(f.newWell).isMonitoring());
  }

  void problemAfterSettingJudgesTheWellsWorkingCopy() {
    using Problem = Model::WellStressAssignment::EditProblem;
    const auto f = makeProject();
    const auto session = open(f);
    QCOMPARE(session.problemAfterSetting(f.pumpWell, pumpingSeries(), {TV(0, 0), TV(1, -1)}), Problem::None);
    QCOMPARE(session.problemAfterSetting(f.pumpWell, pumpingSeries(), {TV(0, 1), TV(0, 2), TV(0, 3)}),
             Problem::OutOfOrder);
    QCOMPARE(session.problemAfterSetting(999, pumpingSeries(), {TV(0, 1), TV(0, 2), TV(0, 3)}), Problem::None);
  }

  void editedStressIsAbsentWhenTheStressWasRemoved() {
    const auto f = makeProject();
    auto session = open(f);
    Module::ProjectManager::instance().newProject();
    QVERIFY(!session.stressExists());
    QVERIFY(!session.editedStress("Edited").has_value());
  }
};

QTEST_GUILESS_MAIN(TstWellAssignmentSession)
#include "tst_well_assignment_session.moc"
