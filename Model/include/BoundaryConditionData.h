#pragma once

#include "ModelExport.h"
#include <string>
#include <vector>
#include <map>
#include <QObject>

namespace Model {

/**
 * @brief Boundary condition type enumeration
 */
enum class BCType {
  Head, // Specified head (Dirichlet for flow)
  Flux, // Specified flux (Neumann for flow)
  Concentration, // Specified concentration (Dirichlet for transport)
  ConcFlux, // Specified concentration flux (Neumann for transport)
  HeadConc, // Combined head and concentration
  FluxConc // Combined flux and concentration flux
};

/**
 * @brief Convert BCType to string
 */
MODEL_EXPORT std::string bcTypeToString(BCType type);

/**
 * @brief Convert string to BCType
 */
MODEL_EXPORT BCType stringToBCType(const std::string& str);

/**
 * @brief Long, user-facing name of a type for the status line, e.g. "Concentration Flux".
 * bcTypeToString is the short name saved in files and shown in the BC list; do not use this one to save.
 */
MODEL_EXPORT std::string bcTypeLabel(BCType type);

/** @brief Whether this type has flow (Head/Flux) fields; the combined types do too. */
MODEL_EXPORT bool bcTypeUsesFlow(BCType type);

/** @brief Whether this type has transport (concentration) fields; the combined types do too. */
MODEL_EXPORT bool bcTypeUsesTransport(BCType type);

/** @brief True if the flow field is a head (Head, Head/Conc.); false for flux types and types with no flow field. */
MODEL_EXPORT bool bcTypeFlowIsHead(BCType type);

/** @brief True if the transport field is a concentration flux (Conc. Flux); false for the other types. */
MODEL_EXPORT bool bcTypeTransportIsFlux(BCType type);

/** @brief Number of BCType values; valid types are 0 .. bcTypeCount()-1. */
MODEL_EXPORT int bcTypeCount();

/**
 * @brief Single boundary condition definition with time-varying values
 */
struct MODEL_EXPORT BCDefinition {
  bool active{true}; // Is this BC component active?
  std::map<double, double> values; // Time -> Value mapping

  BCDefinition();
  explicit BCDefinition(double constantValue);
  bool operator==(const BCDefinition&) const = default;

  // Get value at specific time (interpolated if necessary)
  double getValueAtTime(double time) const;

  // Set constant value
  void setConstantValue(double value);

  // Add time-varying value
  void addTimeValue(double time, double value);

  // Clear all values
  void clear();
};

/**
* @brief Complete boundary condition entry
*/
class MODEL_EXPORT BoundaryCondition {
public:
  BoundaryCondition();
  explicit BoundaryCondition(const std::string& name, BCType type);
  ~BoundaryCondition() = default;

  // ========== Basic Properties ==========
  int getId() const { return id_; }
  void setId(const int id) { id_ = id; }

  const std::string& getName() const { return name_; }
  void setName(const std::string& name) { name_ = name; }

  BCType getType() const { return type_; }
  void setType(const BCType type) { type_ = type; }

  // ========== Color (for visualization) ==========
  void setColor(unsigned char r, unsigned char g, unsigned char b);
  void getColor(unsigned char& r, unsigned char& g, unsigned char& b) const;

  // ========== BC Definitions ==========
  BCDefinition& getFlowBC() { return flowBC_; }
  const BCDefinition& getFlowBC() const { return flowBC_; }

  BCDefinition& getTransportBC() { return transportBC_; }
  const BCDefinition& getTransportBC() const { return transportBC_; }

  // ========== Validation ==========
  bool isValid() const;
  std::string getValidationMessage() const;

  // ========== Serialization ==========
  void serialize(std::ostream& out) const;
  bool deserialize(std::istream& in);

  bool operator==(const BoundaryCondition&) const = default;

private:
  int id_{0};
  std::string name_;
  BCType type_{BCType::Head};
  unsigned char color_[3]{128, 128, 128}; // RGB color

  BCDefinition flowBC_; // For Head, Flux, or flow component
  BCDefinition transportBC_; // For Concentration, ConcFlux, or transport component
};

/**
 * @brief Boundary condition database manager
 * 
 * Manages only BC definitions. Node assignments are managed per-stress in Stress class.
 * Emits signals when BCs are modified to update observers.
 */
class MODEL_EXPORT BoundaryConditionData : public QObject {
  Q_OBJECT

public:
  void swapData(BoundaryConditionData& other) noexcept {
    boundaryConditions_.swap(other.boundaryConditions_);
    std::swap(nextBCId_, other.nextBCId_);
  }
  BoundaryConditionData();
  ~BoundaryConditionData() override = default;

  // ========== BC Management ==========

  // Add new BC (returns assigned ID)
  int addBC(const BoundaryCondition& bc);
  int nextBCId() const { return nextBCId_; }
  void restoreNextBCId(int id) { nextBCId_ = id; }

  // Remove BC (caller must handle removing assignments from stresses)
  bool removeBC(int bcId);
  // ADD: Update existing BC
  bool updateBC(int bcId, const BoundaryCondition& updated);
  // Get BC by ID
  BoundaryCondition* getBC(int id);
  const BoundaryCondition* getBC(int id) const;

  // Get all BCs
  std::vector<BoundaryCondition>& getAllBCs() { return boundaryConditions_; }
  const std::vector<BoundaryCondition>& getAllBCs() const { return boundaryConditions_; }

  // Get BC count
  int bcCount() const { return static_cast<int>(boundaryConditions_.size()); }

  // Clear all BCs
  void clearBCs();

  // Generate next BC name (BC1, BC2, BC3...)
  std::string generateNextBCName() const;

  // ========== Statistics (requires current stress) ==========

  // Count nodes with specific BC in given stress
  static int countNodesWithBC(int bcId, const std::map<long, int>& nodeAssignments);

  // ========== Validation ==========
  bool isValid() const;
  std::string getValidationMessage() const;

  // ========== Serialization ==========
  void serialize(std::ostream& out) const;
  bool deserialize(std::istream& in);

  // ========== Clear Operations ==========

  // For deserialization: add BC with its existing ID preserved
  void directAddBC(const BoundaryCondition& bc);
signals:
  /**
   * @brief Emitted when BC definitions change (add/remove/update properties)
   * Triggers: Legend update, BC combo box refresh, BC list refresh
   */
  void bcsChanged();

  /**
   * @brief Emitted when node-to-BC assignments change
   * Note: Node assignments are in Stress objects, so this signal
   * is emitted by StressData when node assignments change
   */
  void bcAssignmentsChanged();

private:
  std::vector<BoundaryCondition> boundaryConditions_;
  int nextBCId_{1};
};

} // namespace Model
