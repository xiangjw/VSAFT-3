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
QStringList editorNames(const Model::WellStressAssignment& assignment, bool hasTransport, bool isInverse) {
  QStringList names;
  for (const auto* series : editorSeries(assignment, hasTransport, isInverse)) names << series->name;
  return names;
}

const QStringList measuredFlowNames{"Measured Head", "Measured Flux X", "Measured Flux Y", "Measured Flux Z",
                                    "Measured Moisture"};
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
  void colorsAreFixedPerCategory() {
    QCOMPARE(color(Category::NotAssigned), QColor(128, 128, 128));
    QCOMPARE(color(Category::Pumping), QColor(255, 0, 0));
    QCOMPARE(color(Category::Monitoring), QColor(0, 0, 255));
    QCOMPARE(color(Category::Both), QColor(255, 128, 0));
  }
  void legendLabelsNameWellRows() {
    QCOMPARE(legendLabel(Category::NotAssigned), QString("Not Assigned"));
    QCOMPARE(legendLabel(Category::Pumping), QString("Pumping Wells"));
    QCOMPARE(legendLabel(Category::Monitoring), QString("Monitoring Wells"));
    QCOMPARE(legendLabel(Category::Both), QString("Pumping & Monitoring"));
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
    QCOMPARE(c.count(Category::NotAssigned), 2);
    QCOMPARE(c.count(Category::Pumping), 1);
    QCOMPARE(c.count(Category::Monitoring), 1);
    QCOMPARE(c.count(Category::Both), 3);
    QCOMPARE(c.total(), 7);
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
  void tabsFlowOnlyIsPumpingRate() {
    QCOMPARE(editorNames(well(true, true, false), false, false), QStringList{"Pumping Rates"});
  }
  void tabsWithTransportAddInjection() {
    QCOMPARE(editorNames(well(true, true, false), true, false), (QStringList{"Pumping Rates", "Injection Concentration"}));
  }
  void tabsForwardMonitoringHasNone() {
    QVERIFY(editorSeries(well(true, false, true), true, false).empty());
  }
  void tabsInverseMonitoringListsMeasuredSeries() {
    QCOMPARE(editorNames(well(true, false, true), false, true), measuredFlowNames);
    const auto allMeasured = measuredFlowNames + QStringList{"Measured Concentration", "Measured Concentration Flux"};
    QCOMPARE(editorNames(well(true, false, true), true, true), allMeasured);
  }
  void tabsPumpingAndInverseMonitoringCombine() {
    QCOMPARE(editorNames(well(true, true, true), false, true), QStringList{"Pumping Rates"} + measuredFlowNames);
  }
  void tabsIgnoreActiveFlag() {  // pinned current behaviour: an inactive well with pumping data keeps its tabs
    QCOMPARE(editorNames(well(false, true, false), false, false), QStringList{"Pumping Rates"});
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
