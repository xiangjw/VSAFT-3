#include "StressData.h"
#include <algorithm>

namespace Model {

StressData::StressData() {
    // Create default stress scenario
    Stress defaultStress;
    defaultStress.id = 0;
    defaultStress.name = "Stress01";
    defaultStress.active = true;
    stresses_.push_back(defaultStress);
}

int StressData::addStress(const Stress& stress) {
    Stress newStress = stress;
    newStress.id = nextStressId_++;
    
    // Auto-generate name if empty
    if (newStress.name.empty()) {
        int num = static_cast<int>(stresses_.size()) + 1;
        newStress.name = "Stress" + std::string(num < 10 ? "0" : "") + std::to_string(num);
    }
    
    stresses_.push_back(newStress);
    return newStress.id;
}

void StressData::updateStress(int stressId, const Stress& stress) {
    auto it = findStress(stressId);
    if (it != stresses_.end()) {
        Stress updated = stress;
        updated.id = stressId;  // Preserve ID
        *it = updated;
    }
}

void StressData::removeStress(int stressId) {
    // Don't allow removing last stress
    if (stresses_.size() == 1) return;
    
    stresses_.erase(
        std::remove_if(stresses_.begin(), stresses_.end(),
                      [stressId](const Stress& s) { return s.id == stressId; }),
        stresses_.end()
    );
}

const Stress* StressData::getStress(int stressId) const {
    auto it = findStress(stressId);
    return (it != stresses_.end()) ? &(*it) : nullptr;
}

Stress* StressData::getStress(int stressId) {
    auto it = findStress(stressId);
    return (it != stresses_.end()) ? &(*it) : nullptr;
}

void StressData::moveStress(int stressId, int newPosition) {
    auto it = findStress(stressId);
    if (it == stresses_.end()) return;
    
    newPosition = std::clamp(newPosition, 0, static_cast<int>(stresses_.size()) - 1);
    
    Stress stress = *it;
    stresses_.erase(it);
    stresses_.insert(stresses_.begin() + newPosition, stress);
}

bool StressData::isValid() const {
    for (const auto& stress : stresses_) {
        if (!stress.isValid()) return false;
    }
    return true;
}

std::string StressData::validationMessage() const {
    for (const auto& stress : stresses_) {
        if (!stress.isValid()) {
            return "Stress '" + stress.name + "': " + stress.validationMessage();
        }
    }
    return "Valid";
}

void StressData::clearAll() {
    stresses_.clear();
    
    // Recreate default stress
    Stress defaultStress;
    defaultStress.id = 0;
    defaultStress.name = "Stress01";
    defaultStress.active = true;
    stresses_.push_back(defaultStress);
    
    nextStressId_ = 1;
}

std::vector<Stress>::iterator StressData::findStress(int stressId) {
    return std::find_if(stresses_.begin(), stresses_.end(),
                       [stressId](const Stress& s) { return s.id == stressId; });
}

std::vector<Stress>::const_iterator StressData::findStress(int stressId) const {
    return std::find_if(stresses_.begin(), stresses_.end(),
                       [stressId](const Stress& s) { return s.id == stressId; });
}

} // namespace Model