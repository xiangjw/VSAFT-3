#include "BoundaryConditionData.h"
#include <algorithm>
#include <cmath>

namespace Model {

// ========== BoundaryConditionDefinition Implementation ==========

BoundaryConditionDefinition::BoundaryConditionDefinition() = default;

BoundaryConditionDefinition::~BoundaryConditionDefinition() = default;

BoundaryConditionDefinition::BoundaryConditionDefinition(const BoundaryConditionDefinition&) = default;

BoundaryConditionDefinition& BoundaryConditionDefinition::operator=(const BoundaryConditionDefinition&) = default;

BoundaryConditionDefinition::BoundaryConditionDefinition(BoundaryConditionDefinition&&) noexcept = default;

BoundaryConditionDefinition& BoundaryConditionDefinition::operator=(BoundaryConditionDefinition&&) noexcept = default;

bool BoundaryConditionDefinition::isValid() const {
    if (name.empty()) {
        return false;
    }
    
    // For time-dependent BCs, must have at least one time-value pair
    if ((type == BCType::TimeDependentHead || type == BCType::TimeDependentFlux) &&
        timeValues.empty()) {
        return false;
    }
    
    return true;
}

std::string BoundaryConditionDefinition::validationMessage() const {
    if (name.empty()) {
        return "BC name cannot be empty";
    }
    
    if ((type == BCType::TimeDependentHead || type == BCType::TimeDependentFlux) &&
        timeValues.empty()) {
        return "Time-dependent BC must have at least one time-value pair";
    }
    
    return "Valid";
}

double BoundaryConditionDefinition::getValueAtTime(double time) const {
    // For constant BCs, return constant value
    if (type == BCType::ConstantHead || type == BCType::ConstantFlux || 
        type == BCType::Well || type == BCType::NoFlow) {
        return constantValue;
    }
    
    // For time-dependent BCs, interpolate
    if (timeValues.empty()) {
        return 0.0;
    }
    
    // Find bounding time values
    auto upper = timeValues.lower_bound(time);
    
    // If time is before first entry, use first value
    if (upper == timeValues.begin()) {
        return upper->second;
    }
    
    // If time is after last entry, use last value
    if (upper == timeValues.end()) {
        return timeValues.rbegin()->second;
    }
    
    // Interpolate between two values
    auto lower = std::prev(upper);
    double t0 = lower->first;
    double t1 = upper->first;
    double v0 = lower->second;
    double v1 = upper->second;
    
    // Linear interpolation
    double fraction = (time - t0) / (t1 - t0);
    return v0 + fraction * (v1 - v0);
}

// ========== BoundaryConditionAssignment Implementation ==========

bool BoundaryConditionAssignment::isValid() const {
    return bcDefinitionId >= 0 && !entityIds.empty();
}

// ========== BoundaryConditionData Implementation ==========

BoundaryConditionData::BoundaryConditionData() {
    // Create default no-flow BC definition
    BoundaryConditionDefinition defaultBC;
    defaultBC.id = 0;
    defaultBC.name = "No Flow (Default)";
    defaultBC.type = BCType::NoFlow;
    defaultBC.constantValue = 0.0;
    defaultBC.color = QColor(180, 180, 180);
    bcDefinitions_.push_back(defaultBC);
}

int BoundaryConditionData::addBCDefinition(const BoundaryConditionDefinition& bcDef) {
    BoundaryConditionDefinition newDef = bcDef;
    newDef.id = nextBCDefinitionId_++;
    bcDefinitions_.push_back(newDef);
    return newDef.id;
}

void BoundaryConditionData::updateBCDefinition(int id, const BoundaryConditionDefinition& bcDef) {
    auto it = findBCDefinition(id);
    if (it != bcDefinitions_.end()) {
        BoundaryConditionDefinition updated = bcDef;
        updated.id = id;  // Preserve ID
        *it = updated;
    }
}

void BoundaryConditionData::removeBCDefinition(int id) {
    // Don't allow removing default BC (id = 0)
    if (id == 0) return;
    
    // Remove all assignments using this BC
    for (auto it = faceAssignments_.begin(); it != faceAssignments_.end();) {
        if (it->second == id) {
            it = faceAssignments_.erase(it);
        } else {
            ++it;
        }
    }
    
    for (auto it = nodeAssignments_.begin(); it != nodeAssignments_.end();) {
        if (it->second == id) {
            it = nodeAssignments_.erase(it);
        } else {
            ++it;
        }
    }
    
    // Remove definition
    bcDefinitions_.erase(
        std::remove_if(bcDefinitions_.begin(), bcDefinitions_.end(),
                      [id](const BoundaryConditionDefinition& bc) { return bc.id == id; }),
        bcDefinitions_.end()
    );
}

const BoundaryConditionDefinition* BoundaryConditionData::getBCDefinition(int id) const {
    auto it = findBCDefinition(id);
    return (it != bcDefinitions_.end()) ? &(*it) : nullptr;
}

BoundaryConditionDefinition* BoundaryConditionData::getBCDefinition(int id) {
    auto it = findBCDefinition(id);
    return (it != bcDefinitions_.end()) ? &(*it) : nullptr;
}

std::vector<const BoundaryConditionDefinition*> 
BoundaryConditionData::getBCDefinitionsByType(BCType type) const {
    std::vector<const BoundaryConditionDefinition*> result;
    for (const auto& bc : bcDefinitions_) {
        if (bc.type == type) {
            result.push_back(&bc);
        }
    }
    return result;
}

void BoundaryConditionData::assignBCToFaces(int bcDefinitionId, const std::vector<long>& faceIds) {
    for (long faceId : faceIds) {
        faceAssignments_[faceId] = bcDefinitionId;
    }
}

void BoundaryConditionData::removeFaceAssignments(const std::vector<long>& faceIds) {
    for (long faceId : faceIds) {
        faceAssignments_.erase(faceId);
    }
}

int BoundaryConditionData::getFaceBCDefinitionId(long faceId) const {
    auto it = faceAssignments_.find(faceId);
    return (it != faceAssignments_.end()) ? it->second : -1;
}

std::vector<long> BoundaryConditionData::getFacesWithBC(int bcDefinitionId) const {
    std::vector<long> faces;
    for (const auto& pair : faceAssignments_) {
        if (pair.second == bcDefinitionId) {
            faces.push_back(pair.first);
        }
    }
    return faces;
}

void BoundaryConditionData::assignBCToNodes(int bcDefinitionId, const std::vector<long>& nodeIds) {
    for (long nodeId : nodeIds) {
        nodeAssignments_[nodeId] = bcDefinitionId;
    }
}

void BoundaryConditionData::removeNodeAssignments(const std::vector<long>& nodeIds) {
    for (long nodeId : nodeIds) {
        nodeAssignments_.erase(nodeId);
    }
}

int BoundaryConditionData::getNodeBCDefinitionId(long nodeId) const {
    auto it = nodeAssignments_.find(nodeId);
    return (it != nodeAssignments_.end()) ? it->second : -1;
}

std::vector<long> BoundaryConditionData::getNodesWithBC(int bcDefinitionId) const {
    std::vector<long> nodes;
    for (const auto& pair : nodeAssignments_) {
        if (pair.second == bcDefinitionId) {
            nodes.push_back(pair.first);
        }
    }
    return nodes;
}

void BoundaryConditionData::clearAll() {
    clearAllDefinitions();
    clearAllFaceAssignments();
    clearAllNodeAssignments();
}

void BoundaryConditionData::clearAllDefinitions() {
    bcDefinitions_.clear();
    
    // Recreate default BC
    BoundaryConditionDefinition defaultBC;
    defaultBC.id = 0;
    defaultBC.name = "No Flow (Default)";
    defaultBC.type = BCType::NoFlow;
    defaultBC.constantValue = 0.0;
    defaultBC.color = QColor(180, 180, 180);
    bcDefinitions_.push_back(defaultBC);
    
    nextBCDefinitionId_ = 1;
}

void BoundaryConditionData::clearAllFaceAssignments() {
    faceAssignments_.clear();
}

void BoundaryConditionData::clearAllNodeAssignments() {
    nodeAssignments_.clear();
}

bool BoundaryConditionData::isValid() const {
    if (bcDefinitions_.empty()) {
        return false;
    }
    
    for (const auto& bc : bcDefinitions_) {
        if (!bc.isValid()) {
            return false;
        }
    }
    
    // Check that all assignments reference valid BC definitions
    for (const auto& pair : faceAssignments_) {
        if (!getBCDefinition(pair.second)) {
            return false;
        }
    }
    
    for (const auto& pair : nodeAssignments_) {
        if (!getBCDefinition(pair.second)) {
            return false;
        }
    }
    
    return true;
}

std::string BoundaryConditionData::validationMessage() const {
    if (bcDefinitions_.empty()) {
        return "No BC definitions";
    }
    
    for (const auto& bc : bcDefinitions_) {
        if (!bc.isValid()) {
            return "BC '" + bc.name + "': " + bc.validationMessage();
        }
    }
    
    // Check assignments
    for (const auto& pair : faceAssignments_) {
        if (!getBCDefinition(pair.second)) {
            return "Face assignment references non-existent BC definition ID: " + 
                   std::to_string(pair.second);
        }
    }
    
    for (const auto& pair : nodeAssignments_) {
        if (!getBCDefinition(pair.second)) {
            return "Node assignment references non-existent BC definition ID: " + 
                   std::to_string(pair.second);
        }
    }
    
    return "Valid";
}

std::vector<BoundaryConditionDefinition>::iterator 
BoundaryConditionData::findBCDefinition(int id) {
    return std::find_if(bcDefinitions_.begin(), bcDefinitions_.end(),
                       [id](const BoundaryConditionDefinition& bc) { return bc.id == id; });
}

std::vector<BoundaryConditionDefinition>::const_iterator 
BoundaryConditionData::findBCDefinition(int id) const {
    return std::find_if(bcDefinitions_.begin(), bcDefinitions_.end(),
                       [id](const BoundaryConditionDefinition& bc) { return bc.id == id; });
}

// ========== Helper Functions ==========

std::string bcTypeToString(BCType type) {
    switch (type) {
        case BCType::NoFlow: return "No Flow";
        case BCType::ConstantHead: return "Constant Head";
        case BCType::ConstantFlux: return "Constant Flux";
        case BCType::Well: return "Well";
        case BCType::TimeDependentHead: return "Time-Dependent Head";
        case BCType::TimeDependentFlux: return "Time-Dependent Flux";
        default: return "Unknown";
    }
}

BCType bcTypeFromString(const std::string& str) {
    if (str == "No Flow") return BCType::NoFlow;
    if (str == "Constant Head") return BCType::ConstantHead;
    if (str == "Constant Flux") return BCType::Constant Flux;
    if (str == "Well") return BCType::Well;
    if (str == "Time-Dependent Head") return BCType::TimeDependentHead;
    if (str == "Time-Dependent Flux") return BCType::TimeDependentFlux;
    return BCType::NoFlow;  // Default
}

} // namespace Model
