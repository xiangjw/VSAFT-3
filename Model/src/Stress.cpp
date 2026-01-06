#include "Stress.h"
#include "WellStressAssignment.h"
#include <algorithm>

namespace Model {

// ========== Stress Implementation ==========

Stress::Stress() = default;

// ========== BC Assignments ==========

void Stress::assignBCToNode(long nodeId, int bcDefinitionId) {
    nodeBCAssignments[nodeId] = bcDefinitionId;
}


void Stress::removeBCFromNode(long nodeId) {
    nodeBCAssignments.erase(nodeId);
}

void Stress::removeBCFromAllNodes(int bcId) {
  // Remove all node assignments for this BC
  for (auto it = nodeBCAssignments.begin(); it != nodeBCAssignments.end();) {
    if (it->second == bcId) {
      it = nodeBCAssignments.erase(it);
    } else {
      ++it;
    }
  }
}

void Stress::clearBCAssignments() {
  nodeBCAssignments.clear();
}

// ========== Well Assignments ==========

void Stress::assignWell(int wellId, const WellStressAssignment& assignment) {
    WellStressAssignment newAssignment = assignment;
    newAssignment.setWellId(wellId);
    wellAssignments[wellId] = newAssignment;
}

void Stress::removeWellAssignment(int wellId) {
  wellAssignments.erase(wellId);
}

void Stress::clearWellAssignments() {
    wellAssignments.clear();
}

WellStressAssignment* Stress::getWellAssignment(int wellId) {
    auto it = wellAssignments.find(wellId);
    return (it != wellAssignments.end()) ? &it->second : nullptr;
}

const WellStressAssignment* Stress::getWellAssignment(int wellId) const {
    auto it = wellAssignments.find(wellId);
    return (it != wellAssignments.end()) ? &it->second : nullptr;
}

bool Stress::hasWell(int wellId) const {
    return wellAssignments.find(wellId) != wellAssignments.end();
}

std::vector<int> Stress::getAssignedWellIds() const {
    std::vector<int> wellIds;
    wellIds.reserve(wellAssignments.size());
    for (const auto& [wellId, _] : wellAssignments) {
        wellIds.push_back(wellId);
    }
    return wellIds;
}

int Stress::pumpingWellCount() const {
    return static_cast<int>(
        std::count_if(wellAssignments.begin(), wellAssignments.end(),
            [](const auto& p) { 
                return p.second.hasPumping(); 
            })
    );
}

int Stress::monitoringWellCount() const {
    return static_cast<int>(
        std::count_if(wellAssignments.begin(), wellAssignments.end(),
            [](const auto& p) { 
                return p.second.isMonitoring(); 
            })
    );
}

int Stress::bothWellCount() const {
    return static_cast<int>(
        std::count_if(wellAssignments.begin(), wellAssignments.end(),
            [](const auto& p) { 
                return p.second.hasPumping() && p.second.isMonitoring(); 
            })
    );
}

// ========== Validation ==========

bool Stress::isValid() const {
    if (name.empty()) {
        return false;
    }
    
       // Validate all well assignments
    for (const auto& [wellId, assignment] : wellAssignments) {
        if (wellId < 0) {
            return false;
        }
        if (!assignment.isValid()) {
            return false;
        }
    }
    
    return true;
}

std::string Stress::validationMessage() const {
    if (name.empty()) {
        return "Stress name cannot be empty";
    }
    
   
    // Validate well assignments
    for (const auto& [wellId, assignment] : wellAssignments) {
        if (wellId < 0) {
            return "Invalid well ID: " + std::to_string(wellId);
        }
        if (!assignment.isValid()) {
            return "Well " + std::to_string(wellId) + ": " + assignment.validationMessage();
        }
    }
    
    return "Valid";
}

} // namespace Model