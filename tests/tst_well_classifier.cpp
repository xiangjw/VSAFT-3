#include <QtTest/QtTest>
#include "Stress.h"
#include "WellClassifier.h"

using namespace WellClassifier;

namespace {
Model::WellStressAssignment well(bool active, bool pumping, bool monitoring) {
  Model::WellStressAssignment a;
  a.setActive(active);
  if (pumping) a.enablePumping();
  a.setMonitoring(monitoring);
  return a;
}
std::vector<int> range(int first, int end) {
  std::vector<int> v;
  for (int i = first; i < end; ++i) v.push_back(i);
  return v;
}
}  // namespace

class TstWellClassifier : public QObject {
  Q_OBJECT

private slots:
  void labelsAreUserFacing() {
    QCOMPARE(label(Category::NotAssigned), QString("Not Assigned"));
    QCOMPARE(label(Category::Pumping), QString("Pumping"));
    QCOMPARE(label(Category::Monitoring), QString("Monitoring"));
    QCOMPARE(label(Category::Both), QString("Pumping & Monitoring"));
  }
  void visibilityKeysMatchSavedProjects() {
    QCOMPARE(visibilityKey(Category::NotAssigned), QString("NotAssigned"));
    QCOMPARE(visibilityKey(Category::Pumping), QString("Pumping"));
    QCOMPARE(visibilityKey(Category::Monitoring), QString("Monitoring"));
    QCOMPARE(visibilityKey(Category::Both), QString("Both"));
  }
  void countsTallyEachCategory() {
    Counts c;
    for (auto cat : {Category::NotAssigned, Category::NotAssigned, Category::Pumping, Category::Monitoring,
                     Category::Both, Category::Both, Category::Both})
      c.add(cat);
    QCOMPARE(c.notAssigned, 2);
    QCOMPARE(c.pumping, 1);
    QCOMPARE(c.monitoring, 1);
    QCOMPARE(c.both, 3);
  }
  // One stress holding a well per combination: id = bits (present, active, pumping, monitoring).
  // Wells that are not present have no assignment. Count, legend toggle and hover must agree.
  void countFilterAndHoverAgreeForEveryCombination() {
    Model::Stress stress;
    for (int bits = 0; bits < 16; ++bits) {
      if (!(bits & 1)) continue;
      Model::WellStressAssignment a;
      a.setWellId(bits);
      a.setActive(bits & 2);
      if (bits & 4) a.enablePumping();
      a.setMonitoring(bits & 8);
      stress.assignWell(bits, a);
    }
    Counts counts;
    for (int id = 0; id < 16; ++id) {
      const bool present = id & 1, active = id & 2, pumping = id & 4, monitoring = id & 8;
      QString expectedLabel = "Not Assigned";
      if (present && active) {
        if (pumping && monitoring) expectedLabel = "Pumping & Monitoring";
        else if (pumping) expectedLabel = "Pumping";
        else if (monitoring) expectedLabel = "Monitoring";
      }
      const Category category = classify(&stress, id);
      counts.add(category);
      QCOMPARE(hoverLabel(&stress, id), expectedLabel);
      QCOMPARE(label(category), expectedLabel);
      int toggles = 0;  // exactly one legend toggle matches this well
      for (auto c : {Category::NotAssigned, Category::Pumping, Category::Monitoring, Category::Both})
        toggles += visibilityKey(c) == visibilityKey(category);
      QCOMPARE(toggles, 1);
    }
    QCOMPARE(counts.notAssigned + counts.pumping + counts.monitoring + counts.both, 16);
    QCOMPARE(counts.notAssigned, 13);  // 8 absent, 4 present but inactive (1,5,9,13), id 3 active with no role
    QCOMPARE(counts.pumping, 1);
    QCOMPARE(counts.monitoring, 1);
    QCOMPARE(counts.both, 1);
  }
  // The Wells column counts the same wells the legend does: active and pumping and/or monitoring.
  void assignedWellCountMatchesLegend() {
    Model::Stress stress;
    auto add = [&](const int id, const bool active, const bool pumping, const bool monitoring) {
      Model::WellStressAssignment a;
      a.setWellId(id);
      a.setActive(active);
      if (pumping) a.enablePumping();
      a.setMonitoring(monitoring);
      stress.assignWell(id, a);
    };
    add(1, true, true, false);   // pumping
    add(2, true, false, true);   // monitoring
    add(3, true, true, true);    // both
    add(4, false, true, false);  // inactive: not counted
    add(5, true, false, false);  // active with no role: not counted
    QCOMPARE(stress.assignedWellCount(), 3);
  }
  // editorSeries returns indices into the Model's Well series table; pin what each named index points at.
  void seriesIndicesMatchTheModelTable() {
    const auto& table = Model::WellStressAssignment::series();
    QCOMPARE(int(table.size()), kSeriesCount);
    QCOMPARE(QString(table[kPumping].name), QString("Pumping Rates"));
    QCOMPARE(QString(table[kInjection].name), QString("Injection Concentration"));
    QCOMPARE(QString(table[kFlowFirst].name), QString("Measured Head"));
    QCOMPARE(QString(table[kTransportFirst - 1].name), QString("Measured Moisture"));  // last flow series
    QCOMPARE(QString(table[kTransportFirst].name), QString("Measured Concentration"));
  }

  void tabsFlowOnlyIsPumpingRate() {
    QCOMPARE(editorSeries(well(true, true, false), false, false), (std::vector<int>{kPumping}));
  }
  void tabsWithTransportAddInjection() {
    QCOMPARE(editorSeries(well(true, true, false), true, false), (std::vector<int>{kPumping, kInjection}));
  }
  void tabsForwardMonitoringHasNone() {
    QVERIFY(editorSeries(well(true, false, true), true, false).empty());
  }
  void tabsInverseMonitoringListsMeasuredSeries() {
    QCOMPARE(editorSeries(well(true, false, true), false, true), range(kFlowFirst, kTransportFirst));
    QCOMPARE(editorSeries(well(true, false, true), true, true), range(kFlowFirst, kSeriesCount));
  }
  void tabsPumpingAndInverseMonitoringCombine() {
    auto expected = std::vector<int>{kPumping};
    for (int s : range(kFlowFirst, kTransportFirst)) expected.push_back(s);
    QCOMPARE(editorSeries(well(true, true, true), false, true), expected);
  }
  void tabsIgnoreActiveFlag() {  // pinned current behaviour: an inactive well with pumping data keeps its tabs
    QCOMPARE(editorSeries(well(false, true, false), false, false), (std::vector<int>{kPumping}));
  }
  void tabsPumpingOffHasNone() {
    QVERIFY(editorSeries(well(true, false, false), true, true).empty());
  }
  void noStressMeansNotAssignedEverywhereAndNoActiveStressOnHover() {
    QCOMPARE(classify(nullptr, 3), Category::NotAssigned);
    QCOMPARE(hoverLabel(nullptr, 3), QString("No Active Stress"));
  }
};

QTEST_APPLESS_MAIN(TstWellClassifier)
#include "tst_well_classifier.moc"
