#include <QtTest/QtTest>
#include "WellStressAssignment.h"

#include <cmath>
#include <limits>
#include <optional>

using Model::TimeValue;
using Model::WellStressAssignment;

namespace {
// A monitoring assignment (so it has a function) with one series set; pumping is enabled when the series needs it.
WellStressAssignment withSeries(const WellStressAssignment::WellSeries& s, const std::vector<TimeValue>& values) {
  WellStressAssignment a;
  a.setMonitoring(true);
  a.enablePumping();  // injection concentration needs pumping
  s.write(a, values);
  return a;
}
}  // namespace

// The Well series rule, walked over every series in the table: the interface the codec and dialog share.
class TstWellSeries : public QObject {
  Q_OBJECT

private slots:
  void tableListsNineSeriesInSavedOrder() {
    const auto& table = WellStressAssignment::series();
    QCOMPARE(table.size(), size_t(9));
    QCOMPARE(QString(table.front().name), QString("Pumping Rates"));
    QCOMPARE(QString(table.back().name), QString("Measured Concentration Flux"));
  }

  void timeAfterLastStartsAtZeroAndStepsPastTheLastTime() {
    QCOMPARE(Model::timeAfterLast({}), std::optional<double>(0.0));
    QCOMPARE(Model::timeAfterLast({{0.0, 1.0}}), std::optional<double>(1.0));
    QCOMPARE(Model::timeAfterLast({{0.0, 1.0}, {2.5, 1.0}}), std::optional<double>(3.5));
  }

  void timeAfterLastAdvancesWhenOneUnitDoesNotMove() {
    // 2^53 + 1 is not representable, so last + 1.0 equals last; the next double is the free time.
    const double last = 9007199254740992.0;
    QCOMPARE(Model::timeAfterLast({{last, 1.0}}), std::optional<double>(std::nextafter(last, INFINITY)));
  }

  void timeAfterLastIsEmptyWhenNoLaterFiniteTimeExists() {
    const double inf = std::numeric_limits<double>::infinity();
    for (const double last : {std::numeric_limits<double>::max(), inf, -inf, std::nan("")})
      QVERIFY2(!Model::timeAfterLast({{last, 1.0}}).has_value(), qPrintable(QString::number(last)));
  }

  void everySeriesAcceptsSortedNonNegativeTimes() {
    for (const auto& s : WellStressAssignment::series()) {
      const auto a = withSeries(s, {{0.0, 1.0}, {2.0, 3.0}});
      QVERIFY2(a.isValid(), s.name);
      QCOMPARE(a.validationMessage(), std::string("Valid"));  // the same success word as every other Model class
      QVERIFY2(s.problem(s.read(a)).empty(), s.name);
    }
  }

  void everySeriesRefusesNegativeOrNonFiniteTime() {
    for (const auto& s : WellStressAssignment::series()) {
      for (const double t : {-1.0, std::nan(""), std::numeric_limits<double>::infinity()}) {
        const auto a = withSeries(s, {{t, 1.0}});
        QVERIFY2(!a.isValid(), s.name);
        QVERIFY2(QString::fromStdString(a.validationMessage()).contains(s.name), s.name);
      }
    }
  }

  void nanTimeSortsAfterFiniteTimesAndIsStillInvalid() {
    const TimeValue invalid{qQNaN(), 1.0};
    const TimeValue early{0.0, 1.0};
    const TimeValue late{2.0, 1.0};
    QVERIFY(early < invalid);
    QVERIFY(late < invalid);
    QVERIFY(!(invalid < late));
    QVERIFY(!(invalid < invalid));

    for (const auto& s : WellStressAssignment::series()) {
      const auto a = withSeries(s, {late, invalid, early});
      const auto& values = s.read(a);
      QCOMPARE(values[0].time, early.time);
      QCOMPARE(values[1].time, late.time);
      QVERIFY(std::isnan(values[2].time));
      QVERIFY(!a.isValid());
    }

    WellStressAssignment a;
    a.addPumpingRate(invalid.time, invalid.value);
    a.addPumpingRate(early.time, early.value);
    a.addInjectionConcentration(invalid.time, invalid.value);
    a.addInjectionConcentration(late.time, late.value);
    QCOMPARE(a.pumpingRates().front().time, early.time);
    QCOMPARE(a.injectionConcentrations().front().time, late.time);
    QVERIFY(!a.isValid());
  }

