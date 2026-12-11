#include "TimeSeriesCsv.h"

#include <QStringList>

#include <cmath>

namespace TimeSeriesCsv {

ParseResult parse(const QString& text) {
  ParseResult result;
  bool firstLine = true;
  for (const QString& raw : text.split('\n')) {
    const QString line = raw.trimmed();
    if (line.isEmpty()) continue;
    const QStringList parts = line.split(',');
    bool okTime = false;
    bool okValue = false;
    const double time = parts.size() >= 2 ? parts[0].trimmed().toDouble(&okTime) : 0.0;
    const double value = parts.size() >= 2 ? parts[1].trimmed().toDouble(&okValue) : 0.0;
    // Qt reads "nan" and "inf" as numbers; they would break the sort and reach the solver input.
    if (okTime && okValue && std::isfinite(time) && std::isfinite(value)) {
      result.points.push_back(Model::TimeValue{time, value});
    } else {
      // Only a first line whose first field is not a number is a header.
      bool firstFieldIsNumber = false;
      parts[0].trimmed().toDouble(&firstFieldIsNumber);
      if (!firstLine || firstFieldIsNumber) ++result.skippedLines;
    }
    firstLine = false;
  }
  return result;
}

}  // namespace TimeSeriesCsv
