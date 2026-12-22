#pragma once

#include "ModelExport.h"
#include "State.h"
#include <unordered_map>
#include <vector>
#include <string>
#include <functional>
#include <utility>
#include <QObject>

namespace Model {

// What an Initial-condition file import found. A skipped row is reported, never stored; the rest is stored.
struct InitialConditionFileReport {
  int imported = 0;
  int skipped = 0;
  int firstSkippedLine = 0; // 1-based, 0 when nothing was skipped
};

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
  void swapData(InitialConditionData& other) noexcept {
    std::swap(uniformHead_, other.uniformHead_);
    std::swap(uniformConcentration_, other.uniformConcentration_);
    nodeStates_.swap(other.nodeStates_);
  }
  InitialConditionData();
  ~InitialConditionData() override = default;

  // ========== Global/Uniform Initial Conditions ==========

  // Each changes only its own field. A value the project file would refuse (non-finite head, negative or
  // non-finite concentration) returns false: nothing is stored, no signal. An identical value is a silent no-op.
  bool setUniformHead(double head);
  bool setUniformConcentration(double conc);

  double uniformHead() const { return uniformHead_; }
  double uniformConcentration() const { return uniformConcentration_; }

  // ========== Node-Specific Initial Conditions ==========

  // The one rule for an override entry, shared by the setters, the .vsp writer and the .vsp reader so they cannot
  // disagree: a node of the grid (id in [0, nodeCount)) and a valid state (finite, non-negative concentration, ...).
  static bool isValidEntry(long nodeId, const State& state, long nodeCount);
  // Uniform head and concentration are finite, the concentration is >= 0, and both stay within +-kUniformLimit.
  // The bound is the panel's spin-box range, so a valid stored value is never clamped on display (and then
  // impossible to replace by typing the value shown). Setters, .vsp writer and reader all go through this rule.
  static constexpr double kUniformLimit = 1e9;
  static bool isValidUniform(double head, double concentration);

  // Set complete state for a node. An invalid state (or negative id) is rejected: returns false, nothing changes.
  // The node count is not known here; ProjectManager::setNodeInitialState also checks the id against the grid.
  bool setNodeState(long nodeId, const State& state);

  // Set individual properties (same rejection rule)
  bool setNodeHead(long nodeId, double head);
  bool setNodeConcentration(long nodeId, double concentration);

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
  // Atomic: each returns false and changes nothing (no signal) if any entry is refused (negative id, invalid
  // value). Otherwise one signal, only when some node actually changed.
  bool setNodesHead(const std::vector<long>& nodeIds, double head);
  bool setNodesConcentration(const std::vector<long>& nodeIds, double concentration);
  bool setNodesState(const std::vector<long>& nodeIds, const State& state);

  // Replaces every override with `state` on exactly these nodes (same atomic, one-signal rule).
  bool replaceOverrides(const std::vector<long>& nodeIds, const State& state);

  // Writes only the fields each entry has set over that node's existing override (an empty one for a node without)
  // so untouched fields keep inheriting. Same atomic, one-signal rule.
  bool mergeNodeStates(const std::vector<std::pair<long, State>>& edits);

  // ========== Initial-condition file ==========

  // Reads the rows of an Initial-condition file (node id, head, flux, concentration, solute flux; `#` comments).
  // A row isValidEntry refuses for `nodeCount` nodes is a skipped row. False with `error` set when the file cannot
  // be opened or nodeCount is 0 (no grid). Changes no stored data: the caller commits `states`.
  static bool readFile(const std::string& filename, long nodeCount, std::vector<std::pair<long, State>>& states,
                       InitialConditionFileReport& report, std::string& error);
  // Writes one row per node that has an override. An unset field is written as '-' and keeps inheriting the
  // uniform value on import; set values are written at 17 significant digits so they round-trip exactly.
  bool writeFile(const std::string& filename, std::string& error) const;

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
  // A grid renumbering changes node ids without editing the initial conditions.
  void swapNodeOverrides(std::unordered_map<long, State>& overrides) noexcept {
    nodeStates_.swap(overrides);
  }

signals:
  /**
   * @brief Emitted when initial conditions change
   * Triggers: Initial condition panel refresh (if needed)
   * Note: This is a lightweight signal - only emitted when values change,
   * not for every query operation
   */
  void initialConditionsChanged();

private:
  bool applyBatch(const std::vector<long>& nodeIds, const std::function<void(State&)>& edit);

  double uniformHead_{100.0};
  double uniformConcentration_{0.0};
  std::unordered_map<long, State> nodeStates_;
};

} // namespace Model
