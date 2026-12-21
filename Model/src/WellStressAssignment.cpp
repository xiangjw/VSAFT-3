#include "WellStressAssignment.h"
#include <cmath>
#include <algorithm>
#include <limits>

namespace Model {

static constexpr const char* kInjectionNeedsPumping = "Cannot have injection concentration without pumping rates";

bool WellStressAssignment::isInjection() const {
  if (!hasPumping())
    return false;

  // Check if any pumping rate is negative (injection)
  return std::any_of(pumpingRates_.begin(), pumpingRates_.end(),
                     [](const TimeValue& tv) { return tv.value < 0.0; });
}

const WellStressAssignment::SeriesTable& WellStressAssignment::series() {
  using A = WellStressAssignment;
  using enum WellSeries::Role;
  static const SeriesTable table{{
      {"Pumping Rates", "m³/day", true, Pumping, false, &A::pumpingRates, &A::setPumpingRates},
      {"Injection Concentration", "mg/L", false, Pumping, true,
       &A::injectionConcentrations, &A::setInjectionConcentrations},
      {"Measured Head", "m", true, Monitoring, false, &A::measuredHeads, &A::setMeasuredHeads},
      {"Measured Flux X", "m³/day", true, Monitoring, false, &A::measuredFluxX, &A::setMeasuredFluxX},
      {"Measured Flux Y", "m³/day", true, Monitoring, false, &A::measuredFluxY, &A::setMeasuredFluxY},
      {"Measured Flux Z", "m³/day", true, Monitoring, false, &A::measuredFluxZ, &A::setMeasuredFluxZ},
      {"Measured Moisture", "-", false, Monitoring, false, &A::measuredMoisture, &A::setMeasuredMoisture},
      {"Measured Concentration", "mg/L", false, Monitoring, true,
       &A::measuredConcentrations, &A::setMeasuredConcentrations},
      {"Measured Concentration Flux", "mg/day", true, Monitoring, true,
       &A::measuredConcentrationFlux, &A::setMeasuredConcentrationFlux},
  }};
  return table;
}

namespace {

const char* problemText(const WellStressAssignment::WellSeries::Problem problem) {
  using Problem = WellStressAssignment::WellSeries::Problem;
  switch (problem) {
  case Problem::InvalidTime:
    return "Invalid time";
  case Problem::InvalidValue:
    return "Invalid value";
  case Problem::NegativeValue:
    return "Negative value not allowed";
  case Problem::DuplicateTime:
    return "Another row already has this time";
  case Problem::None:
    return "";
  }
  return "";
}

struct SeriesRuleAnalysis {
  enum class ViolationKind { Point, OutOfOrder };

  struct FirstViolation {
    size_t index;
    ViolationKind kind;
    WellStressAssignment::WellSeries::Problem pointProblem{
        WellStressAssignment::WellSeries::Problem::None};
  };

