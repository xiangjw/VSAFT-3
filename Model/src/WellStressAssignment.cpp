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

std::string WellStressAssignment::WellSeries::pointProblem(const TimeValue& tv) const {
  if (!std::isfinite(tv.time) || tv.time < 0.0) return "Invalid time";
  if (!std::isfinite(tv.value)) return "Invalid value";
  if (!allowNegative && tv.value < 0.0) return "Negative value not allowed";
  return "";
}

std::string WellStressAssignment::WellSeries::rowProblem(const std::vector<TimeValue>& rows, const TimeValue& point,
                                                         const size_t replacing) const {
  if (auto bad = pointProblem(point); !bad.empty()) return bad;
  for (size_t i = 0; i < rows.size(); ++i)
    if (i != replacing && rows[i].time == point.time) return "Another row already has this time";
  return {};
}

std::string WellStressAssignment::WellSeries::problem(const std::vector<TimeValue>& values) const {
  // The message is built only when a check fails: valid series are the common case and are checked on every save.
  const auto at = [this](const char* what, size_t i) {
    return std::string(what) + " in " + name + " series at index " + std::to_string(i);
  };
  for (size_t i = 0; i < values.size(); ++i) {
    const auto& tv = values[i];
    if (auto bad = pointProblem(tv); !bad.empty()) return at(bad.c_str(), i);
    if (i > 0 && tv.time <= values[i - 1].time) return std::string(name) + " times must be in ascending order";
  }
  return {};
}

size_t WellStressAssignment::WellSeries::repair(std::vector<TimeValue>& values) const {
  const auto before = values.size();
  std::erase_if(values, [this](const TimeValue& tv) { return !pointProblem(tv).empty(); });
  std::stable_sort(values.begin(), values.end());
  values.erase(std::unique(values.begin(), values.end(),
                           [](const TimeValue& a, const TimeValue& b) { return a.time == b.time; }),
               values.end());
  return before - values.size();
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

std::string WellStressAssignment::problemAfterSetting(const WellSeries& series, const std::vector<TimeValue>& values) const {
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
    constexpr std::array messages{"Invalid time", "Invalid value", "Negative value not allowed",
                                  "times must be in ascending order", "the edit would increase the number of invalid rows"};
    for (size_t i = 0; i < after.size(); ++i) {
      if (after[i] > before[i]) return std::string(series.name) + ": " + messages[i];
    }
  }
  const bool pumping = series.get == &WellStressAssignment::pumpingRates ? !values.empty() : hasPumping();
  const bool injection = series.get == &WellStressAssignment::injectionConcentrations ? !values.empty() : hasInjectionConcentration();
  if (!injectionWithoutPumping() && injection && !pumping) return kInjectionNeedsPumping;
  return {};
}

std::string WellStressAssignment::validationMessage() const {
  if (!hasFunction()) {
    return "Well assignment must have pumping rate or monitoring enabled";
  }
  if (auto bad = seriesProblem(); !bad.empty()) return bad;
  return "Valid";
}

} // namespace Model
