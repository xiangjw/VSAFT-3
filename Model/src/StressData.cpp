#include "StressData.h"
#include <algorithm>

namespace Model {

StressData::StressData() = default;

void StressData::setStressForWell(int wellId, const Stress& stress) {
    Stress newStress = stress;
    newStress.setWellId(wellId);
    stresses_[wellId] = newStress;
}

const Stress* StressData::getStressForWell(int wellId) const {
    auto it = stresses_.find(wellId);
    return (it != stresses_.end()) ? &it->second : nullptr;
}

Stress* StressData::getStressForWell(int wellId) {
    auto it = stresses_.find(wellId);
    return (it != stresses_.end()) ? &it->second : nullptr;
}

void StressData::removeStressForWell(int wellId) {
    stresses_.erase(wellId);
}

std::vector<const Stress*> StressData::getAllActiveStresses() const {
    std::vector<const Stress*> result;
    for (const auto& [wellId, stress] : stresses_) {
        if (stress.isActive()) {
            result.push_back(&stress);
        }
    }
    return result;
}

std::vector<const Stress*> StressData::getPumpingStresses() const {
    std::vector<const Stress*> result;
    for (const auto& [wellId, stress] : stresses_) {
        if (stress.isPumping()) {
            result.push_back(&stress);
        }
    }
    return result;
}

std::vector<const Stress*> StressData::getMonitoringStresses() const {
    std::vector<const Stress*> result;
    for (const auto& [wellId, stress] : stresses_) {
        if (stress.isMonitoring()) {
            result.push_back(&stress);
        }
    }
    return result;
}

int StressData::getActiveStressCount() const {
    return static_cast<int>(
        std::count_if(stresses_.begin(), stresses_.end(),
                     [](const auto& p) { return p.second.isActive(); })
    );
}

int StressData::getPumpingWellCount() const {
    return static_cast<int>(
        std::count_if(stresses_.begin(), stresses_.end(),
                     [](const auto& p) { return p.second.isPumping(); })
    );
}

int StressData::getMonitoringWellCount() const {
    return static_cast<int>(
        std::count_if(stresses_.begin(), stresses_.end(),
                     [](const auto& p) { return p.second.isMonitoring(); })
    );
}

bool StressData::isValid() const {
    for (const auto& [wellId, stress] : stresses_) {
        if (!stress.isValid()) {
            return false;
        }
    }
    return true;
}

std::string StressData::validationMessage() const {
    for (const auto& [wellId, stress] : stresses_) {
        if (!stress.isValid()) {
            return "Stress for well ID " + std::to_string(wellId) + ": " + 
                   stress.validationMessage();
        }
    }
    return "Valid";
}

void StressData::clearAll() {
    stresses_.clear();
}

} // namespace Model