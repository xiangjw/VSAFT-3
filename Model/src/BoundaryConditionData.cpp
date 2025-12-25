#include "BoundaryConditionData.h"
#include <algorithm>

namespace Model {

// FaceBoundaryCondition special member functions - explicitly defaulted in .cpp to ensure proper DLL export
FaceBoundaryCondition::FaceBoundaryCondition() = default;
FaceBoundaryCondition::~FaceBoundaryCondition() = default;
FaceBoundaryCondition::FaceBoundaryCondition(const FaceBoundaryCondition&) = default;
FaceBoundaryCondition& FaceBoundaryCondition::operator=(const FaceBoundaryCondition&) = default;
FaceBoundaryCondition::FaceBoundaryCondition(FaceBoundaryCondition&&) noexcept = default;
FaceBoundaryCondition& FaceBoundaryCondition::operator=(FaceBoundaryCondition&&) noexcept = default;

// NodeBoundaryCondition special member functions - explicitly defaulted in .cpp to ensure proper DLL export
NodeBoundaryCondition::NodeBoundaryCondition() = default;
NodeBoundaryCondition::~NodeBoundaryCondition() = default;
NodeBoundaryCondition::NodeBoundaryCondition(const NodeBoundaryCondition&) = default;
NodeBoundaryCondition& NodeBoundaryCondition::operator=(const NodeBoundaryCondition&) = default;
NodeBoundaryCondition::NodeBoundaryCondition(NodeBoundaryCondition&&) noexcept = default;
NodeBoundaryCondition& NodeBoundaryCondition::operator=(NodeBoundaryCondition&&) noexcept = default;

bool FaceBoundaryCondition::isValid() const {
    return faceId >= 0 && !name.empty();
}

std::string FaceBoundaryCondition::validationMessage() const {
    if (faceId < 0) {
        return "Invalid face ID";
    }
    if (name.empty()) {
        return "Boundary condition name cannot be empty";
    }
    return "Valid";
}

bool NodeBoundaryCondition::isValid() const {
    return nodeId >= 0 && !name.empty();
}

std::string NodeBoundaryCondition::validationMessage() const {
    if (nodeId < 0) {
        return "Invalid node ID";
    }
    if (name.empty()) {
        return "Boundary condition name cannot be empty";
    }
    return "Valid";
}

BoundaryConditionData::BoundaryConditionData() = default;

void BoundaryConditionData::addFaceBC(const FaceBoundaryCondition& bc) {
    // Check if already exists
    auto it = faceIndexMap_.find(bc.faceId);
    if (it != faceIndexMap_.end()) {
        // Update existing
        faceBCs_[it->second] = bc;
    } else {
        // Add new
        faceIndexMap_[bc.faceId] = faceBCs_.size();
        faceBCs_.push_back(bc);
    }
}

void BoundaryConditionData::updateFaceBC(long faceId, const FaceBoundaryCondition& bc) {
    auto it = faceIndexMap_.find(faceId);
    if (it != faceIndexMap_.end()) {
        faceBCs_[it->second] = bc;
    }
}

void BoundaryConditionData::removeFaceBC(long faceId) {
    auto it = faceIndexMap_.find(faceId);
    if (it != faceIndexMap_.end()) {
        size_t index = it->second;
        faceBCs_.erase(faceBCs_.begin() + index);
        faceIndexMap_.erase(it);
        
        // Rebuild index map
        faceIndexMap_.clear();
        for (size_t i = 0; i < faceBCs_.size(); ++i) {
            faceIndexMap_[faceBCs_[i].faceId] = i;
        }
    }
}

const FaceBoundaryCondition* BoundaryConditionData::getFaceBC(long faceId) const {
    auto it = faceIndexMap_.find(faceId);
    return it != faceIndexMap_.end() ? &faceBCs_[it->second] : nullptr;
}

void BoundaryConditionData::addNodeBC(const NodeBoundaryCondition& bc) {
    auto it = nodeIndexMap_.find(bc.nodeId);
    if (it != nodeIndexMap_.end()) {
        nodeBCs_[it->second] = bc;
    } else {
        nodeIndexMap_[bc.nodeId] = nodeBCs_.size();
        nodeBCs_.push_back(bc);
    }
}

void BoundaryConditionData::updateNodeBC(long nodeId, const NodeBoundaryCondition& bc) {
    auto it = nodeIndexMap_.find(nodeId);
    if (it != nodeIndexMap_.end()) {
        nodeBCs_[it->second] = bc;
    }
}

void BoundaryConditionData::removeNodeBC(long nodeId) {
    auto it = nodeIndexMap_.find(nodeId);
    if (it != nodeIndexMap_.end()) {
        size_t index = it->second;
        nodeBCs_.erase(nodeBCs_.begin() + index);
        nodeIndexMap_.erase(it);
        
        // Rebuild index map
        nodeIndexMap_.clear();
        for (size_t i = 0; i < nodeBCs_.size(); ++i) {
            nodeIndexMap_[nodeBCs_[i].nodeId] = i;
        }
    }
}

const NodeBoundaryCondition* BoundaryConditionData::getNodeBC(long nodeId) const {
    auto it = nodeIndexMap_.find(nodeId);
    return it != nodeIndexMap_.end() ? &nodeBCs_[it->second] : nullptr;
}

void BoundaryConditionData::clearAll() {
    clearFaceBCs();
    clearNodeBCs();
}

void BoundaryConditionData::clearFaceBCs() {
    faceBCs_.clear();
    faceIndexMap_.clear();
}

void BoundaryConditionData::clearNodeBCs() {
    nodeBCs_.clear();
    nodeIndexMap_.clear();
}

bool BoundaryConditionData::isValid() const {
    for (const auto& bc : faceBCs_) {
        if (!bc.isValid()) return false;
    }
    for (const auto& bc : nodeBCs_) {
        if (!bc.isValid()) return false;
    }
    return true;
}

std::string BoundaryConditionData::validationMessage() const {
    for (const auto& bc : faceBCs_) {
        if (!bc.isValid()) {
            return "Face BC '" + bc.name + "': " + bc.validationMessage();
        }
    }
    for (const auto& bc : nodeBCs_) {
        if (!bc.isValid()) {
            return "Node BC '" + bc.name + "': " + bc.validationMessage();
        }
    }
    return "Valid";
}

} // namespace Model
