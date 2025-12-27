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
    // Remove node assignments
    auto nodesToRemove = getNodesForWell(wellId);
    removeWellFromNodes(nodesToRemove);
    
    // Remove well definition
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

void WellData::assignWellToNodes(int wellId, const std::vector<long>& nodeIds) {
    for (long nodeId : nodeIds) {
        nodeAssignments_[nodeId] = wellId;
    }
}

void WellData::autoAssignWellToGrid(int wellId, int nx, int ny, int nz,
                                    double dx, double dy, double dz,
                                    double originX, double originY, double originZ) {
    auto* well = getWell(wellId);
    if (!well) return;
    
    auto nodes = well->getAffectedNodes(nx, ny, nz, dx, dy, dz, originX, originY, originZ);
    assignWellToNodes(wellId, nodes);
}

std::vector<long> WellData::getNodesForWell(int wellId) const {
    std::vector<long> nodes;
    for (const auto& [nodeId, assignedWellId] : nodeAssignments_) {
        if (assignedWellId == wellId) {
            nodes.push_back(nodeId);
        }
    }
    return nodes;
}

int WellData::getWellForNode(long nodeId) const {
    auto it = nodeAssignments_.find(nodeId);
    return (it != nodeAssignments_.end()) ? it->second : -1;
}

void WellData::removeWellFromNodes(const std::vector<long>& nodeIds) {
    for (long nodeId : nodeIds) {
        nodeAssignments_.erase(nodeId);
    }
}

void WellData::clearAllNodeAssignments() {
    nodeAssignments_.clear();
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
    nodeAssignments_.clear();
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