#include "Stress.h"
#include <algorithm>
#include <cmath>

namespace Model {

// ========== Stress Implementation ==========

Stress::Stress() = default;

Stress::~Stress() = default;

Stress::Stress(const Stress&) = default;

Stress& Stress::operator=(const Stress&) = default;

Stress::Stress(Stress&&) noexcept = default;

Stress& Stress::operator=(Stress&&) noexcept = default;

bool Stress::isValid() const {
    if (wellId_ < 0) {
        return false;
    }
    
    // Must be either pumping or monitoring (or both)
    if (!isPumping_ && !isMonitoring_) {
        return false;
    }
    
    // If pumping is enabled and flow is enabled, must have flow data
    if (isPumping_ && hasFlow_ && flowData_.empty()) {
        return false;
    }
    
    // If pumping is enabled and solute is enabled, must have solute data
    if (isPumping_ && hasSolute_ && soluteData_.empty()) {
        return false;
    }
    
    // If monitoring is enabled and head is enabled, must have head data
    if (isMonitoring_ && hasHead_ && headData_.empty()) {
        return false;
    }
    
    // If monitoring is enabled and concentration is enabled, must have concentration data
    if (isMonitoring_ && hasConcentration_ && concentrationData_.empty()) {
        return false;
    }
    
    // If monitoring is enabled and moisture is enabled, must have moisture data
    if (isMonitoring_ && hasMoisture_ && moistureData_.empty()) {
        return false;
    }
    
    return true;
}

std::string Stress::validationMessage() const {
    if (wellId_ < 0) {
        return "Invalid well ID";
    }
    
    if (!isPumping_ && !isMonitoring_) {
        return "Well must be either pumping or monitoring";
    }
    
    if (isPumping_ && hasFlow_ && flowData_.empty()) {
        return "Flow is enabled but no flow data provided";
    }
    
    if (isPumping_ && hasSolute_ && soluteData_.empty()) {
        return "Solute is enabled but no solute data provided";
    }
    
    if (isMonitoring_ && hasHead_ && headData_.empty()) {
        return "Head monitoring is enabled but no head data provided";
    }
    
    if (isMonitoring_ && hasConcentration_ && concentrationData_.empty()) {
        return "Concentration monitoring is enabled but no concentration data provided";
    }
    
    if (isMonitoring_ && hasMoisture_ && moistureData_.empty()) {
        return "Moisture monitoring is enabled but no moisture data provided";
    }
    
    return "Valid";
}

} // namespace Model