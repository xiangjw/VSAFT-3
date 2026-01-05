#pragma once

#include "ModelExport.h"
#include <vector>
#include <string>

namespace Model {

/**
 * @brief Time-value pair for time series data
 */
struct TimeValue {
    double time{0.0};   // Time since start of stress period
    double value{0.0};  // Value at this time
    
    TimeValue() = default;

    TimeValue(double t, double v) : time(t), value(v) {}

    // Enable sorting
    bool operator<(const TimeValue& other) const { return time < other.time; }
};

/**
 * @brief How a well is used in a specific stress period
 * 
 * Well can be:
 * - Pumping/Injection: Has pumping rate time series (positive=extraction, negative=injection)
 *   - For transport: Can have concentration time series for injected fluid
 * - Monitoring: Observes head (and concentration if transport)
 *   - Forward: No measurement data (just marks well as observation point)
 *   - Inverse: Has measured head time series (and concentration if transport)
 * - Both: Has both pumping and monitoring data
 * - Active flag: Can temporarily disable without removing assignment
 */
class MODEL_EXPORT WellStressAssignment {
public:
    WellStressAssignment() = default;
    ~WellStressAssignment() = default;

    // Well reference
    int wellId() const { return wellId_; }
    void setWellId(int id) { wellId_ = id; }

    // Active state (can disable temporarily without removing)
    bool isActive() const { return isActive_; }
    void setActive(bool active) { isActive_ = active; }

    // ========== Pumping/Injection ==========
    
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
    
    // Injection concentration (only if pumping rate < 0 and transport enabled)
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

    // ========== Monitoring ========= =
    
    bool isMonitoring() const { return isMonitoring_; }
    void setMonitoring(bool monitoring) { isMonitoring_ = monitoring; }
    
    // Measured head data (for inverse problems)
    bool hasMeasuredHead() const { return !measuredHeads_.empty(); }
    const std::vector<TimeValue>& measuredHeads() const { return measuredHeads_; }
    void setMeasuredHeads(const std::vector<TimeValue>& heads) { 
      measuredHeads_ = heads; 
      std::sort(measuredHeads_.begin(), measuredHeads_.end());
    }
    void addMeasuredHead(double time, double head) { 
      measuredHeads_.push_back({time, head}); 
      std::sort(measuredHeads_.begin(), measuredHeads_.end());
    }
    void clearMeasuredHeads() { measuredHeads_.clear(); }
    
    // Measured concentration data (for inverse + transport problems)
    bool hasMeasuredConcentration() const { return !measuredConcentrations_.empty(); }
    const std::vector<TimeValue>& measuredConcentrations() const { return measuredConcentrations_; }
    void setMeasuredConcentrations(const std::vector<TimeValue>& concs) { 
      measuredConcentrations_ = concs; 
      std::sort(measuredConcentrations_.begin(), measuredConcentrations_.end());
    }
    void addMeasuredConcentration(double time, double concentration) { 
      measuredConcentrations_.push_back({time, concentration}); 
      std::sort(measuredConcentrations_.begin(), measuredConcentrations_.end());
    }
    void clearMeasuredConcentrations() { measuredConcentrations_.clear(); }

    // ========== Convenience ==========
    
    // Has any function assigned (pumping or monitoring)
    bool hasFunction() const { return hasPumping() || isMonitoring_; }
    
    // Is this an injection well? (has negative pumping rates)
    bool isInjection() const;
    
    // Validation
    bool isValid() const;
    std::string validationMessage() const;

private:
    int wellId_{0};
    bool isActive_{true};  // Can disable temporarily
    
    // Pumping/Injection (positive = extraction, negative = injection)
    // ✅ Initialize with default (0,0) so hasPumping() returns true immediately
    std::vector<TimeValue> pumpingRates_{{0.0, 0.0}};           // Time series of pumping rates (m³/day)
    std::vector<TimeValue> injectionConcentrations_{{0.0, 0.0}}; // Concentration of injected fluid (mg/L) - only if injection
    
    // Monitoring
    bool isMonitoring_{false};
    // ✅ Leave empty by default - measurements may not exist (inverse problems)
    std::vector<TimeValue> measuredHeads_;           // Measured head data (m) - for inverse
    std::vector<TimeValue> measuredConcentrations_;  // Measured concentration (mg/L) - for inverse + transport
};

} // namespace Model