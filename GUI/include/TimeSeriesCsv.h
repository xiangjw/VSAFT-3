#pragma once

#include <QString>
#include <vector>
#include "WellStressAssignment.h"

/** Parses a well time series from CSV text: "time,value" per line, extra columns ignored. */
namespace TimeSeriesCsv {

struct ParseResult {
  std::vector<Model::TimeValue> points;
  int skippedLines{0}; // non-blank data lines that do not hold two numbers
};

/** The first non-blank line is a header when it is not numeric and is not counted as skipped. Blank lines are
 *  never counted. */
ParseResult parse(const QString& text);

}  // namespace TimeSeriesCsv