  // Injection needs pumping. The drop removes only the orphaned series, says so once, and is then a no-op.
  void injectionWithoutPumpingIsDroppedAndOnlyThat() {
    WellStressAssignment a;
    a.setMonitoring(true);
    a.setMeasuredHeads({{1.0, 10.0}});
    a.setInjectionConcentrations({{0.0, 1.0}});
    QVERIFY(!a.seriesProblem().empty());
    QVERIFY(a.dropInjectionWithoutPumping());
    QVERIFY(!a.hasInjectionConcentration());
    QCOMPARE(a.measuredHeads().size(), size_t(1));
    QVERIFY(a.seriesProblem().empty());
    QVERIFY(!a.dropInjectionWithoutPumping());
  }

  void everySeriesRefusesNonFiniteValue() {
    for (const auto& s : WellStressAssignment::series()) {
      const auto a = withSeries(s, {{0.0, std::nan("")}});
      QVERIFY2(!a.isValid(), s.name);
    }
  }

  void everySeriesRefusesRepeatedTime() {  // setters sort, so a repeat is the only unordered case left
    for (const auto& s : WellStressAssignment::series()) {
      const auto a = withSeries(s, {{1.0, 1.0}, {1.0, 2.0}});
      QVERIFY2(!a.isValid(), s.name);
      QVERIFY2(QString::fromStdString(a.validationMessage()).contains(s.name), s.name);
    }
  }

  // The setters sort, so out-of-order input is checked on the raw values, as the codec and the dialog do.
  void everySeriesRefusesOutOfOrderTimes() {
    for (const auto& s : WellStressAssignment::series()) {
      const auto problem = s.problem({{2.0, 1.0}, {1.0, 2.0}});
      QVERIFY2(QString::fromStdString(problem).contains("ascending"), s.name);
      QVERIFY2(QString::fromStdString(problem).contains(s.name), s.name);
    }
  }

  void negativeValuesFollowTheTable() {
    QStringList nonNegative;
    for (const auto& s : WellStressAssignment::series()) {
      const auto a = withSeries(s, {{0.0, -1.0}});
      QCOMPARE(a.isValid(), s.allowNegative);
      if (!s.allowNegative) nonNegative << s.name;
    }
    QCOMPARE(nonNegative, (QStringList{"Injection Concentration", "Measured Moisture", "Measured Concentration"}));
  }

  // The per-point rule the dialog and CSV import ask: finite time >= 0, finite value, non-negative where required.
  void pointProblemFollowsTheTable() {
    for (const auto& s : WellStressAssignment::series()) {
      const auto kept = [&s](TimeValue p) {
        return s.pointProblem(p) == WellStressAssignment::WellSeries::Problem::None;
      };
      QVERIFY2(kept({0.0, 1.0}), s.name);
      QVERIFY2(!kept({-1.0, 1.0}), s.name);
      QVERIFY2(!kept({qQNaN(), 1.0}), s.name);
      QVERIFY2(!kept({1.0, qQNaN()}), s.name);
      QCOMPARE(kept({1.0, -1.0}), s.allowNegative);
    }
  }

  // The dialog asks this for a new or edited row: the point rule, plus one row per time among the other rows.
  void rowProblemRefusesATimeAnotherRowHas() {
    const auto& s = WellStressAssignment::series()[0];
    const std::vector<TimeValue> rows{{1.0, 1.0}, {2.0, 2.0}};
    using Problem = WellStressAssignment::WellSeries::Problem;
    QCOMPARE(s.rowProblem(rows, {3.0, 1.0}), Problem::None);                  // new time: kept
    QCOMPARE(s.rowProblem(rows, {2.0, 9.0}), Problem::DuplicateTime);          // taken time
    QCOMPARE(s.rowProblem(rows, {2.0, 9.0}, 1), Problem::None);                // row 1 edited in place: its own time is fine
    QCOMPARE(s.rowProblem(rows, {1.0, 2.0}, 1), Problem::DuplicateTime);        // row 1 moved onto row 0's time: refused
    QCOMPARE(s.rowProblem(rows, {-1.0, 1.0}), Problem::InvalidTime);            // the point rule still applies
  }

  // The dialog asks this before an edit: only a problem the edit would create counts, not one already there.
  void problemAfterSettingReportsOnlyNewProblems() {
    using Problem = WellStressAssignment::EditProblem;
    const auto& pumping = WellStressAssignment::series()[0];
    const auto& injection = WellStressAssignment::series()[1];
    WellStressAssignment a;
    a.setMonitoring(true);
    pumping.write(a, {{0.0, 1.0}});
    injection.write(a, {{0.0, 1.0}});
    QCOMPARE(a.problemAfterSetting(injection, {{0.0, 2.0}}), Problem::None);  // still valid
    QCOMPARE(a.problemAfterSetting(pumping, {}), Problem::InjectionNeedsPumping);  // removing the pumping orphans injection
    QCOMPARE(a.problemAfterSetting(pumping, {{0.0, 1.0}, {5.0, 1.0}}), Problem::None);

    pumping.write(a, {{0.0, 1.0}, {0.0, 1.0}});  // already broken (duplicate time)
    QVERIFY(!a.seriesProblem().empty());
    QCOMPARE(a.problemAfterSetting(pumping, {{0.0, 1.0}}), Problem::None);
    QCOMPARE(a.problemAfterSetting(pumping, {{0.0, 2.0}, {0.0, 3.0}}), Problem::None);
    QCOMPARE(a.problemAfterSetting(pumping, {{-1.0, 1.0}}), Problem::InvalidTime);
    QCOMPARE(a.problemAfterSetting(pumping, {{0.0, 1.0}, {0.0, 2.0}, {0.0, 3.0}}), Problem::OutOfOrder);
    QCOMPARE(a.problemAfterSetting(injection, {}), Problem::None);
  }

