#pragma once

#include <QString>
#include <utility>
#include <vector>
#include "WellStressAssignment.h"

/** Parses a well time series from CSV text: "time,value" per line, extra columns ignored. */
namespace TimeSeriesCsv {

struct ParseResult {
  std::vector<Model::TimeValue> points;
  int skippedLines{0}; // data lines that do not hold two finite numbers
  int duplicateTimes{0}; // rows dropped because an earlier row has the same time
};

/** The first non-blank line is a header when it is not numeric and is not counted as skipped. Blank lines are
 *  never counted. */
ParseResult parse(const QString& text);

/** Writes "time,value" per line at full precision, so a re-import gives the same numbers. */
QString format(const std::vector<Model::TimeValue>& points);

/** X-axis range for the points' times. A single time gets a unit margin on each side, so the chart has a width. */
std::pair<double, double> timeAxisRange(const std::vector<Model::TimeValue>& points);

}  // namespace TimeSeriesCsv
