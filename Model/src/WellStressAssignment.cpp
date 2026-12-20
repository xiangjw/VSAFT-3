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
  // The message is built only when a check fails: valid series are the common case and are checked on every save.
  const auto at = [this](const char* what, size_t i) {
    return std::string(what) + " in " + name + " series at index " + std::to_string(i);
  };
  for (size_t i = 0; i < values.size(); ++i) {
    const auto& tv = values[i];
    if (const auto bad = pointProblem(tv); bad != WellSeries::Problem::None)
      return at(problemText(bad), i);
    if (i > 0 && tv.time <= values[i - 1].time) return std::string(name) + " times must be in ascending order";
  }
  return {};
}

WellStressAssignment::WellSeries::RepairResult WellStressAssignment::WellSeries::repair(
    const std::vector<TimeValue>& values) const {
  RepairResult result;
  result.rows.reserve(values.size());
  for (const auto& point : values) {
    if (pointProblem(point) == Problem::None) {
      result.rows.push_back(point);
    } else {
      ++result.invalidRows;
    }
  }

  std::stable_sort(result.rows.begin(), result.rows.end());
  const auto firstDuplicate = std::unique(
      result.rows.begin(), result.rows.end(),
      [](const TimeValue& first, const TimeValue& second) { return first.time == second.time; });
  result.duplicateTimes = static_cast<size_t>(std::distance(firstDuplicate, result.rows.end()));
  result.rows.erase(firstDuplicate, result.rows.end());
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
  if (const auto bad = series.problem(sorted); !bad.empty()) {
    // Track invalid rows as well as each violation. A row can fail more than one rule.
    const auto violations = [&series](const std::vector<TimeValue>& points) {
      std::array<size_t, 5> counts{};
      double lastValidTime = -1.0; // valid times are nonnegative
      for (size_t i = 0; i < points.size(); ++i) {
        const auto& p = points[i];
        const bool invalidTime = !std::isfinite(p.time) || p.time < 0.0;
        const bool invalidValue = !std::isfinite(p.value);
        const bool negativeValue = !series.allowNegative && !invalidValue && p.value < 0.0;
        const bool outOfOrder = i > 0 && std::isfinite(p.time) && p.time <= points[i - 1].time;
        counts[0] += invalidTime;
        counts[1] += invalidValue;
        counts[2] += negativeValue;
        counts[3] += outOfOrder;
        // Count rows repair would drop: repeated times among otherwise valid points.
        if (invalidTime || invalidValue || negativeValue || p.time == lastValidTime) {
          ++counts[4];
        } else {
          lastValidTime = p.time;
        }
      }
      return counts;
    };
    const auto before = violations(series.read(*this));
    const auto after = violations(sorted);
    constexpr std::array problems{EditProblem::InvalidTime, EditProblem::InvalidValue, EditProblem::NegativeValue,
                                  EditProblem::OutOfOrder, EditProblem::IncreasedInvalidRows};
    for (size_t i = 0; i < after.size(); ++i)
      if (after[i] > before[i]) return problems[i];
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
