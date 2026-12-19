#include "TimeSeriesCsv.h"

#include "CsvText.h"
#include <QLocale>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace TimeSeriesCsv {

namespace {

bool sameTime(const Model::TimeValue& a, const Model::TimeValue& b) {
  return a.time == b.time;
}

}  // namespace

ParseResult parse(const QString& text, const Model::WellStressAssignment::WellSeries& series) {
  ParseResult result;
  bool firstLine = true;
  // Classic Mac files end lines with CR alone; treat CR, LF and CRLF the same.
  QString normalized = text;
  normalized.replace('\r', '\n');
  for (const QString& raw : normalized.split('\n')) {
    const QString line = raw.trimmed();
    if (line.isEmpty()) continue;

    std::string textLine = line.toStdString();
    if (firstLine) Model::Csv::stripBom(textLine);
    const auto parts = Model::Csv::splitLine(textLine);
    const auto trimmedField = [&parts](const auto index) {
      return QString::fromUtf8(parts[index].c_str()).trimmed().toStdString();
    };
    bool okTime = false;
    bool okValue = false;
    double time = 0.0;
    double value = 0.0;
    if (parts.size() >= 2) {
      okTime = Model::Csv::parseNumber(trimmedField(0), time);
      okValue = Model::Csv::parseNumber(trimmedField(1), value);
    }
    // Non-finite values would break the sort and reach the solver input.
    if (okTime && okValue && std::isfinite(time) && std::isfinite(value)) {
      const Model::TimeValue point{time, value};
      if (!series.pointProblem(point).empty()) {
        ++result.rejectedRows;
      } else {
        result.points.push_back(point);
      }
    } else {
      // Only a first line whose first field does not parse as a number is a header.
      double firstField = 0.0;
      const bool firstFieldIsNumber = !parts.empty() && Model::Csv::parseNumber(trimmedField(0), firstField);
      if (!firstLine || firstFieldIsNumber) ++result.skippedLines;
    }
    firstLine = false;
  }

  // A time may appear once: keep the first row for each time (stable sort keeps file order) and count the rest.
  std::stable_sort(result.points.begin(), result.points.end(),
                   [](const Model::TimeValue& a, const Model::TimeValue& b) { return a.time < b.time; });
  auto last = std::unique(result.points.begin(), result.points.end(), sameTime);
  result.duplicateTimes = static_cast<int>(std::distance(last, result.points.end()));
  result.points.erase(last, result.points.end());
  return result;
}

QString format(const std::vector<Model::TimeValue>& points) {
  QString text;
  for (const auto& p : points) {
    text += QString::number(p.time, 'g', QLocale::FloatingPointShortest) + "," +
            QString::number(p.value, 'g', QLocale::FloatingPointShortest) + "\n";
  }
  return text;
}

std::pair<double, double> timeAxisRange(const std::vector<Model::TimeValue>& points) {
  if (points.empty()) return {0.0, 1.0};
  const auto [lo, hi] = std::minmax_element(points.begin(), points.end(),
                                            [](const Model::TimeValue& a, const Model::TimeValue& b) {
                                              return a.time < b.time;
                                            });
  if (hi->time - lo->time < 1e-10) return {lo->time - 1.0, hi->time + 1.0};
  return {lo->time, hi->time};
}

std::pair<double, double> valueAxisRange(const std::vector<Model::TimeValue>& points) {
  if (points.empty()) return {0.0, 1.0};
  const auto [lo, hi] = std::minmax_element(points.begin(), points.end(),
                                            [](const Model::TimeValue& a, const Model::TimeValue& b) {
                                              return a.value < b.value;
                                            });
  double spread = hi->value - lo->value;
  if (spread < 1e-10) spread = 1.0;
  return {lo->value - spread * 0.1, hi->value + spread * 0.1};
}

}  // namespace TimeSeriesCsv
