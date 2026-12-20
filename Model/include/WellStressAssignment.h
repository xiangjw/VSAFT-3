#pragma once

#include "ModelExport.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>
#include <string>

namespace Model {

/**
 * @brief Time-value pair for time series data
 */
struct TimeValue {
  bool operator==(const TimeValue&) const = default;
  double time{0.0}; // Time since start of stress period
  double value{0.0}; // Value at this time

  TimeValue() = default;

  TimeValue(const double t, const double v) : time(t), value(v) {}

  // Keep invalid NaN times after numeric times so sorting is safe and validation can still report them.
  bool operator<(const TimeValue& other) const {
    if (std::isnan(other.time)) return !std::isnan(time);
    return time < other.time;
  }
};

// The time to add after the last point of `values` (time 0 when empty): one unit later, or the next
// representable time when that does not advance. Empty when no later finite time exists, including when
// the last time is not finite.
MODEL_EXPORT std::optional<double> timeAfterLast(const std::vector<TimeValue>& values);

/**
 * @brief How a well is used in a specific stress period
 * 
 * Well can be:
 * - Pumping/Injection: Has pumping rate time series (negative=extraction, positive=injection)
 *   - For transport: Can have concentration time series for injected fluid
 * - Monitoring: Observes multiple variables depending on simulation type
 *   - Flow-related: head, flux_x, flux_y, flux_z, moisture
 *   - Transport-related: concentration, concentration_flux
 *   - Forward: No measurement data (just marks well as observation point)
 *   - Inverse: Has measured data time series
 * - Both: Has both pumping and monitoring data
 * - Active flag: Can temporarily disable without removing assignment
 */
class MODEL_EXPORT WellStressAssignment {
public:
  bool operator==(const WellStressAssignment&) const = default;
  WellStressAssignment() = default;
  ~WellStressAssignment() = default;

  // Well reference
  int wellId() const { return wellId_; }
  void setWellId(const int id) { wellId_ = id; }

  // Active state (can disable temporarily without removing)
  bool isActive() const { return isActive_; }
  void setActive(const bool active) { isActive_ = active; }

  // ========== Pumping/Injection ========= =

  bool hasPumping() const { return !pumpingRates_.empty(); }

  const std::vector<TimeValue>& pumpingRates() const { return pumpingRates_; }

  void setPumpingRates(const std::vector<TimeValue>& rates) {
    pumpingRates_ = rates;
    std::sort(pumpingRates_.begin(), pumpingRates_.end());
  }

  void addPumpingRate(double time, double rate) {
    pumpingRates_.push_back({time, rate});
    std::sort(pumpingRates_.begin(), pumpingRates_.end());
  }

  void clearPumping() {
    pumpingRates_.clear();
    injectionConcentrations_.clear();
  }

  // Initialize pumping with default zero rate
  void enablePumping() {
    if (pumpingRates_.empty()) {
      pumpingRates_.push_back({0.0, 0.0});
    }
  }

  // Injection concentration (only if pumping rate > 0 and transport enabled)
  bool hasInjectionConcentration() const { return !injectionConcentrations_.empty(); }
  const std::vector<TimeValue>& injectionConcentrations() const { return injectionConcentrations_; }

  void setInjectionConcentrations(const std::vector<TimeValue>& concs) {
    injectionConcentrations_ = concs;
    std::sort(injectionConcentrations_.begin(), injectionConcentrations_.end());
  }

  void addInjectionConcentration(double time, double concentration) {
    injectionConcentrations_.push_back({time, concentration});
    std::sort(injectionConcentrations_.begin(), injectionConcentrations_.end());
  }

  void clearInjectionConcentration() { injectionConcentrations_.clear(); }

  // Initialize injection concentration with default zero
  void enableInjectionConcentration() {
    if (injectionConcentrations_.empty()) {
      injectionConcentrations_.push_back({0.0, 0.0});
    }
  }

  // ========== Monitoring/Observation ========= =

  bool isMonitoring() const { return isMonitoring_; }
  void setMonitoring(const bool monitoring) { isMonitoring_ = monitoring; }

  // ========== Flow-Related Measurements (for inverse problems) ========= =

  // Measured head data (m)
  bool hasMeasuredHead() const { return !measuredHeads_.empty(); }
  const std::vector<TimeValue>& measuredHeads() const { return measuredHeads_; }

