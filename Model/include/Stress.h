#pragma once

#include "ModelExport.h"
#include "WellStressAssignment.h"
#include <string>
#include <map>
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
  void clearWellAssignments();
  // Get well assignment
  const WellStressAssignment* getWellAssignment(int wellId) const;
  WellStressAssignment* getWellAssignment(int wellId);

  // Remove well assignment
  void removeWellAssignment(int wellId);

  // Remove assignments with no pumping and no monitoring. They read as Not Assigned and carry no data.
  void dropUnusedWellAssignments();

  // Check if well is assigned
  bool hasWell(int wellId) const;

  // Get all assigned wells
  std::vector<int> getAssignedWellIds() const;

  // Statistics
  int assignedNodeCount() const { return static_cast<int>(nodeBCAssignments.size()); }
  // Wells that are active and pump and/or monitor: the same wells the legend counts as assigned
  int assignedWellCount() const;
  // Validation
  bool isValid() const;
  std::string validationMessage() const;
};

} // namespace Model