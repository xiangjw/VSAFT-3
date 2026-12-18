#pragma once

#include "ModelExport.h"
#include "WellStressAssignment.h"
#include <functional>
#include <string>
#include <map>
#include <optional>
#include <vector>

namespace Model {

class MODEL_EXPORT Stress {
public:
  Stress();
  ~Stress() = default;

  // Identification
  int id{0};
  std::string name{"Stress01"};
  bool active{true};

  // ========== Boundary Condition Assignments ==========
  // Maps: nodeId -> BC definition ID
  std::map<long, int> nodeBCAssignments;


  void removeBCFromAllNodes(int bcId);
  // Assign BC to nodes/faces in this stress
  void assignBCToNode(long nodeId, int bcDefinitionId);
  void removeBCFromNode(long nodeId);

  void clearBCAssignments();
  // ========== Well Assignments ==========
  // Maps: wellId -> well stress assignment
  std::map<int, WellStressAssignment> wellAssignments;
  void assignWell(int wellId, const WellStressAssignment& assignment);
  // Assign well in this stress
  void setWellAssignment(int wellId, const WellStressAssignment& assignment);
  // Get well assignment
  const WellStressAssignment* getWellAssignment(int wellId) const;
  WellStressAssignment* getWellAssignment(int wellId);

  // Remove well assignment
  void removeWellAssignment(int wellId);

  // The form every save stores and validates: the name trimmed of whitespace (" \t\n\v\f\r") and every
  // well entry with no pumping, monitoring, measured data or injection dropped. All such entries are dropped,
  // not only new ones, on purpose: they hold no data, and isValid would refuse the whole stress over one.
  Stress preparedForSave() const;

  // Check if well is assigned
  bool hasWell(int wellId) const;

  // Statistics
  int assignedNodeCount() const { return static_cast<int>(nodeBCAssignments.size()); }
  // Wells that are active and pump and/or monitor: the same wells the legend counts as assigned
  int assignedWellCount() const;
  // Validation
  bool isValid() const;
  std::string validationMessage() const;
  // Why saving this prepared stress over `previous` (the stored one) is refused, or "" when it can be saved.
  // A well entry with measurements but neither role is accepted when it equals the stored one apart from Active
  // (and pumping rates that were already all invalid), so legacy-repaired data can be kept and switched off.
  // `wellName` gives the name used in the message for a well id.
  std::string refusalOver(const Stress& previous, const std::function<std::string(int)>& wellName) const;
  // True when the name is not blank. Stored and saved names are trimmed first (see preparedForSave).
  bool hasValidName() const;
};

} // namespace Model