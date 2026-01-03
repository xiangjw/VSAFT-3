#include "BoundaryConditionData.h"
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace Model {

// ========== BCType Conversion ==========

std::string bcTypeToString(BCType type) {
    switch (type) {
        case BCType::Head: return "Head";
        case BCType::Flux: return "Flux";
        case BCType::Concentration: return "Conc.";
        case BCType::ConcFlux: return "Conc. Flux";
        case BCType::HeadConc: return "Head/Conc.";
        case BCType::FluxConc: return "Flux/Conc.";
        default: return "Unknown";
    }
}

BCType stringToBCType(const std::string& str) {
    if (str == "Head") return BCType::Head;
    if (str == "Flux") return BCType::Flux;
    if (str == "Conc.") return BCType::Concentration;
    if (str == "Conc. Flux") return BCType::ConcFlux;
    if (str == "Head/Conc.") return BCType::HeadConc;
    if (str == "Flux/Conc.") return BCType::FluxConc;
    return BCType::Head; // Default
}

// ========== BCDefinition Implementation ==========

BCDefinition::BCDefinition() {
    values[0.0] = 0.0; // Default: constant value of 0 at time 0
}

BCDefinition::BCDefinition(double constantValue) {
    values[0.0] = constantValue;
}

double BCDefinition::getValueAtTime(double time) const {
    if (values.empty()) return 0.0;
    
    auto it = values.lower_bound(time);
    
    // Exact match
    if (it != values.end() && it->first == time) {
        return it->second;
    }
    
    // Before first time point
    if (it == values.begin()) {
        return it->second;
    }
    
    // After last time point
    if (it == values.end()) {
        return values.rbegin()->second;
    }
    
    // Linear interpolation between two points
    auto it2 = it;
    --it;
    double t1 = it->first;
    double v1 = it->second;
    double t2 = it2->first;
    double v2 = it2->second;
    
    return v1 + (v2 - v1) * (time - t1) / (t2 - t1);
}

void BCDefinition::setConstantValue(double value) {
    values.clear();
    values[0.0] = value;
}

void BCDefinition::addTimeValue(double time, double value) {
    values[time] = value;
}

void BCDefinition::clear() {
    values.clear();
}

// ========== BoundaryCondition Implementation ==========

BoundaryCondition::BoundaryCondition() 
    : flowBC_(100.0) {  // Default head value
}

BoundaryCondition::BoundaryCondition(const std::string& name, BCType type)
    : name_(name), type_(type), flowBC_(100.0) {
}

void BoundaryCondition::setColor(unsigned char r, unsigned char g, unsigned char b) {
    color_[0] = r;
    color_[1] = g;
    color_[2] = b;
}

void BoundaryCondition::getColor(unsigned char& r, unsigned char& g, unsigned char& b) const {
    r = color_[0];
    g = color_[1];
    b = color_[2];
}

bool BoundaryCondition::isValid() const {
    if (name_.empty()) return false;
    
    // Check that appropriate BC definitions are active based on type
    switch (type_) {
        case BCType::Head:
        case BCType::Flux:
            return flowBC_.active && !flowBC_.values.empty();
        
        case BCType::Concentration:
        case BCType::ConcFlux:
            return transportBC_.active && !transportBC_.values.empty();
        
        case BCType::HeadConc:
        case BCType::FluxConc:
            return (flowBC_.active && !flowBC_.values.empty()) ||
                   (transportBC_.active && !transportBC_.values.empty());
        
        default:
            return false;
    }
}

std::string BoundaryCondition::getValidationMessage() const {
    if (name_.empty()) {
        return "BC name cannot be empty";
    }
    
    if (!isValid()) {
        return "BC must have at least one active component with values";
    }
    
    return "Valid";
}

void BoundaryCondition::serialize(std::ostream& out) const {
    out << id_ << " " << name_ << " " << static_cast<int>(type_) << " ";
    out << static_cast<int>(color_[0]) << " " 
        << static_cast<int>(color_[1]) << " " 
        << static_cast<int>(color_[2]) << "\n";
    
    // Serialize flow BC
    out << flowBC_.active << " " << flowBC_.values.size() << "\n";
    for (const auto& [time, value] : flowBC_.values) {
        out << std::setprecision(10) << time << " " << value << "\n";
    }
    
    // Serialize transport BC
    out << transportBC_.active << " " << transportBC_.values.size() << "\n";
    for (const auto& [time, value] : transportBC_.values) {
        out << std::setprecision(10) << time << " " << value << "\n";
    }
}

bool BoundaryCondition::deserialize(std::istream& in) {
    int typeInt, r, g, b;
    in >> id_ >> name_ >> typeInt >> r >> g >> b;
    if (!in) return false;
    
    type_ = static_cast<BCType>(typeInt);
    color_[0] = static_cast<unsigned char>(r);
    color_[1] = static_cast<unsigned char>(g);
    color_[2] = static_cast<unsigned char>(b);
    
    // Deserialize flow BC
    size_t flowSize;
    in >> flowBC_.active >> flowSize;
    flowBC_.values.clear();
    for (size_t i = 0; i < flowSize; ++i) {
        double time, value;
        in >> time >> value;
        if (!in) return false;
        flowBC_.values[time] = value;
    }
    
    // Deserialize transport BC
    size_t transportSize;
    in >> transportBC_.active >> transportSize;
    transportBC_.values.clear();
    for (size_t i = 0; i < transportSize; ++i) {
        double time, value;
        in >> time >> value;
        if (!in) return false;
        transportBC_.values[time] = value;
    }
    
    return true;
}

// ========== BoundaryConditionData Implementation ==========

BoundaryConditionData::BoundaryConditionData() {
    // Don't create default BCs - start with empty collection
}

int BoundaryConditionData::addBC(const BoundaryCondition& bc) {
    BoundaryCondition newBC = bc;
    newBC.setId(nextBCId_++);
    boundaryConditions_.push_back(newBC);
    return newBC.getId();
}

bool BoundaryConditionData::removeBC(int bcId) {
    auto it = std::find_if(boundaryConditions_.begin(), boundaryConditions_.end(),
        [bcId](const BoundaryCondition& bc) { return bc.getId() == bcId; });
    
    if (it == boundaryConditions_.end()) {
        return false;
    }
    
    // Remove all node assignments for this BC
    for (auto nodeIt = nodeAssignments_.begin(); nodeIt != nodeAssignments_.end(); ) {
        if (nodeIt->second == bcId) {
            nodeIt = nodeAssignments_.erase(nodeIt);
        } else {
            ++nodeIt;
        }
    }
    
    boundaryConditions_.erase(it);
    return true;
}

BoundaryCondition* BoundaryConditionData::getBC(int id) {
    auto it = std::find_if(boundaryConditions_.begin(), boundaryConditions_.end(),
        [id](const BoundaryCondition& bc) { return bc.getId() == id; });
    
    return (it != boundaryConditions_.end()) ? &(*it) : nullptr;
}

const BoundaryCondition* BoundaryConditionData::getBC(int id) const {
    auto it = std::find_if(boundaryConditions_.begin(), boundaryConditions_.end(),
        [id](const BoundaryCondition& bc) { return bc.getId() == id; });
    
    return (it != boundaryConditions_.end()) ? &(*it) : nullptr;
}

void BoundaryConditionData::clearBCs() {
    boundaryConditions_.clear();
    nodeAssignments_.clear();
    nextBCId_ = 1;
}

std::string BoundaryConditionData::generateNextBCName() const {
    int maxNumber = 0;
    
    // Find highest BC number
    for (const auto& bc : boundaryConditions_) {
        const std::string& name = bc.getName();
        if (name.substr(0, 2) == "BC" && name.length() > 2) {
            try {
                int num = std::stoi(name.substr(2));
                maxNumber = std::max(maxNumber, num);
            } catch (...) {
                // Ignore non-numeric suffixes
            }
        }
    }
    
    return "BC" + std::to_string(maxNumber + 1);
}

void BoundaryConditionData::assignBCToNode(long nodeId, int bcId) {
    nodeAssignments_[nodeId] = bcId;
}

void BoundaryConditionData::assignBCToNodes(const std::vector<long>& nodeIds, int bcId) {
    for (long nodeId : nodeIds) {
        nodeAssignments_[nodeId] = bcId;
    }
}

int BoundaryConditionData::getNodeBCId(long nodeId) const {
    auto it = nodeAssignments_.find(nodeId);
    return (it != nodeAssignments_.end()) ? it->second : -1;
}

void BoundaryConditionData::clearNodeAssignments() {
    nodeAssignments_.clear();
}

void BoundaryConditionData::removeNodeAssignment(long nodeId) {
    nodeAssignments_.erase(nodeId);
}

std::unordered_map<int, int> BoundaryConditionData::getBCUsageStatistics() const {
    std::unordered_map<int, int> stats;
    
    for (const auto& [nodeId, bcId] : nodeAssignments_) {
        stats[bcId]++;
    }
    
    return stats;
}

std::vector<long> BoundaryConditionData::getNodesWithBC(int bcId) const {
    std::vector<long> nodes;
    
    for (const auto& [nodeId, assignedBcId] : nodeAssignments_) {
        if (assignedBcId == bcId) {
            nodes.push_back(nodeId);
        }
    }
    
    return nodes;
}

int BoundaryConditionData::countNodesWithBC(int bcId) const {
    int count = 0;
    
    for (const auto& [nodeId, assignedBcId] : nodeAssignments_) {
        if (assignedBcId == bcId) {
            count++;
        }
    }
    
    return count;
}

bool BoundaryConditionData::isValid() const {
    // All BCs must be valid
    for (const auto& bc : boundaryConditions_) {
        if (!bc.isValid()) {
            return false;
        }
    }
    
    // All node assignments must reference existing BCs
    for (const auto& [nodeId, bcId] : nodeAssignments_) {
        if (!getBC(bcId)) {
            return false;
        }
    }
    
    return true;
}

std::string BoundaryConditionData::getValidationMessage() const {
    for (const auto& bc : boundaryConditions_) {
        if (!bc.isValid()) {
            return "BC '" + bc.getName() + "': " + bc.getValidationMessage();
        }
    }
    
    for (const auto& [nodeId, bcId] : nodeAssignments_) {
        if (!getBC(bcId)) {
            return "Node " + std::to_string(nodeId) + " assigned to non-existent BC " + std::to_string(bcId);
        }
    }
    
    return "Valid";
}

void BoundaryConditionData::serialize(std::ostream& out) const {
    // Write BC count
    out << boundaryConditions_.size() << "\n";
    
    // Write each BC
    for (const auto& bc : boundaryConditions_) {
        bc.serialize(out);
    }
    
    // Write node assignments
    out << nodeAssignments_.size() << "\n";
    for (const auto& [nodeId, bcId] : nodeAssignments_) {
        out << nodeId << " " << bcId << "\n";
    }
    
    out << nextBCId_ << "\n";
}

bool BoundaryConditionData::deserialize(std::istream& in) {
    clearAll();
    
    // Read BC count
    size_t bcCount;
    in >> bcCount;
    if (!in) return false;
    
    // Read each BC
    for (size_t i = 0; i < bcCount; ++i) {
        BoundaryCondition bc;
        if (!bc.deserialize(in)) {
            return false;
        }
        boundaryConditions_.push_back(bc);
    }
    
    // Read node assignments
    size_t assignmentCount;
    in >> assignmentCount;
    if (!in) return false;
    
    for (size_t i = 0; i < assignmentCount; ++i) {
        long nodeId;
        int bcId;
        in >> nodeId >> bcId;
        if (!in) return false;
        nodeAssignments_[nodeId] = bcId;
    }
    
    in >> nextBCId_;
    if (!in) return false;
    
    return true;
}

void BoundaryConditionData::clearAll() {
    clearBCs();
}

} // namespace Model
