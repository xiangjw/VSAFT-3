#include "WellStressAssignment.h"
#include <cmath>
#include <algorithm>

namespace Model {

bool WellStressAssignment::isInjection() const {
    if (!hasPumping()) return false;
    
    // Check if any pumping rate is negative (injection)
    return std::any_of(pumpingRates_.begin(), pumpingRates_.end(),
        [](const TimeValue& tv) { return tv.value < 0.0; });
}

bool WellStressAssignment::isValid() const {
    // Must have at least one function (pumping OR monitoring)
    if (!hasFunction()) {
        return false;
    }
    
    // Helper lambda to validate time series
    auto validateTimeSeries = [](const std::vector<TimeValue>& series, bool allowNegative = true) -> bool {
        for (const auto& tv : series) {
            if (std::isnan(tv.time) || std::isinf(tv.time) || tv.time < 0.0) {
                return false;
            }
            if (std::isnan(tv.value) || std::isinf(tv.value)) {
                return false;
            }
            if (!allowNegative && tv.value < 0.0) {
                return false;
            }
        }
        
        // Times should be in ascending order
        for (size_t i = 1; i < series.size(); ++i) {
            if (series[i].time <= series[i-1].time) {
                return false;
            }
        }
        return true;
    };
    
    // Validate all time series
    if (hasPumping() && !validateTimeSeries(pumpingRates_)) return false;
    if (hasInjectionConcentration() && !validateTimeSeries(injectionConcentrations_, false)) return false;
    if (hasMeasuredHead() && !validateTimeSeries(measuredHeads_)) return false;
    if (hasMeasuredFluxX() && !validateTimeSeries(measuredFluxX_)) return false;
    if (hasMeasuredFluxY() && !validateTimeSeries(measuredFluxY_)) return false;
    if (hasMeasuredFluxZ() && !validateTimeSeries(measuredFluxZ_)) return false;
    if (hasMeasuredMoisture() && !validateTimeSeries(measuredMoisture_, false)) return false;
    if (hasMeasuredConcentration() && !validateTimeSeries(measuredConcentrations_, false)) return false;
    if (hasMeasuredConcentrationFlux() && !validateTimeSeries(measuredConcentrationFlux_)) return false;
    
    // Injection concentration should only exist if pumping
    if (hasInjectionConcentration() && !hasPumping()) {
        return false;
    }
    
    return true;
}

std::string WellStressAssignment::validationMessage() const {
    if (!hasFunction()) {
        return "Well assignment must have pumping rate or monitoring enabled";
    }
    
    // Helper lambda to validate and report time series errors
    auto validateTimeSeries = [](const std::vector<TimeValue>& series, const std::string& name, 
                                   bool allowNegative = true) -> std::string {
        for (size_t i = 0; i < series.size(); ++i) {
            const auto& tv = series[i];
            if (std::isnan(tv.time) || std::isinf(tv.time) || tv.time < 0.0) {
                return "Invalid time in " + name + " series at index " + std::to_string(i);
            }
            if (std::isnan(tv.value) || std::isinf(tv.value)) {
                return "Invalid value in " + name + " series at index " + std::to_string(i);
            }
            if (!allowNegative && tv.value < 0.0) {
                return "Negative value not allowed in " + name + " series at index " + std::to_string(i);
            }
        }
        
        for (size_t i = 1; i < series.size(); ++i) {
            if (series[i].time <= series[i-1].time) {
                return name + " times must be in ascending order";
            }
        }
        return "";
    };
    
    // Validate all time series
    std::string error;
    
    if (hasPumping()) {
        error = validateTimeSeries(pumpingRates_, "pumping rate");
        if (!error.empty()) return error;
    }
    
    if (hasInjectionConcentration()) {
        if (!hasPumping()) {
            return "Cannot have injection concentration without pumping rates";
        }
        error = validateTimeSeries(injectionConcentrations_, "injection concentration", false);
        if (!error.empty()) return error;
    }
    
    if (hasMeasuredHead()) {
        error = validateTimeSeries(measuredHeads_, "measured head");
        if (!error.empty()) return error;
    }
    
    if (hasMeasuredFluxX()) {
        error = validateTimeSeries(measuredFluxX_, "measured flux X");
        if (!error.empty()) return error;
    }
    
    if (hasMeasuredFluxY()) {
        error = validateTimeSeries(measuredFluxY_, "measured flux Y");
        if (!error.empty()) return error;
    }
    
    if (hasMeasuredFluxZ()) {
        error = validateTimeSeries(measuredFluxZ_, "measured flux Z");
        if (!error.empty()) return error;
    }
    
    if (hasMeasuredMoisture()) {
        error = validateTimeSeries(measuredMoisture_, "measured moisture", false);
        if (!error.empty()) return error;
    }
    
    if (hasMeasuredConcentration()) {
        error = validateTimeSeries(measuredConcentrations_, "measured concentration", false);
        if (!error.empty()) return error;
    }
    
    if (hasMeasuredConcentrationFlux()) {
        error = validateTimeSeries(measuredConcentrationFlux_, "measured concentration flux");
        if (!error.empty()) return error;
    }
    
    return "Valid";
}

} // namespace Model