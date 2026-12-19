#include <QtTest/QtTest>
#include "TimeSeriesCsv.h"

namespace {
// Every import is checked against a series; pumping rates are the plainest rule.
const auto& kRate = Model::WellStressAssignment::series()[0];
}  // namespace

class TstTimeSeriesCsv : public QObject {
  Q_OBJECT
private slots:
  void headerAndRowsAreRead() {
    const auto result = TimeSeriesCsv::parse("Time,Value\n0,1\n10,2.5\n", kRate);
    QCOMPARE(result.points.size(), size_t(2));
    QCOMPARE(result.points[1].time, 10.0);
    QCOMPARE(result.points[1].value, 2.5);
    QCOMPARE(result.skippedLines, 0);
  }

  void noHeaderFirstLineIsData() {
    const auto result = TimeSeriesCsv::parse("0,1\n10,2\n", kRate);
    QCOMPARE(result.points.size(), size_t(2));
    QCOMPARE(result.skippedLines, 0);
  }

  void bomAndWhitespaceAreHandled() {
    const auto result = TimeSeriesCsv::parse(QString::fromUtf8("\xEF\xBB\xBFTime,Value\n 0 , 1 \n"), kRate);
    QCOMPARE(result.points.size(), size_t(1));
    QCOMPARE(result.points[0].time, 0.0);
    QCOMPARE(result.points[0].value, 1.0);
    QCOMPARE(result.skippedLines, 0);
  }

  void blankAndCrLfLinesAreNotSkipped() {
    const auto result = TimeSeriesCsv::parse("Time,Value\r\n\r\n0,1\r\n\r\n", kRate);
    QCOMPARE(result.points.size(), size_t(1));
    QCOMPARE(result.skippedLines, 0);
  }

  void malformedRowsAreCountedAndDropped() {
    const auto result = TimeSeriesCsv::parse("Time,Value\n0,1\nabc,2\n5\n10,3\n", kRate);
    QCOMPARE(result.points.size(), size_t(2));
    QCOMPARE(result.points[1].time, 10.0);
    QCOMPARE(result.skippedLines, 2); // "abc,2" and "5"
  }

  void extraColumnsAreIgnored() {
    const auto result = TimeSeriesCsv::parse("Time,Value,Note\n0,1,measured\n", kRate);
    QCOMPARE(result.points.size(), size_t(1));
    QCOMPARE(result.skippedLines, 0);
  }

  void semicolonFileYieldsNoPoints() {
    const auto result = TimeSeriesCsv::parse("Time;Value\n0;1\n10;2\n", kRate);
    QVERIFY(result.points.empty());
    QCOMPARE(result.skippedLines, 2);
  }
  void nonFiniteNumbersAreSkipped() {
    const auto result = TimeSeriesCsv::parse("0,1\nnan,2\n10,inf\n20,3\n", kRate);
    QCOMPARE(result.points.size(), size_t(2));
    QCOMPARE(result.points[1].time, 20.0);
    QCOMPARE(result.skippedLines, 2);
  }

  // With a series, rows that break its rule are refused on import (counted), not left for the OK button.
  void negativeTimeIsRejectedForAnySeries() {
    const auto& pumping = Model::WellStressAssignment::series()[0];
    const auto result = TimeSeriesCsv::parse("0,1\n-5,2\n10,3\n", pumping);
    QCOMPARE(result.points.size(), size_t(2));
    QCOMPARE(result.points[0].time, 0.0);
    QCOMPARE(result.rejectedRows, 1);
    QCOMPARE(result.skippedLines, 0);
  }

  void negativeValueIsRejectedOnlyWhereNotAllowed() {
    const auto& series = Model::WellStressAssignment::series();
    QCOMPARE(TimeSeriesCsv::parse("0,-1\n10,2\n", series[0]).points.size(), size_t(2));  // pumping rates allow negatives
    const auto injection = TimeSeriesCsv::parse("0,-1\n10,2\n", series[1]);
    QCOMPARE(injection.points.size(), size_t(1));
    QCOMPARE(injection.rejectedRows, 1);
  }

  void numericFirstLineIsNotAHeader() {
    QCOMPARE(TimeSeriesCsv::parse("5\n10,3\n", kRate).skippedLines, 1);
    QCOMPARE(TimeSeriesCsv::parse("nan,2\n10,3\n", kRate).skippedLines, 1);
  }

  void duplicateTimesKeepFirstAndCountTheRest() {
    const auto result = TimeSeriesCsv::parse("0,1\n10,2\n10,5\n", kRate);
    QCOMPARE(result.points.size(), size_t(2));
    QCOMPARE(result.points[1].time, 10.0);
    QCOMPARE(result.points[1].value, 2.0);
    QCOMPARE(result.duplicateTimes, 1);
    QCOMPARE(result.skippedLines, 0);
  }

  void crOnlyLinesAreRead() {
    const auto result = TimeSeriesCsv::parse("Time,Value\r0,1\r10,2\r", kRate);
    QCOMPARE(result.points.size(), size_t(2));
    QCOMPARE(result.skippedLines, 0);
  }

  void formatWritesShortestExactText() {
    const std::vector<Model::TimeValue> points{{0.1, 0.3}};
    QCOMPARE(TimeSeriesCsv::format(points), QString("0.1,0.3\n"));
  }

  void formatKeepsFullPrecisionForRoundTrip() {
    const std::vector<Model::TimeValue> points{{1234567.89, 0.1234567891234}};
    const auto result = TimeSeriesCsv::parse(TimeSeriesCsv::format(points), kRate);
    QCOMPARE(result.points.size(), size_t(1));
    QCOMPARE(result.points[0].time, 1234567.89);
    QCOMPARE(result.points[0].value, 0.1234567891234);
  }

  void timeAxisRangeWidensASinglePoint() {
    const auto range = TimeSeriesCsv::timeAxisRange({Model::TimeValue{5.0, 1.0}});
    QVERIFY(range.second - range.first >= 2.0);
    QVERIFY(range.first < 5.0 && range.second > 5.0);
  }

  void valueAxisRangePadsByATenthOfTheSpread() {
    const auto range = TimeSeriesCsv::valueAxisRange({{0.0, 2.0}, {1.0, 12.0}, {2.0, 7.0}});
    QCOMPARE(range.first, 1.0);
    QCOMPARE(range.second, 13.0);
  }

  void valueAxisRangeWidensAConstantSeries() {
    const auto range = TimeSeriesCsv::valueAxisRange({{0.0, 4.0}, {1.0, 4.0}});
    QCOMPARE(range.first, 3.9);
    QCOMPARE(range.second, 4.1);
  }
};

QTEST_GUILESS_MAIN(TstTimeSeriesCsv)
#include "tst_time_series_csv.moc"
