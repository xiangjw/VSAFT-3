#include "Stress.h"
#include <algorithm>
#include <cmath>

namespace Model {

// ========== Stress ==========

double Stress::getWellRate(int wellId) const {
    auto it = wellRates.find(wellId);
    return (it != wellRates.end()) ? it->second : 0.0;
}

int Stress::pumpingWellCount() const {
    return std::count_if(wellRates.begin(), wellRates.end(),
        [](const auto& p) { return p.second != 0.0; });
}

int Stress::monitoringWellCount() const {
    return std::count_if(wellRates.begin(), wellRates.end(),
        [](const auto& p) { return p.second == 0.0; });
}

bool Stress::isValid() const {
    if (duration <= 0.0) return false;
    if (std::isnan(duration) || std::isinf(duration)) return false;
    
    for (const auto& [_, rate] : wellRates) {
        if (std::isnan(rate) || std::isinf(rate)) return false;
    }
    
    return true;
}

std::string Stress::validationMessage() const {
    if (duration <= 0.0) return "Duration must be positive";
    if (std::isnan(duration) || std::isinf(duration)) return "Invalid duration";
    
    for (const auto& [wellId, rate] : wellRates) {
        if (std::isnan(rate) || std::isinf(rate)) {
            return "Invalid rate for well " + std::to_string(wellId);
        }
    }
    
    return "Valid";
}

// ========== StressData ==========

// CRITICAL: Explicit constructor implementation with body
StressData::StressData() 
    : stresses_()
    , nextId_(1)
{
    // Explicit empty body - this forces proper DLL export
}

int StressData::addStress(const Stress& stress) {
    Stress newStress = stress;
    newStress.id = nextId_++;
    stresses_.push_back(newStress);
    return newStress.id;
}

void StressData::updateStress(int stressId, const Stress& stress) {
    auto it = find(stressId);
    if (it != stresses_.end()) {
        Stress updated = stress;
        updated.id = stressId;
        *it = updated;
    }
}

void StressData::removeStress(int stressId) {
    stresses_.erase(
        std::remove_if(stresses_.begin(), stresses_.end(),
            [stressId](const Stress& s) { return s.id == stressId; }),
        stresses_.end());
}

const Stress* StressData::getStress(int stressId) const {
    auto it = find(stressId);
    return (it != stresses_.end()) ? &(*it) : nullptr;
}

Stress* StressData::getStress(int stressId) {
    auto it = find(stressId);
    return (it != stresses_.end()) ? &(*it) : nullptr;
}

void StressData::moveStress(int stressId, int newPosition) {
    auto it = find(stressId);
    if (it == stresses_.end()) return;
    
    newPosition = std::clamp(newPosition, 0, static_cast<int>(stresses_.size()) - 1);
    
    Stress stress = *it;
    stresses_.erase(it);
    stresses_.insert(stresses_.begin() + newPosition, stress);
}

double StressData::totalDuration() const {
    double total = 0.0;
    for (const auto& stress : stresses_) {
        if (stress.active) {
            total += stress.duration;
        }
    }
    return total;
}

std::vector<Stress>::iterator StressData::find(int id) {
    return std::find_if(stresses_.begin(), stresses_.end(),
        [id](const Stress& s) { return s.id == id; });
}

std::vector<Stress>::const_iterator StressData::find(int id) const {
    return std::find_if(stresses_.begin(), stresses_.end(),
        [id](const Stress& s) { return s.id == id; });
}

} // namespace Model