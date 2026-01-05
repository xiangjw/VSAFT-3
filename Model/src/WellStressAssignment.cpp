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
    
    // Validate pumping rate time series
    if (hasPumping()) {
        // Check for valid values
        for (const auto& tv : pumpingRates_) {
            if (std::isnan(tv.time) || std::isinf(tv.time) || tv.time < 0.0) {
                return false;
            }
            if (std::isnan(tv.value) || std::isinf(tv.value)) {
                return false;
            }
        }
        
        // Times should be in ascending order
        for (size_t i = 1; i < pumpingRates_.size(); ++i) {
            if (pumpingRates_[i].time <= pumpingRates_[i-1].time) {
                return false;
            }
        }
    }
    
    // Validate injection concentration (should only exist if pumping)
    if (hasInjectionConcentration()) {
        if (!hasPumping()) {
            return false;  // Can't have injection conc without pumping
        }
        
        for (const auto& tv : injectionConcentrations_) {
            if (std::isnan(tv.time) || std::isinf(tv.time) || tv.time < 0.0) {
                return false;
            }
            if (std::isnan(tv.value) || std::isinf(tv.value) || tv.value < 0.0) {
                return false;  // Concentration must be non-negative
            }
        }
        
        // Times should be in ascending order
        for (size_t i = 1; i < injectionConcentrations_.size(); ++i) {
            if (injectionConcentrations_[i].time <= injectionConcentrations_[i-1].time) {
                return false;
            }
        }
    }
    
    // Validate measured head data
    if (hasMeasuredHead()) {
        for (const auto& tv : measuredHeads_) {
            if (std::isnan(tv.time) || std::isinf(tv.time) || tv.time < 0.0) {
                return false;
            }
            if (std::isnan(tv.value) || std::isinf(tv.value)) {
                return false;
            }
        }
        
        for (size_t i = 1; i < measuredHeads_.size(); ++i) {
            if (measuredHeads_[i].time <= measuredHeads_[i-1].time) {
                return false;
            }
        }
    }
    
    // Validate measured concentration data
    if (hasMeasuredConcentration()) {
        for (const auto& tv : measuredConcentrations_) {
            if (std::isnan(tv.time) || std::isinf(tv.time) || tv.time < 0.0) {
                return false;
            }
            if (std::isnan(tv.value) || std::isinf(tv.value) || tv.value < 0.0) {
                return false;
            }
        }
        
        for (size_t i = 1; i < measuredConcentrations_.size(); ++i) {
            if (measuredConcentrations_[i].time <= measuredConcentrations_[i-1].time) {
                return false;
            }
        }
    }
    
    return true;
}

std::string WellStressAssignment::validationMessage() const {
    if (!hasFunction()) {
        return "Well assignment must have pumping rate or monitoring enabled";
    }
    
    // Validate pumping rates
    if (hasPumping()) {
        for (size_t i = 0; i < pumpingRates_.size(); ++i) {
            const auto& tv = pumpingRates_[i];
            if (std::isnan(tv.time) || std::isinf(tv.time) || tv.time < 0.0) {
                return "Invalid time in pumping rate series at index " + std::to_string(i);
            }
            if (std::isnan(tv.value) || std::isinf(tv.value)) {
                return "Invalid pumping rate value at index " + std::to_string(i);
            }
        }
        
        for (size_t i = 1; i < pumpingRates_.size(); ++i) {
            if (pumpingRates_[i].time <= pumpingRates_[i-1].time) {
                return "Pumping rate times must be in ascending order";
            }
        }
    }
    
    // Validate injection concentration
    if (hasInjectionConcentration()) {
        if (!hasPumping()) {
            return "Cannot have injection concentration without pumping rates";
        }
        
        for (size_t i = 0; i < injectionConcentrations_.size(); ++i) {
            const auto& tv = injectionConcentrations_[i];
            if (std::isnan(tv.time) || std::isinf(tv.time) || tv.time < 0.0) {
                return "Invalid time in injection concentration series at index " + std::to_string(i);
            }
            if (std::isnan(tv.value) || std::isinf(tv.value) || tv.value < 0.0) {
                return "Invalid injection concentration value at index " + std::to_string(i);
            }
        }
        
        for (size_t i = 1; i < injectionConcentrations_.size(); ++i) {
            if (injectionConcentrations_[i].time <= injectionConcentrations_[i-1].time) {
                return "Injection concentration times must be in ascending order";
            }
        }
    }
    
    // Validate measured heads
    if (hasMeasuredHead()) {
        for (size_t i = 0; i < measuredHeads_.size(); ++i) {
            const auto& tv = measuredHeads_[i];
            if (std::isnan(tv.time) || std::isinf(tv.time) || tv.time < 0.0) {
                return "Invalid time in measured head series at index " + std::to_string(i);
            }
            if (std::isnan(tv.value) || std::isinf(tv.value)) {
                return "Invalid measured head value at index " + std::to_string(i);
            }
        }
        
        for (size_t i = 1; i < measuredHeads_.size(); ++i) {
            if (measuredHeads_[i].time <= measuredHeads_[i-1].time) {
                return "Measured head times must be in ascending order";
            }
        }
    }
    
    // Validate measured concentrations
    if (hasMeasuredConcentration()) {
        for (size_t i = 0; i < measuredConcentrations_.size(); ++i) {
            const auto& tv = measuredConcentrations_[i];
            if (std::isnan(tv.time) || std::isinf(tv.time) || tv.time < 0.0) {
                return "Invalid time in measured concentration series at index " + std::to_string(i);
            }
            if (std::isnan(tv.value) || std::isinf(tv.value) || tv.value < 0.0) {
                return "Invalid measured concentration value at index " + std::to_string(i);
            }
        }
        
        for (size_t i = 1; i < measuredConcentrations_.size(); ++i) {
            if (measuredConcentrations_[i].time <= measuredConcentrations_[i-1].time) {
                return "Measured concentration times must be in ascending order";
            }
        }
    }
    
    return "Valid";
}

} // namespace Model