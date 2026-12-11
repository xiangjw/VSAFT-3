#include <QtTest/QtTest>
#include "TimeSeriesCsv.h"

class TstTimeSeriesCsv : public QObject {
  Q_OBJECT
private slots:
  void headerAndRowsAreRead() {
    const auto result = TimeSeriesCsv::parse("Time,Value\n0,1\n10,2.5\n");
    QCOMPARE(result.points.size(), size_t(2));
    QCOMPARE(result.points[1].time, 10.0);
    QCOMPARE(result.points[1].value, 2.5);
    QCOMPARE(result.skippedLines, 0);
  }

  void noHeaderFirstLineIsData() {
    const auto result = TimeSeriesCsv::parse("0,1\n10,2\n");
    QCOMPARE(result.points.size(), size_t(2));
    QCOMPARE(result.skippedLines, 0);
  }

  void blankAndCrLfLinesAreNotSkipped() {
    const auto result = TimeSeriesCsv::parse("Time,Value\r\n\r\n0,1\r\n\r\n");
    QCOMPARE(result.points.size(), size_t(1));
    QCOMPARE(result.skippedLines, 0);
  }

  void malformedRowsAreCountedAndDropped() {
    const auto result = TimeSeriesCsv::parse("Time,Value\n0,1\nabc,2\n5\n10,3\n");
    QCOMPARE(result.points.size(), size_t(2));
    QCOMPARE(result.points[1].time, 10.0);
    QCOMPARE(result.skippedLines, 2); // "abc,2" and "5"
  }

  void extraColumnsAreIgnored() {
    const auto result = TimeSeriesCsv::parse("Time,Value,Note\n0,1,measured\n");
    QCOMPARE(result.points.size(), size_t(1));
    QCOMPARE(result.skippedLines, 0);
  }

  void semicolonFileYieldsNoPoints() {
    const auto result = TimeSeriesCsv::parse("Time;Value\n0;1\n10;2\n");
    QVERIFY(result.points.empty());
    QCOMPARE(result.skippedLines, 2);
  }
  void nonFiniteNumbersAreSkipped() {
    const auto result = TimeSeriesCsv::parse("0,1\nnan,2\n10,inf\n20,3\n");
    QCOMPARE(result.points.size(), size_t(2));
    QCOMPARE(result.points[1].time, 20.0);
    QCOMPARE(result.skippedLines, 2);
  }

  void numericFirstLineIsNotAHeader() {
    QCOMPARE(TimeSeriesCsv::parse("5\n10,3\n").skippedLines, 1);
    QCOMPARE(TimeSeriesCsv::parse("nan,2\n10,3\n").skippedLines, 1);
  }
};

QTEST_GUILESS_MAIN(TstTimeSeriesCsv)
#include "tst_time_series_csv.moc"
