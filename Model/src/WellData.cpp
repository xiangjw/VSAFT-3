#include "WellData.h"
#include <algorithm>

namespace Model {

WellData::WellData() = default;

int WellData::addWell(const WellDefinition& well) {
    WellDefinition newWell = well;
    newWell.id = nextWellId_++;
    wells_.push_back(newWell);
    return newWell.id;
}

void WellData::updateWell(int wellId, const WellDefinition& well) {
    auto it = findWell(wellId);
    if (it != wells_.end()) {
        WellDefinition updated = well;
        updated.id = wellId;  // Preserve ID
        *it = updated;
    }
}

void WellData::removeWell(int wellId) {
    // Remove node assignment if exists
    removeWellFromNode(wellId);
    
    // Remove well definition by ID
    wells_.erase(
        std::remove_if(wells_.begin(), wells_.end(),
                      [wellId](const WellDefinition& w) { return w.id == wellId; }),
        wells_.end()
    );
}

const WellDefinition* WellData::getWell(int wellId) const {
    auto it = findWell(wellId);
    return (it != wells_.end()) ? &(*it) : nullptr;
}

WellDefinition* WellData::getWell(int wellId) {
    auto it = findWell(wellId);
    return (it != wells_.end()) ? &(*it) : nullptr;
}

std::vector<const WellDefinition*> WellData::getWellsByType(WellType type) const {
    std::vector<const WellDefinition*> result;
    for (const auto& well : wells_) {
        if (well.type == type) {
            result.push_back(&well);
        }
    }
    return result;
}

std::vector<const WellDefinition*> WellData::getPumpingWells() const {
    return getWellsByType(WellType::Pumping);
}

std::vector<const WellDefinition*> WellData::getMonitoringWells() const {
    return getWellsByType(WellType::Monitoring);
}

void WellData::assignWellToNode(int wellId, long nodeId) {
    // Remove any previous assignment for this well
    removeWellFromNode(wellId);
    
    // Remove any previous well assigned to this node
    auto nodeIt = nodeToWell_.find(nodeId);
    if (nodeIt != nodeToWell_.end()) {
        wellToNode_.erase(nodeIt->second);
        nodeToWell_.erase(nodeIt);
    }
    
    // Create new assignment
    wellToNode_[wellId] = nodeId;
    nodeToWell_[nodeId] = wellId;
}

long WellData::getNodeForWell(int wellId) const {
    auto it = wellToNode_.find(wellId);
    return (it != wellToNode_.end()) ? it->second : -1;
}

int WellData::getWellForNode(long nodeId) const {
    auto it = nodeToWell_.find(nodeId);
    return (it != nodeToWell_.end()) ? it->second : -1;
}

void WellData::removeWellFromNode(int wellId) {
    auto it = wellToNode_.find(wellId);
    if (it != wellToNode_.end()) {
        long nodeId = it->second;
        nodeToWell_.erase(nodeId);
        wellToNode_.erase(it);
    }
}

void WellData::clearAllNodeAssignments() {
    wellToNode_.clear();
    nodeToWell_.clear();
}

bool WellData::isValid() const {
    for (const auto& well : wells_) {
        if (!well.isValid()) return false;
    }
    return true;
}

std::string WellData::validationMessage() const {
    for (const auto& well : wells_) {
        if (!well.isValid()) {
            return "Well '" + well.name + "': " + well.validationMessage();
        }
    }
    return "Valid";
}

void WellData::clearAll() {
    wells_.clear();
    wellToNode_.clear();
    nodeToWell_.clear();
    nextWellId_ = 1;
}

std::vector<WellDefinition>::iterator WellData::findWell(int wellId) {
    return std::find_if(wells_.begin(), wells_.end(),
                       [wellId](const WellDefinition& w) { return w.id == wellId; });
}

std::vector<WellDefinition>::const_iterator WellData::findWell(int wellId) const {
    return std::find_if(wells_.begin(), wells_.end(),
                       [wellId](const WellDefinition& w) { return w.id == wellId; });
}

} // namespace Model