  void setMeasuredHeads(const std::vector<TimeValue>& heads) {
    measuredHeads_ = heads;
    std::sort(measuredHeads_.begin(), measuredHeads_.end());
  }

  void clearMeasuredHeads() { measuredHeads_.clear(); }

  // Measured flux in X direction (m³/day or m/day)
  bool hasMeasuredFluxX() const { return !measuredFluxX_.empty(); }
  const std::vector<TimeValue>& measuredFluxX() const { return measuredFluxX_; }

  void setMeasuredFluxX(const std::vector<TimeValue>& flux) {
    measuredFluxX_ = flux;
    std::sort(measuredFluxX_.begin(), measuredFluxX_.end());
  }

  void clearMeasuredFluxX() { measuredFluxX_.clear(); }

  // Measured flux in Y direction (m³/day or m/day)
  bool hasMeasuredFluxY() const { return !measuredFluxY_.empty(); }
  const std::vector<TimeValue>& measuredFluxY() const { return measuredFluxY_; }

  void setMeasuredFluxY(const std::vector<TimeValue>& flux) {
    measuredFluxY_ = flux;
    std::sort(measuredFluxY_.begin(), measuredFluxY_.end());
  }

  void clearMeasuredFluxY() { measuredFluxY_.clear(); }

  // Measured flux in Z direction (m³/day or m/day)
  bool hasMeasuredFluxZ() const { return !measuredFluxZ_.empty(); }
  const std::vector<TimeValue>& measuredFluxZ() const { return measuredFluxZ_; }

  void setMeasuredFluxZ(const std::vector<TimeValue>& flux) {
    measuredFluxZ_ = flux;
    std::sort(measuredFluxZ_.begin(), measuredFluxZ_.end());
  }

  void clearMeasuredFluxZ() { measuredFluxZ_.clear(); }

  // Measured moisture content (-)
  bool hasMeasuredMoisture() const { return !measuredMoisture_.empty(); }
  const std::vector<TimeValue>& measuredMoisture() const { return measuredMoisture_; }

  void setMeasuredMoisture(const std::vector<TimeValue>& moisture) {
    measuredMoisture_ = moisture;
    std::sort(measuredMoisture_.begin(), measuredMoisture_.end());
  }

  void clearMeasuredMoisture() { measuredMoisture_.clear(); }

  // ========== Transport-Related Measurements (for inverse + transport problems) ========= =

  // Measured concentration (mg/L)
  bool hasMeasuredConcentration() const { return !measuredConcentrations_.empty(); }
  const std::vector<TimeValue>& measuredConcentrations() const { return measuredConcentrations_; }

  void setMeasuredConcentrations(const std::vector<TimeValue>& concs) {
    measuredConcentrations_ = concs;
    std::sort(measuredConcentrations_.begin(), measuredConcentrations_.end());
  }

  void clearMeasuredConcentrations() { measuredConcentrations_.clear(); }

  // Measured concentration flux (mg/day or mg/m²/day)
  bool hasMeasuredConcentrationFlux() const { return !measuredConcentrationFlux_.empty(); }
  const std::vector<TimeValue>& measuredConcentrationFlux() const { return measuredConcentrationFlux_; }

  void setMeasuredConcentrationFlux(const std::vector<TimeValue>& flux) {
    measuredConcentrationFlux_ = flux;
    std::sort(measuredConcentrationFlux_.begin(), measuredConcentrationFlux_.end());
  }

  void clearMeasuredConcentrationFlux() { measuredConcentrationFlux_.clear(); }

  // ========== Convenience ==========

  // Has any function assigned (pumping or monitoring)
  bool hasFunction() const { return hasPumping() || isMonitoring_; }

  // The role this well plays in its stress. None unless it is active and pumps and/or monitors.
  enum class Role { None, Pumping, Monitoring, Both };
  Role activeRole() const {
    if (!isActive_ || !hasFunction()) return Role::None;
    if (hasPumping() && isMonitoring_) return Role::Both;
    return hasPumping() ? Role::Pumping : Role::Monitoring;
  }

  // Has any flow-related measurements
  bool hasFlowMeasurements() const {
    return hasMeasuredHead() || hasMeasuredFluxX() || hasMeasuredFluxY() ||
           hasMeasuredFluxZ() || hasMeasuredMoisture();
  }

  // Has any transport-related measurements
  bool hasTransportMeasurements() const {
    return hasMeasuredConcentration() || hasMeasuredConcentrationFlux();
  }

