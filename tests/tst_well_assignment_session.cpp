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
    pm.updateStress(f.stressId, edited);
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

  void saveOpenSeriesWritesRowsIntoTheWorkingCopyOnly() {
    const auto f = makeProject();
    auto session = open(f);
    QCOMPARE(session.openSeries(f.pumpWell, &pumpingSeries()), size_t(0));
    session.saveOpenSeries({TV(0, 0), TV(1, -1), TV(2, -5)});
    QCOMPARE(session.assignment(f.pumpWell)->pumpingRates().size(), size_t(3));
    // Not committed: the stored stress is unchanged.
    const auto& stored = Module::ProjectManager::instance().stressData().getStress(f.stressId)->wellAssignments;
    QCOMPARE(stored.at(f.pumpWell).pumpingRates().size(), size_t(2));
  }

  void saveOpenSeriesWithNothingOpenChangesNothing() {
    const auto f = makeProject();
    auto session = open(f);
    session.saveOpenSeries({TV(0, 7)});
    QCOMPARE(session.assignment(f.pumpWell)->pumpingRates().size(), size_t(2));
    session.openSeries(f.pumpWell, &pumpingSeries());
    session.closeSeries();
    session.saveOpenSeries({TV(0, 7)});
    QCOMPARE(session.assignment(f.pumpWell)->pumpingRates().size(), size_t(2));
  }

  void openingASeriesSavesIntoTheNewTargetNotTheOldOne() {
    const auto f = makeProject();
    auto session = open(f);
    session.openSeries(f.pumpWell, &pumpingSeries());
    session.openSeries(f.pumpWell, &headSeries());
    session.saveOpenSeries({TV(0, 3)});
    QCOMPARE(session.assignment(f.pumpWell)->measuredHeads().size(), size_t(1));
    QCOMPARE(session.assignment(f.pumpWell)->pumpingRates().size(), size_t(2));
  }

  void rowsThatBreakTheRuleAreLeftOutAndTheWellIsReported() {
    const auto f = makeProject();
    auto session = open(f);
    // A repeated time and a negative time cannot be edited into place; they can come from an older file.
    session.assignment(f.pumpWell)->setPumpingRates({TV(0, 0), TV(0, 5), TV(1, -1)});
    QCOMPARE(session.openSeries(f.pumpWell, &pumpingSeries()), size_t(1));
    QVERIFY(session.repairedWells().contains(f.pumpWell));
  }

  void aCleanSeriesIsNotReported() {
    const auto f = makeProject();
    auto session = open(f);
    session.openSeries(f.pumpWell, &pumpingSeries());
    QVERIFY(session.repairedWells().empty());
  }

  void editedStressCarriesNameAndWorkingCopyAndCommitsThroughProjectManager() {
    const auto f = makeProject();
    auto session = open(f);
    session.assignment(f.newWell)->setActive(true);
    session.assignment(f.newWell)->setMonitoring(true);
    auto& pm = Module::ProjectManager::instance();
    std::string whyNot;
    QVERIFY2(pm.updateStress(f.stressId, session.editedStress("Edited"), &whyNot), whyNot.c_str());
    const auto* stored = pm.stressData().getStress(f.stressId);
    QCOMPARE(stored->name, std::string("Edited"));
    QVERIFY(stored->wellAssignments.at(f.newWell).isMonitoring());
  }

  void stressRemovedAfterOpeningIsReported() {
    const auto f = makeProject();
    auto session = open(f);
    Module::ProjectManager::instance().newProject();
    QVERIFY(!session.stressExists());
  }
};

QTEST_GUILESS_MAIN(TstWellAssignmentSession)
#include "tst_well_assignment_session.moc"
