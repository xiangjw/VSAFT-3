#include "InitialConditionData.h"
#include <cmath>
#include <limits>

namespace Model {

InitialConditionData::InitialConditionData() = default;

void InitialConditionData::setUniformHead(const double head) {
  if (uniformHead_ != head) {
    // Only emit if changed
    uniformHead_ = head;
    emit initialConditionsChanged();
  }
}

void InitialConditionData::setUniformConcentration(const double conc) {
  if (uniformConcentration_ != conc) {
    // Only emit if changed
    uniformConcentration_ = conc;
    emit initialConditionsChanged();
  }
}

bool InitialConditionData::isValidUniform(const double head, const double concentration) {
  return std::isfinite(head) && std::isfinite(concentration) && concentration >= 0;
}

bool InitialConditionData::isValidEntry(const long nodeId, const State& state, const long nodeCount) {
  return nodeId >= 0 && nodeId < nodeCount && state.isValid();
}

bool InitialConditionData::setNodeState(const long nodeId, const State& state) {
  if (!isValidEntry(nodeId, state, std::numeric_limits<long>::max())) {
    return false;
  }
  nodeStates_[nodeId] = state;
  emit initialConditionsChanged();
  return true;
}

bool InitialConditionData::setNodeHead(const long nodeId, const double head) {
  State state = getNodeState(nodeId);
  state.setHead(head);
  return setNodeState(nodeId, state);
}

bool InitialConditionData::setNodeConcentration(const long nodeId, const double concentration) {
  State state = getNodeState(nodeId);
  state.setConcentration(concentration);
  return setNodeState(nodeId, state);
}

State InitialConditionData::getNodeState(const long nodeId) const {
  auto it = nodeStates_.find(nodeId);
  if (it != nodeStates_.end()) {
    return it->second;
  }

  // Return uniform state
  State state;
  state.setHead(uniformHead_);
  state.setConcentration(uniformConcentration_);
  return state;
}

double InitialConditionData::getNodeHead(const long nodeId) const {
  auto it = nodeStates_.find(nodeId);
  if (it != nodeStates_.end() && it->second.hasHead()) {
    return *it->second.head();
  }
  return uniformHead_;
}

double InitialConditionData::getNodeConcentration(const long nodeId) const {
  auto it = nodeStates_.find(nodeId);
  if (it != nodeStates_.end() && it->second.hasConcentration()) {
    return *it->second.concentration();
  }
  return uniformConcentration_;
}

bool InitialConditionData::hasNodeOverride(const long nodeId) const {
  return nodeStates_.contains(nodeId);
}

void InitialConditionData::removeNodeOverride(const long nodeId) {
  nodeStates_.erase(nodeId);
  emit initialConditionsChanged();
}

void InitialConditionData::clearAllOverrides() {
  nodeStates_.clear();
  emit initialConditionsChanged();
}

bool InitialConditionData::setNodesHead(const std::vector<long>& nodeIds, const double head) {
  State probe;
  probe.setHead(head);
  if (!probe.isValid()) return false;
  blockSignals(true);
  bool ok = true;
  for (long nodeId : nodeIds) {
    ok = setNodeHead(nodeId, head) && ok; // only a negative id can still fail
  }
  blockSignals(false);
  emit initialConditionsChanged();
  return ok;
}

bool InitialConditionData::setNodesConcentration(const std::vector<long>& nodeIds, const double concentration) {
  State probe;
  probe.setConcentration(concentration);
  if (!probe.isValid()) return false;
  blockSignals(true);
  bool ok = true;
  for (long nodeId : nodeIds) {
    ok = setNodeConcentration(nodeId, concentration) && ok;
  }
  blockSignals(false);
  emit initialConditionsChanged();
  return ok;
}

bool InitialConditionData::setNodesState(const std::vector<long>& nodeIds, const State& state) {
  if (!state.isValid()) return false;
  blockSignals(true);
  bool ok = true;
  for (long nodeId : nodeIds) {
    ok = setNodeState(nodeId, state) && ok;
  }
  blockSignals(false);
  emit initialConditionsChanged();
  return ok;
}

std::vector<long> InitialConditionData::nodesWithOverrides() const {
  std::vector<long> result;
  result.reserve(nodeStates_.size());
  for (const auto& [nodeId, _] : nodeStates_) {
    result.push_back(nodeId);
  }
  return result;
}

bool InitialConditionData::isValid() const {
  if (!isValidUniform(uniformHead_, uniformConcentration_))
    return false;

  for (const auto& [_, state] : nodeStates_) {
    if (!state.isValid())
      return false;
  }

  return true;
}

std::string InitialConditionData::validationMessage() const {
  if (std::isnan(uniformHead_) || std::isinf(uniformHead_)) {
    return "Uniform head is invalid";
  }
  if (std::isnan(uniformConcentration_) || std::isinf(uniformConcentration_)) {
    return "Uniform concentration is invalid";
  }
  if (uniformConcentration_ < 0) {
    return "Concentration cannot be negative";
  }

  for (const auto& [nodeId, state] : nodeStates_) {
    if (!state.isValid()) {
      return "Invalid state for node " + std::to_string(nodeId) + ": " + state.validationMessage();
    }
  }

  return "Valid";
}

InitialConditionData::SerializedData InitialConditionData::serialize() const {
  return SerializedData{
      uniformHead_,
      uniformConcentration_,
      nodeStates_
  };
}

void InitialConditionData::deserialize(const SerializedData& data) {
  uniformHead_ = data.uniformHead;
  uniformConcentration_ = data.uniformConcentration;
  nodeStates_ = data.nodeOverrides;
  emit initialConditionsChanged(); //
}

} // namespace Model