  // Is this an injection well? (has negative pumping rates)
  bool isInjection() const;

  // ========== Well series (GLOSSARY: Well series) ==========

  // One of the nine time series, in saved order: label, unit, whether values may be negative, and its accessors.
  struct MODEL_EXPORT WellSeries {
    enum class Role { Pumping, Monitoring };

    const char* name;
    const char* unit;
    bool allowNegative;
    Role role;
    bool requiresTransport;
    const std::vector<TimeValue>& (WellStressAssignment::*get)() const;
    void (WellStressAssignment::*set)(const std::vector<TimeValue>&);
    const std::vector<TimeValue>& read(const WellStressAssignment& a) const { return (a.*get)(); }
    void write(WellStressAssignment& a, const std::vector<TimeValue>& values) const { (a.*set)(values); }
    enum class Problem { None, InvalidTime, InvalidValue, NegativeValue, DuplicateTime };
    // The rule for one point (finite time >= 0, finite value, >= 0 unless allowed).
    Problem pointProblem(const TimeValue& point) const;
    // The rule for `point` as a row among `rows`: pointProblem, plus one row per time. `replacing` is the index of
    // the row being edited (ignored for the clash check), or kNewRow for a new row.
    static constexpr size_t kNewRow = static_cast<size_t>(-1);
    Problem rowProblem(const std::vector<TimeValue>& rows, const TimeValue& point, size_t replacing = kNewRow) const;
    // Empty when `values` keeps the rule: finite times >= 0, strictly ascending; finite values, >= 0 unless allowed.
    std::string problem(const std::vector<TimeValue>& values) const;
    struct RepairResult {
      std::vector<TimeValue> rows;
      size_t invalidRows{0};
      size_t duplicateTimes{0};
      size_t dropped() const { return invalidRows + duplicateTimes; }
    };
    // Applies the bulk rule: leaves out invalid points and repeated times (the first stays), then sorts by time.
    // Interactive adapters use rowProblem for immediate rejection; bulk adapters use this result to report outcomes.
    RepairResult repair(const std::vector<TimeValue>& values) const;
  };
  enum class EditProblem {
    None,
    InvalidTime,
    InvalidValue,
    NegativeValue,
    OutOfOrder,
    IncreasedInvalidRows,
    InjectionNeedsPumping
  };
  using SeriesTable = std::array<WellSeries, 9>;  // every Well series, in editor order
  static const SeriesTable& series();

  // The first Well series problem (or injection without pumping), empty when none. A loaded project must pass this.
  std::string seriesProblem() const;

  // The problem that writing `values` to `series` would create. A problem the well already has is not reported,
  // so an edit that does not worsen the well is never blocked.
  EditProblem problemAfterSetting(const WellSeries& series, const std::vector<TimeValue>& values) const;

  // Earlier builds could save injection concentration without pumping rates. Removes that series and returns true
  // when it did so; the load uses this to keep the well and say what was dropped.
  bool dropInjectionWithoutPumping();

  // Validation: seriesProblem() plus the requirement of a function (pumping or monitoring).
  bool isValid() const { return hasFunction() && seriesProblem().empty(); }
  std::string validationMessage() const; // "Valid", as in every Model class, or the first problem

private:
  bool injectionWithoutPumping() const;
  int wellId_{0};
  bool isActive_{true}; // Can disable temporarily

  // Pumping/Injection (negative = extraction, positive = injection)
  // ✅ START EMPTY - user must explicitly enable pumping
  std::vector<TimeValue> pumpingRates_; // Time series of pumping rates (m³/day)
  std::vector<TimeValue> injectionConcentrations_; // Concentration of injected fluid (mg/L) - only if injection

  // Monitoring
  bool isMonitoring_{false};

  // Flow-related measurements (for inverse problems)
  std::vector<TimeValue> measuredHeads_; // Measured head (m)
  std::vector<TimeValue> measuredFluxX_; // Measured flux in X direction
  std::vector<TimeValue> measuredFluxY_; // Measured flux in Y direction
  std::vector<TimeValue> measuredFluxZ_; // Measured flux in Z direction
  std::vector<TimeValue> measuredMoisture_; // Measured moisture content

  // Transport-related measurements (for inverse + transport problems)
  std::vector<TimeValue> measuredConcentrations_; // Measured concentration (mg/L)
  std::vector<TimeValue> measuredConcentrationFlux_; // Measured concentration flux
};

} // namespace Model
