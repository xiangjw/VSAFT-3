#include "InitialConditionData.h"
#include <cmath>
#include <limits>
#include <functional>
#include <utility>

namespace Model {

InitialConditionData::InitialConditionData() = default;

bool InitialConditionData::setUniformHead(const double head) {
  if (!isValidUniform(head, uniformConcentration_)) return false;
  if (uniformHead_ != head) {
    uniformHead_ = head;
    emit initialConditionsChanged();
  }
  return true;
}

bool InitialConditionData::setUniformConcentration(const double conc) {
  if (!isValidUniform(uniformHead_, conc)) return false;
  if (uniformConcentration_ != conc) {
    uniformConcentration_ = conc;
    emit initialConditionsChanged();
  }
  return true;
}

bool InitialConditionData::isValidUniform(const double head, const double concentration) {
  return std::isfinite(head) && std::isfinite(concentration) && concentration >= 0 &&
         std::fabs(head) <= kUniformLimit && concentration <= kUniformLimit;
}

bool InitialConditionData::isValidEntry(const long nodeId, const State& state, const long nodeCount) {
  return nodeId >= 0 && nodeId < nodeCount && state.isValid();
}

bool InitialConditionData::setNodeState(const long nodeId, const State& state) {
  if (!isValidEntry(nodeId, state, std::numeric_limits<long>::max())) {
    return false;
  }
  if (const auto it = nodeStates_.find(nodeId); it != nodeStates_.end() && it->second == state) return true;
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
  if (nodeStates_.erase(nodeId) > 0) emit initialConditionsChanged();
}

void InitialConditionData::clearAllOverrides() {
  if (nodeStates_.empty()) return;
  nodeStates_.clear();
  emit initialConditionsChanged();
}

// All-or-nothing: every entry is checked before any is stored; one signal, and only if something changed.
bool InitialConditionData::applyBatch(const std::vector<long>& nodeIds, const std::function<void(State&)>& edit) {
  std::vector<std::pair<long, State>> next;
  next.reserve(nodeIds.size());
  for (const long nodeId : nodeIds) {
    State state = getNodeState(nodeId);
    edit(state);
    if (!isValidEntry(nodeId, state, std::numeric_limits<long>::max())) return false;
    next.emplace_back(nodeId, state);
  }
  bool changed = false;
  for (const auto& [nodeId, state] : next) {
    const auto it = nodeStates_.find(nodeId);
    if (it == nodeStates_.end() || !(it->second == state)) {
      nodeStates_[nodeId] = state;
      changed = true;
    }
  }
  if (changed) emit initialConditionsChanged();
  return true;
}

bool InitialConditionData::setNodesHead(const std::vector<long>& nodeIds, const double head) {
  return applyBatch(nodeIds, [head](State& s) { s.setHead(head); });
}

bool InitialConditionData::setNodesConcentration(const std::vector<long>& nodeIds, const double concentration) {
  return applyBatch(nodeIds, [concentration](State& s) { s.setConcentration(concentration); });
}

bool InitialConditionData::setNodesState(const std::vector<long>& nodeIds, const State& state) {
  return applyBatch(nodeIds, [&state](State& s) { s = state; });
}

bool InitialConditionData::replaceOverrides(const std::vector<long>& nodeIds, const State& state) {
  std::unordered_map<long, State> next;
  for (const long nodeId : nodeIds) {
    if (!isValidEntry(nodeId, state, std::numeric_limits<long>::max())) return false;
    next[nodeId] = state;
  }
  if (next == nodeStates_) return true;
  nodeStates_ = std::move(next);
  emit initialConditionsChanged();
  return true;
}

bool InitialConditionData::mergeNodeStates(const std::vector<std::pair<long, State>>& edits) {
  std::unordered_map<long, State> next = nodeStates_;
  for (const auto& [nodeId, edit] : edits) {
    if (edit.isEmpty()) continue; // nothing to merge: no empty override for a node without one
    State& state = next[nodeId];  // empty for a node without an override
    if (edit.hasHead()) state.setHead(*edit.head());
    if (edit.hasFlux()) state.setFlux(*edit.flux());
    if (edit.pressureHead()) state.setPressureHead(*edit.pressureHead());
    if (edit.waterContent()) state.setWaterContent(*edit.waterContent());
    if (edit.hasConcentration()) state.setConcentration(*edit.concentration());
    if (edit.hasSoluteFlux()) state.setSoluteFlux(*edit.soluteFlux());
    if (!isValidEntry(nodeId, state, std::numeric_limits<long>::max())) return false;
  }
  if (next == nodeStates_) return true;
  nodeStates_ = std::move(next);
  emit initialConditionsChanged();
  return true;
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