  void editCannotSpreadExistingViolationsAcrossMoreRows() {
    const auto& pumping = WellStressAssignment::series()[0];
    WellStressAssignment assignment;
    pumping.write(assignment, {{-1.0, qQNaN()}});
    QVERIFY(assignment.problemAfterSetting(pumping, {{-1.0, 1.0}, {1.0, qQNaN()}}) !=
            WellStressAssignment::EditProblem::None);
    QCOMPARE(assignment.problemAfterSetting(pumping, {{-1.0, 1.0}, {1.0, 2.0}}),
             WellStressAssignment::EditProblem::None);

    pumping.write(assignment, {{1.0, 1.0}, {1.0, qQNaN()}});
    QCOMPARE(assignment.problemAfterSetting(pumping, {{1.0, qQNaN()}, {1.0, 1.0}}),
             WellStressAssignment::EditProblem::None);
  }

  // A problem in one series must not hide a new problem in another: removing the pumping still orphans injection.
  void problemAfterSettingSeesNewProblemsInAWellAlreadyBrokenElsewhere() {
    const auto& pumping = WellStressAssignment::series()[0];
    const auto& injection = WellStressAssignment::series()[1];
    const auto& head = WellStressAssignment::series()[2];
    WellStressAssignment a;
    a.setMonitoring(true);
    pumping.write(a, {{0.0, 1.0}});
    injection.write(a, {{0.0, 1.0}});
    head.write(a, {{0.0, 1.0}, {0.0, 1.0}});  // broken, unrelated to the edit
    QVERIFY(a.problemAfterSetting(pumping, {}) != WellStressAssignment::EditProblem::None);
    QVERIFY(a.problemAfterSetting(pumping, {{0.0, 1.0}, {0.0, 2.0}}) !=
            WellStressAssignment::EditProblem::None);  // the edited series breaks
    QCOMPARE(a.problemAfterSetting(head, {{0.0, 1.0}}), WellStressAssignment::EditProblem::None);
  }

  // Spec: Model/include/WellStressAssignment.h WellSeries::RepairResult leaves invalid points and repeated times
  // out, counts each category, and returns the remaining rows sorted by time.
  // Rows a series cannot keep (bad point, repeated time) are left out and counted; the rest is sorted.
  void repairKeepsWhatItCanAndCountsTheRest() {
    const auto& injection = WellStressAssignment::series()[1];
    std::vector<TimeValue> v{{5.0, 1.0}, {-1.0, 1.0}, {0.0, -2.0}, {2.0, 3.0}, {2.0, 4.0}, {1.0, 1.0}};
    const auto result = injection.repair(v);
    QCOMPARE(result.invalidRows, size_t(2));
    QCOMPARE(result.duplicateTimes, size_t(1));
    QCOMPARE(result.dropped(), size_t(3));
    QCOMPARE(result.rows.size(), size_t(3));
    QCOMPARE(result.rows[0].time, 1.0);
    QCOMPARE(result.rows[1].value, 3.0);  // first of the repeated time stays
    QCOMPARE(result.rows[2].time, 5.0);
    QVERIFY(injection.problem(result.rows).empty());
  }

  void assignmentRulesBeyondSeriesStay() {
    QVERIFY(!WellStressAssignment().isValid());  // neither pumping nor monitoring
    WellStressAssignment injectionOnly;
    injectionOnly.setMonitoring(true);
    injectionOnly.setInjectionConcentrations({{0.0, 1.0}});
    QVERIFY(!injectionOnly.isValid());
    QVERIFY(injectionOnly.validationMessage() != "Valid");
    // Injection without pumping is refused on load (it could never be saved again); having no function is kept.
    QVERIFY(WellStressAssignment().seriesProblem().empty());
    QVERIFY(!injectionOnly.seriesProblem().empty());
  }
};

QTEST_APPLESS_MAIN(TstWellSeries)
#include "tst_well_series.moc"
