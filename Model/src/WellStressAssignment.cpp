#include "WellStressAssignment.h"
#include <cmath>
#include <algorithm>

namespace Model {

bool WellStressAssignment::isInjection() const {
  if (!hasPumping())
    return false;

  // Check if any pumping rate is negative (injection)
  return std::any_of(pumpingRates_.begin(), pumpingRates_.end(),
                     [](const TimeValue& tv) { return tv.value < 0.0; });
}

const std::array<WellStressAssignment::Series, 9>& WellStressAssignment::series() {
  using A = WellStressAssignment;
  static const std::array<Series, 9> table{{
      {"Pumping Rates", "m³/day", true, &A::pumpingRates, &A::setPumpingRates},
      {"Injection Concentration", "mg/L", false, &A::injectionConcentrations, &A::setInjectionConcentrations},
      {"Measured Head", "m", true, &A::measuredHeads, &A::setMeasuredHeads},
      {"Measured Flux X", "m³/day", true, &A::measuredFluxX, &A::setMeasuredFluxX},
      {"Measured Flux Y", "m³/day", true, &A::measuredFluxY, &A::setMeasuredFluxY},
      {"Measured Flux Z", "m³/day", true, &A::measuredFluxZ, &A::setMeasuredFluxZ},
      {"Measured Moisture", "-", false, &A::measuredMoisture, &A::setMeasuredMoisture},
      {"Measured Concentration", "mg/L", false, &A::measuredConcentrations, &A::setMeasuredConcentrations},
      {"Measured Concentration Flux", "mg/day", true, &A::measuredConcentrationFlux,
       &A::setMeasuredConcentrationFlux},
  }};
  return table;
}

std::string WellStressAssignment::Series::problem(const std::vector<TimeValue>& values) const {
  for (size_t i = 0; i < values.size(); ++i) {
    const auto& tv = values[i];
    const std::string at = " in " + std::string(name) + " series at index " + std::to_string(i);
    if (!std::isfinite(tv.time) || tv.time < 0.0) return "Invalid time" + at;
    if (!std::isfinite(tv.value)) return "Invalid value" + at;
    if (!allowNegative && tv.value < 0.0) return "Negative value not allowed" + at;
    if (i > 0 && tv.time <= values[i - 1].time) return std::string(name) + " times must be in ascending order";
  }
  return {};
}

std::string WellStressAssignment::seriesProblem() const {
  for (const auto& s : series()) {
    if (auto problem = s.problem((this->*s.get)()); !problem.empty()) return problem;
  }
  return {};
}

std::string WellStressAssignment::validationMessage() const {
  if (!hasFunction()) {
    return "Well assignment must have pumping rate or monitoring enabled";
  }
  if (hasInjectionConcentration() && !hasPumping()) {
    return "Cannot have injection concentration without pumping rates";
  }
  return seriesProblem();
}

} // namespace Model
