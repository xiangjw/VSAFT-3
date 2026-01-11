#pragma once

#include "ModelExport.h"
#include "State.h"
#include <unordered_map>
#include <vector>
#include <string>
#include <memory>
#include <QObject> 
namespace Model {

/**
 * @brief Initial condition management for simulation
 * 
 * Modern design:
 * - Supports uniform and spatially-varying initial conditions
 * - Interpolation from external data (future feature)
 * - Efficient storage with optional per-node overrides
 */
class MODEL_EXPORT InitialConditionData : public QObject {
Q_OBJECT 
 public:
  InitialConditionData();
  ~InitialConditionData() override = default;

  // ========== Global/Uniform Initial Conditions ==========

  void setUniformHead(double head);
  void setUniformConcentration(double conc);

  double uniformHead() const { return uniformHead_; }
  double uniformConcentration() const { return uniformConcentration_; }

  // ========== Node-Specific Initial Conditions ==========

  // Set complete state for a node
  void setNodeState(long nodeId, const State& state);

  // Set individual properties
  void setNodeHead(long nodeId, double head);
  void setNodeConcentration(long nodeId, double concentration);

  // Get state for a node (returns uniform if not specifically set)
  State getNodeState(long nodeId) const;
  double getNodeHead(long nodeId) const;
  double getNodeConcentration(long nodeId) const;

  // Check if node has override
  bool hasNodeOverride(long nodeId) const;

  // Remove override (revert to uniform)
  void removeNodeOverride(long nodeId);
  void clearAllOverrides();

  // ========== Bulk Operations ==========

  // Apply to multiple nodes
  void setNodesHead(const std::vector<long>& nodeIds, double head);
  void setNodesConcentration(const std::vector<long>& nodeIds, double concentration);
  void setNodesState(const std::vector<long>& nodeIds, const State& state);

  // ========== Query ==========

  size_t overrideCount() const { return nodeStates_.size(); }
  std::vector<long> nodesWithOverrides() const;

  // ========== Validation ==========

  bool isValid() const;
  std::string validationMessage() const;

  // ========== Serialization Support (future) ==========

  struct SerializedData {
    double uniformHead;
    double uniformConcentration;
    std::unordered_map<long, State> nodeOverrides;
  };

  SerializedData serialize() const;
  void deserialize(const SerializedData& data);

 signals:
  /**
   * @brief Emitted when initial conditions change
   * Triggers: Initial condition panel refresh (if needed)
   * Note: This is a lightweight signal - only emitted when values change,
   * not for every query operation
   */
  void initialConditionsChanged();

 private:
  double uniformHead_{100.0};
  double uniformConcentration_{0.0};
  std::unordered_map<long, State> nodeStates_;
};

} // namespace Model