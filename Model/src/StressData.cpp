#include "StressData.h"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace Model {

StressData::StressData() {
    // Create default stress scenario
    Stress defaultStress;
    defaultStress.id = 0;
    defaultStress.name = "Stress01";
    defaultStress.active = true;
    stresses_.push_back(defaultStress);
}


void StressData::updateStress(int stressId, const Stress& stress) {
    auto it = findStress(stressId);
    if (it != stresses_.end()) {
        Stress updated = stress;
        updated.id = stressId;  // Preserve ID
        *it = updated;
    }
}

void StressData::removeBCFromAllStresses(int bcId) {
  for (auto& stress : stresses_) {
    stress.removeBCFromAllNodes(bcId);
  }
}

const Stress* StressData::getStress(int stressId) const {
    auto it = findStress(stressId);
    return (it != stresses_.end()) ? &(*it) : nullptr;
}

void StressData::clearAllBCAssignments() {
  for (auto& stress : stresses_) {
    stress.nodeBCAssignments.clear();
  }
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


void StressData::setCurrentStress(int stressId) {
    // Validate that stress exists
    for (const auto& stress : stresses_) {
        if (stress.id == stressId) {
            currentStressId_ = stressId;
            return;
        }
    }
    // If not found, set to -1
    currentStressId_ = -1;
}

const Stress* StressData::getCurrentStress() const {
    if (currentStressId_ == -1) return nullptr;
    
    for (const auto& stress : stresses_) {
        if (stress.id == currentStressId_) {
            return &stress;
        }
    }
    return nullptr;
}

Stress* StressData::getCurrentStress() {
    return const_cast<Stress*>(
        static_cast<const StressData*>(this)->getCurrentStress()
    );
}

std::vector<Stress>::iterator StressData::findStress(int stressId) {
    return std::find_if(stresses_.begin(), stresses_.end(),
                       [stressId](const Stress& s) { return s.id == stressId; });
}

std::vector<Stress>::const_iterator StressData::findStress(int stressId) const {
    return std::find_if(stresses_.begin(), stresses_.end(),
                       [stressId](const Stress& s) { return s.id == stressId; });
}

bool StressData::canRemoveStress(int stressId) const {
  return stresses_.size() > 1;
}

bool StressData::removeStress(int stressId) {
  if (stresses_.size() <= 1) {
    return false;
  }

  auto it =
      std::find_if(stresses_.begin(), stresses_.end(), [stressId](const Model::Stress& s) { return s.id == stressId; });

  if (it == stresses_.end()) {
    return false;
  }

  stresses_.erase(it);

  // If we removed the current stress, select another
  if (currentStressId_ == stressId) {
    if (!stresses_.empty()) {
      currentStressId_ = stresses_[0].id;
    }
  }

  return true;
}

int StressData::addStress(const Stress& stress) {
  Stress newStress = stress;
  newStress.id = nextStressId_++;

  stresses_.push_back(newStress);

  //  If this is the first stress, automatically select it
  if (stresses_.size() == 1) {
    currentStressId_ = newStress.id;
  }

  return newStress.id;
}

void StressData::clearAll() {
  stresses_.clear();
  nextStressId_ = 1;
  currentStressId_ = -1;  //  Reset current stress
}


void StressData::removeWellFromAllStresses(int wellId) {
  for (auto& stress : stresses_) {
    stress.removeWellAssignment(wellId);
  }
}

/* std::string StressData::generateNextStressName() const {
    // Find highest stress number
    int maxNum = 0;
    for (const auto& stress : stresses_) {
        // Extract number from name like "Stress01", "Stress02", etc.
        std::string name = stress.name;
        if (name.find("Stress") == 0) {
            try {
                int num = std::stoi(name.substr(6));  // Skip "Stress"
                maxNum = std::max(maxNum, num);
            } catch (...) {
                // Ignore parse errors
            }
        }
    }
    
    // Generate next name
    std::ostringstream oss;
    oss << "Stress" << std::setfill('0') << std::setw(2) << (maxNum + 1);
    return oss.str();
}*/
} // namespace Model