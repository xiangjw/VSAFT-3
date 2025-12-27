#include "State.h"
#include <cmath>
#include <sstream>

namespace Model {

double State::Velocity::magnitude() const {
    return std::sqrt(vx * vx + vy * vy + vz * vz);
}

bool State::isValid() const {
    // Check for NaN or infinity in all values
    auto checkValue = [](const std::optional<double>& val) {
        if (!val.has_value()) return true;
        return !std::isnan(*val) && !std::isinf(*val);
    };
    
    if (!checkValue(head_)) return false;
    if (!checkValue(flux_)) return false;
    if (!checkValue(pressureHead_)) return false;
    if (!checkValue(waterContent_)) return false;
    if (!checkValue(concentration_)) return false;
    if (!checkValue(soluteFlux_)) return false;
    
    // Concentration cannot be negative
    if (concentration_.has_value() && *concentration_ < 0) return false;
    
    // Water content must be between 0 and 1 if set
    if (waterContent_.has_value()) {
        if (*waterContent_ < 0 || *waterContent_ > 1) return false;
    }
    
    // Check velocity
    if (velocity_.has_value()) {
        if (std::isnan(velocity_->vx) || std::isinf(velocity_->vx)) return false;
        if (std::isnan(velocity_->vy) || std::isinf(velocity_->vy)) return false;
        if (std::isnan(velocity_->vz) || std::isinf(velocity_->vz)) return false;
    }
    
    return true;
}

std::string State::validationMessage() const {
    if (!isValid()) {
        if (head_.has_value() && (std::isnan(*head_) || std::isinf(*head_))) {
            return "Head contains invalid value (NaN or Inf)";
        }
        if (flux_.has_value() && (std::isnan(*flux_) || std::isinf(*flux_))) {
            return "Flux contains invalid value (NaN or Inf)";
        }
        if (concentration_.has_value() && (std::isnan(*concentration_) || std::isinf(*concentration_))) {
            return "Concentration contains invalid value (NaN or Inf)";
        }
        if (concentration_.has_value() && *concentration_ < 0) {
            return "Concentration cannot be negative";
        }
        if (waterContent_.has_value() && (*waterContent_ < 0 || *waterContent_ > 1)) {
            return "Water content must be between 0 and 1";
        }
        return "State contains invalid values";
    }
    return "Valid";
}

void State::clear() {
    head_.reset();
    flux_.reset();
    pressureHead_.reset();
    waterContent_.reset();
    concentration_.reset();
    soluteFlux_.reset();
    velocity_.reset();
    status_ = Status::Uninitialized;
}

bool State::isEmpty() const {
    return !head_.has_value() &&
           !flux_.has_value() &&
           !pressureHead_.has_value() &&
           !waterContent_.has_value() &&
           !concentration_.has_value() &&
           !soluteFlux_.has_value() &&
           !velocity_.has_value();
}

void State::copyHydraulic(const State& other) {
    head_ = other.head_;
    flux_ = other.flux_;
    pressureHead_ = other.pressureHead_;
    waterContent_ = other.waterContent_;
    velocity_ = other.velocity_;
}

void State::copyTransport(const State& other) {
    concentration_ = other.concentration_;
    soluteFlux_ = other.soluteFlux_;
}

std::string statusToString(State::Status status) {
    switch (status) {
        case State::Status::Uninitialized: return "Uninitialized";
        case State::Status::Initial: return "Initial Condition";
        case State::Status::Converged: return "Converged";
        case State::Status::NotConverged: return "Not Converged";
        case State::Status::BCApplied: return "BC Applied";
        default: return "Unknown";
    }
}

} // namespace Model