  std::vector<TimeValue> repairedRows;
  size_t invalidRows{0};
  size_t invalidTimes{0};
  size_t invalidValues{0};
  size_t negativeValues{0};
  size_t outOfOrder{0};
  size_t duplicateTimes{0};
  std::optional<FirstViolation> firstViolation;
};

// This pass owns cross-operation counts and repair ordering. Point validity remains on WellSeries::pointProblem().
// It backs validation through seriesProblem(), bulk repair through TimeSeriesCsv, WellAssignmentSession, and
// ProjectCodec, and interactive edit checks through WellAssignmentSession and WellAssignDialog.
SeriesRuleAnalysis analyzeSeriesRows(const WellStressAssignment::WellSeries& series,
                                     const std::vector<TimeValue>& values) {
  SeriesRuleAnalysis result;
  result.repairedRows.reserve(values.size());
  for (size_t i = 0; i < values.size(); ++i) {
    const auto& point = values[i];
    const auto pointProblem = series.pointProblem(point);
    const bool invalidTime = pointProblem == WellStressAssignment::WellSeries::Problem::InvalidTime;
    const bool invalidValue = pointProblem == WellStressAssignment::WellSeries::Problem::InvalidValue;
    const bool negativeValue = pointProblem == WellStressAssignment::WellSeries::Problem::NegativeValue;
    result.invalidTimes += invalidTime;
    result.invalidValues += invalidValue;
    result.negativeValues += negativeValue;
    result.invalidRows += invalidTime || invalidValue || negativeValue;
    if (pointProblem != WellStressAssignment::WellSeries::Problem::None &&
        !result.firstViolation.has_value()) {
      result.firstViolation = SeriesRuleAnalysis::FirstViolation{i, SeriesRuleAnalysis::ViolationKind::Point,
                                                                  pointProblem};
    }
    const bool outOfOrder = i > 0 && std::isfinite(point.time) && point.time <= values[i - 1].time;
    if (outOfOrder) {
      ++result.outOfOrder;
      if (!result.firstViolation.has_value())
        result.firstViolation =
            SeriesRuleAnalysis::FirstViolation{i, SeriesRuleAnalysis::ViolationKind::OutOfOrder};
    }
    if (!invalidTime && !invalidValue && !negativeValue) result.repairedRows.push_back(point);
  }

  std::stable_sort(result.repairedRows.begin(), result.repairedRows.end());
  const auto firstDuplicate = std::unique(
      result.repairedRows.begin(), result.repairedRows.end(),
      [](const TimeValue& first, const TimeValue& second) { return first.time == second.time; });
  result.duplicateTimes = static_cast<size_t>(std::distance(firstDuplicate, result.repairedRows.end()));
  result.repairedRows.erase(firstDuplicate, result.repairedRows.end());
  return result;
}

} // namespace

WellStressAssignment::WellSeries::Problem WellStressAssignment::WellSeries::pointProblem(const TimeValue& tv) const {
  if (!std::isfinite(tv.time) || tv.time < 0.0) return Problem::InvalidTime;
  if (!std::isfinite(tv.value)) return Problem::InvalidValue;
  if (!allowNegative && tv.value < 0.0) return Problem::NegativeValue;
  return Problem::None;
}

WellStressAssignment::WellSeries::Problem WellStressAssignment::WellSeries::rowProblem(
    const std::vector<TimeValue>& rows, const TimeValue& point, const size_t replacing) const {
  if (const auto bad = pointProblem(point); bad != Problem::None) return bad;
  for (size_t i = 0; i < rows.size(); ++i)
    if (i != replacing && rows[i].time == point.time) return Problem::DuplicateTime;
  return Problem::None;
}

std::string WellStressAssignment::WellSeries::problem(const std::vector<TimeValue>& values) const {
  const auto analysis = analyzeSeriesRows(*this, values);
  if (!analysis.firstViolation.has_value()) return {};

  const auto at = [this](const char* what, size_t i) {
    return std::string(what) + " in " + name + " series at index " + std::to_string(i);
  };
  if (analysis.firstViolation->kind == SeriesRuleAnalysis::ViolationKind::Point)
    return at(problemText(analysis.firstViolation->pointProblem), analysis.firstViolation->index);
  return std::string(name) + " times must be in ascending order";
}

WellStressAssignment::WellSeries::RepairResult WellStressAssignment::WellSeries::repair(
    const std::vector<TimeValue>& values) const {
  const auto analysis = analyzeSeriesRows(*this, values);
  RepairResult result;
  result.rows = analysis.repairedRows;
  result.invalidRows = analysis.invalidRows;
  result.duplicateTimes = analysis.duplicateTimes;
  return result;
}

std::optional<double> timeAfterLast(const std::vector<TimeValue>& values) {
  if (values.empty()) return 0.0;
  const double lastTime = values.back().time;
  if (!std::isfinite(lastTime)) return std::nullopt;
  double time = lastTime + 1.0;
  if (!(time > lastTime)) time = std::nextafter(lastTime, std::numeric_limits<double>::infinity());
  if (!std::isfinite(time)) return std::nullopt;
  return time;
}

bool WellStressAssignment::injectionWithoutPumping() const {
  return hasInjectionConcentration() && !hasPumping();
}

bool WellStressAssignment::dropInjectionWithoutPumping() {
  if (!injectionWithoutPumping()) return false;
  setInjectionConcentrations({});
  return true;
}

std::string WellStressAssignment::seriesProblem() const {
  for (const auto& s : series()) {
    if (auto problem = s.problem(s.read(*this)); !problem.empty()) return problem;
  }
  if (injectionWithoutPumping()) {
    return kInjectionNeedsPumping;
  }
  return {};
}

WellStressAssignment::EditProblem WellStressAssignment::problemAfterSetting(
    const WellSeries& series, const std::vector<TimeValue>& values) const {
  // Setters normalize time order. Sort finite times here without passing NaNs to a setter's comparator.
  auto sorted = values;
  std::sort(sorted.begin(), sorted.end(), [](const TimeValue& a, const TimeValue& b) {
    return std::isfinite(a.time) && (!std::isfinite(b.time) || a.time < b.time);
  });
  const auto after = analyzeSeriesRows(series, sorted);
  if (after.firstViolation.has_value()) {
    const auto before = analyzeSeriesRows(series, series.read(*this));
    constexpr std::array problems{EditProblem::InvalidTime, EditProblem::InvalidValue, EditProblem::NegativeValue,
                                  EditProblem::OutOfOrder, EditProblem::IncreasedInvalidRows};
    const std::array beforeCounts{before.invalidTimes, before.invalidValues, before.negativeValues, before.outOfOrder,
                                  before.invalidRows + before.duplicateTimes};
    const std::array afterCounts{after.invalidTimes, after.invalidValues, after.negativeValues, after.outOfOrder,
                                 after.invalidRows + after.duplicateTimes};
    for (size_t i = 0; i < afterCounts.size(); ++i)
      if (afterCounts[i] > beforeCounts[i]) return problems[i];
  }
  const bool pumping = series.get == &WellStressAssignment::pumpingRates ? !values.empty() : hasPumping();
  const bool injection = series.get == &WellStressAssignment::injectionConcentrations ? !values.empty() : hasInjectionConcentration();
  if (!injectionWithoutPumping() && injection && !pumping) return EditProblem::InjectionNeedsPumping;
  return EditProblem::None;
}

std::string WellStressAssignment::validationMessage() const {
  if (!hasFunction()) {
    return "Well assignment must have pumping rate or monitoring enabled";
  }
  if (auto bad = seriesProblem(); !bad.empty()) return bad;
  return "Valid";
}

} // namespace Model
