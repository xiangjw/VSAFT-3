#include "Stress.h"
#include <algorithm>

namespace Model {

// ========== Stress Implementation ==========

Stress::Stress() = default;

void Stress::assignBCToNode(long nodeId, int bcDefinitionId) {
    nodeBCAssignments[nodeId] = bcDefinitionId;
}

void Stress::assignBCToFace(long faceId, int bcDefinitionId) {
    faceBCAssignments[faceId] = bcDefinitionId;
}

void Stress::removeBCFromNode(long nodeId) {
    nodeBCAssignments.erase(nodeId);
}

void Stress::removeBCFromFace(long faceId) {
    faceBCAssignments.erase(faceId);
}

int Stress::getBCForNode(long nodeId) const {
    auto it = nodeBCAssignments.find(nodeId);
    return (it != nodeBCAssignments.end()) ? it->second : -1;
}

int Stress::getBCForFace(long faceId) const {
    auto it = faceBCAssignments.find(faceId);
    return (it != faceBCAssignments.end()) ? it->second : -1;
}

void Stress::setWellAssignment(int wellId, const WellStressAssignment& assignment) {
    WellStressAssignment newAssignment = assignment;
    newAssignment.wellId = wellId;
    wellAssignments[wellId] = newAssignment;
}

const WellStressAssignment* Stress::getWellAssignment(int wellId) const {
    auto it = wellAssignments.find(wellId);
    return (it != wellAssignments.end()) ? &it->second : nullptr;
}

WellStressAssignment* Stress::getWellAssignment(int wellId) {
    auto it = wellAssignments.find(wellId);
    return (it != wellAssignments.end()) ? &it->second : nullptr;
}

void Stress::removeWellAssignment(int wellId) {
    wellAssignments.erase(wellId);
}

bool Stress::hasWell(int wellId) const {
    return wellAssignments.find(wellId) != wellAssignments.end();
}

std::vector<int> Stress::getAssignedWells() const {
    std::vector<int> wells;
    wells.reserve(wellAssignments.size());
    for (const auto& [wellId, _] : wellAssignments) {
        wells.push_back(wellId);
    }
    return wells;
}

int Stress::pumpingWellCount() const {
    return static_cast<int>(
        std::count_if(wellAssignments.begin(), wellAssignments.end(),
                     [](const auto& p) { return p.second.isPumping; })
    );
}

int Stress::monitoringWellCount() const {
    return static_cast<int>(
        std::count_if(wellAssignments.begin(), wellAssignments.end(),
                     [](const auto& p) { return p.second.isMonitoring; })
    );
}

bool Stress::isValid() const {
    if (name.empty()) return false;
    
    // Validate all well assignments have valid well IDs
    for (const auto& [wellId, assignment] : wellAssignments) {
        if (wellId < 0) return false;
        if (!assignment.isActive()) return false;
        
        // If pumping with flow enabled, must have flow data
        if (assignment.isPumping && assignment.hasFlow && assignment.flowData.empty()) {
            return false;
        }
        
        // If pumping with solute enabled, must have solute data
        if (assignment.isPumping && assignment.hasSolute && assignment.soluteData.empty()) {
            return false;
        }
        
        // If monitoring with head enabled, must have head data
        if (assignment.isMonitoring && assignment.hasHead && assignment.headData.empty()) {
            return false;
        }
    }
    
    return true;
}

std::string Stress::validationMessage() const {
    if (name.empty()) return "Stress name cannot be empty";
    
    for (const auto& [wellId, assignment] : wellAssignments) {
        if (wellId < 0) {
            return "Invalid well ID: " + std::to_string(wellId);
        }
        if (!assignment.isActive()) {
            return "Well " + std::to_string(wellId) + " is not active (neither pumping nor monitoring)";
        }
        if (assignment.isPumping && assignment.hasFlow && assignment.flowData.empty()) {
            return "Well " + std::to_string(wellId) + " has flow enabled but no flow data";
        }
        if (assignment.isPumping && assignment.hasSolute && assignment.soluteData.empty()) {
            return "Well " + std::to_string(wellId) + " has solute enabled but no solute data";
        }
        if (assignment.isMonitoring && assignment.hasHead && assignment.headData.empty()) {
            return "Well " + std::to_string(wellId) + " has head monitoring enabled but no head data";
        }
    }
    
    return "Valid";
}

} // namespace Model