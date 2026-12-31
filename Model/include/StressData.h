#pragma once

#include "ModelExport.h"
#include "Stress.h"
#include <map>
#include <vector>
#include <string>
#include "WellData.h"
#include <QObject>

namespace Model {

// Forward declaration
class GridData;
class BoundaryConditionData;
class SimulationMesh;

/**
 * @brief Container for stress scenario management
 * Manages multiple stress scenarios (different pumping test setups)
 */
class MODEL_EXPORT StressData : public QObject {
  Q_OBJECT

public:
  void swapData(StressData& other) noexcept {
    stresses_.swap(other.stresses_);
    std::swap(nextStressId_, other.nextStressId_);
    std::swap(currentStressId_, other.currentStressId_);
  }
  StressData();
  ~StressData() override = default;

  // ========== Stress Management ==========

  // Add new stress and return its ID
  int addStress(const Stress& stress);

  // Next default name: "Stress" + count + 1 (two digits), skipping any name already in use
  std::string nextStressName() const;

  // Update existing stress
  void updateStress(int stressId, const Stress& stress);

  // boundary.dat and bc.dat from the first stress (the solver reads a single boundary set).
  bool exportBoundaryFiles(const std::string& boundaryPath, const std::string& bcPath,
                           const BoundaryConditionData& bcData, std::string& errorMessage,
                           const SimulationMesh& mesh) const;
  size_t exportBoundaryNodeCount(const SimulationMesh& mesh) const;
  // Active monitoring wells of one stress that snap to the same Node; the solver rejects them in InvObs.dat.
  struct MonitoringNodeConflict {
    std::string stressName;
    long long node;
    std::vector<std::string> wellNames;
  };
  std::vector<MonitoringNodeConflict> monitoringNodeConflicts(const WellData& wellData, const GridData& gridData,
                                                              const SimulationMesh& mesh) const;
  bool exportSourcesFile(const std::string& filepath, const WellData& wellData, const GridData& gridData,
                         const SimulationMesh& mesh, bool hasTransport, bool pulse, double endTime,
                         std::string& errorMessage) const;
  bool exportMonitoringFile(const std::string& filepath, const WellData& wellData, const GridData& gridData,
                            const SimulationMesh& mesh, std::string& errorMessage) const;
  bool exportObservationFile(const std::string& filepath, const WellData& wellData,
                             const GridData& gridData, const SimulationMesh& mesh, bool hasTransport,
                             std::string& errorMessage) const;
  // Get stress by ID
  const Stress* getStress(int stressId) const;
  Stress* getStress(int stressId);

  // Get all stresses
  const std::vector<Stress>& getAllStresses() const { return stresses_; }

  // Reorder stresses
  bool moveStress(int stressId, int newPosition); // false when the order does not change
  int indexOf(int stressId) const; // position in the order, or the stress count when absent

  // ========== Statistics ==========

  int getStressCount() const { return static_cast<int>(stresses_.size()); }

  // ========== Validation ==========

  bool isValid() const;

  // ========== Clear ==========

  void clearAll();
  // Back to the single default stress, in place (listeners stay connected).
  void resetToDefault();
  // Clear BC assignments from all stresses
  void clearAllBCAssignments();
  // Current stress management
  void setCurrentStress(int stressId);
  int getCurrentStressId() const { return currentStressId_; }
  const Stress* getCurrentStress() const;
  Stress* getCurrentStress();
  // Remove stress with validation
  bool removeStress(int stressId); // Changed return type to bool

  // NEW: Check if stress can be removed
  bool canRemoveStress(int stressId) const;
  void removeWellFromAllStresses(int wellId);
  void clearAllWellAssignments();

  // Node-to-BC assignments, per stress id (node id -> BC id). The undo commands and the grid-state swap write
  // through the methods below. Stress::nodeBCAssignments is still public: ProjectCodec and EditStressCommand
  // write it directly. removeBCFromAllStresses guarantees a removed BC leaves no assignment behind.
  using BCAssignmentSnapshot = std::map<int, std::map<long, int>>;
  // Drops every assignment of `bcId` and returns what was dropped, for restoreBCAssignments.
  BCAssignmentSnapshot removeBCFromAllStresses(int bcId);
  void restoreBCAssignments(const BCAssignmentSnapshot& snapshot);
  // Assigns `bcId` to the nodes of one stress, or clears them when `bcId` is negative.
  void setNodeBCs(int stressId, const std::vector<long>& nodeIds, int bcId);
  // Puts the nodes back to `before` (node -> BC); a node absent from it ends up unassigned.
  void restoreNodeBCs(int stressId, const std::vector<long>& nodeIds, const std::map<long, int>& before);
  // Swaps each stress's assignments with its entry in `snapshot`; a stress without an entry ends up empty.
  void swapBCAssignments(BCAssignmentSnapshot& snapshot);

  // For deserialization: add stress with its existing ID preserved
  void directAddStress(const Stress& stress);
signals:
  /**
   * @brief Emitted when stress definitions change (add/remove/update/reorder)
   * Triggers: Stress list refresh, control panel update
   */
  void stressesChanged();

  /**
   * @brief Emitted when the current stress selection changes
   * Triggers: UI update to show active stress, BC/well visualization update
   */
  void currentStressChanged(int stressId);

private:
  std::vector<Stress> stresses_;
  int nextStressId_{1};
  int currentStressId_{-1}; // -1 means no stress selected

  // Helper: Find stress by ID
  std::vector<Stress>::iterator findStress(int stressId);
  std::vector<Stress>::const_iterator findStress(int stressId) const;
};

} // namespace Model
