#include "Stress.h"
#include "WellStressAssignment.h"
#include <algorithm>
#include <iterator>

namespace Model {

// ========== Stress Implementation ==========

Stress::Stress() = default;

// ========== BC Assignments ==========

void Stress::assignBCToNode(const long nodeId, const int bcDefinitionId) {
  nodeBCAssignments[nodeId] = bcDefinitionId;
}


void Stress::removeBCFromNode(const long nodeId) {
  nodeBCAssignments.erase(nodeId);
}

void Stress::removeBCFromAllNodes(const int bcId) {
  // Remove all node assignments for this BC
  for (auto it = nodeBCAssignments.begin(); it != nodeBCAssignments.end();) {
    if (it->second == bcId) {
      it = nodeBCAssignments.erase(it);
    } else {
      ++it;
    }
  }
}

void Stress::clearBCAssignments() {
  nodeBCAssignments.clear();
}

// ========== Well Assignments ==========

void Stress::assignWell(const int wellId, const WellStressAssignment& assignment) {
  WellStressAssignment newAssignment = assignment;
  newAssignment.setWellId(wellId);
  wellAssignments[wellId] = newAssignment;
}

void Stress::removeWellAssignment(const int wellId) {
  wellAssignments.erase(wellId);
}

WellStressAssignment* Stress::getWellAssignment(const int wellId) {
  auto it = wellAssignments.find(wellId);
  return it != wellAssignments.end() ? &it->second : nullptr;
}

const WellStressAssignment* Stress::getWellAssignment(const int wellId) const {
  auto it = wellAssignments.find(wellId);
  return it != wellAssignments.end() ? &it->second : nullptr;
}

bool Stress::hasWell(const int wellId) const {
  return wellAssignments.contains(wellId);
}

int Stress::assignedWellCount() const {
  return static_cast<int>(
    std::count_if(wellAssignments.begin(), wellAssignments.end(),
                  [](const auto& p) {
                    return p.second.activeRole() != WellStressAssignment::Role::None;
                  })
  );
}

static constexpr const char* kWhitespace = " \t\n\v\f\r";

static bool isBlank(const std::string& s) {
  return s.find_first_not_of(kWhitespace) == std::string::npos;
}

Stress Stress::preparedForSave() const {
  Stress saved = *this;
  const auto first = name.find_first_not_of(kWhitespace);
  saved.name = first == std::string::npos ? "" : name.substr(first, name.find_last_not_of(kWhitespace) - first + 1);
  auto& wellAssignments = saved.wellAssignments;
  for (auto it = wellAssignments.begin(); it != wellAssignments.end();) {
    const auto& a = it->second;
    const bool empty = !a.hasFunction() && !a.hasFlowMeasurements() && !a.hasTransportMeasurements() &&
                       !a.hasInjectionConcentration();
    it = empty ? wellAssignments.erase(it) : std::next(it);
  }
  return saved;
}

// ========== Validation ==========

bool Stress::hasValidName() const {
  return !isBlank(name);
}

bool Stress::isValid() const {
  if (isBlank(name)) {
    return false;
  }

  // Validate all well assignments
  for (const auto& [wellId, assignment] : wellAssignments) {
    if (wellId < 0) {
      return false;
    }
    if (!assignment.isValid()) {
      return false;
    }
  }

  return true;
}

std::string Stress::validationMessage() const {
  if (isBlank(name)) return "The stress needs a name.";
  for (const auto& [wellId, assignment] : wellAssignments) {
    if (wellId < 0) return "Invalid well ID: " + std::to_string(wellId);
    if (!assignment.isValid()) return "Well " + std::to_string(wellId) + ": " + assignment.validationMessage();
  }
  return "Valid";
}

std::string Stress::refusalOver(const Stress& previous, const std::function<std::string(int)>& wellName) const {
  if (isBlank(name)) return "The stress needs a name.";
  for (const auto& [wellId, assignment] : wellAssignments) {
    if (wellId >= 0 && assignment.isValid()) continue;
    // Preserve retained measurements with neither role, including when the editor repairs the last pumping row.
    // Active may change, but the retained series may not be replaced with new measurements without a role.
    const auto stored = previous.wellAssignments.find(wellId);
    if (wellId >= 0 && !assignment.hasFunction() && assignment.seriesProblem().empty() &&
        stored != previous.wellAssignments.end()) {
      auto expected = stored->second;
      expected.setActive(assignment.isActive());
      if (expected.hasPumping() && !expected.isMonitoring()) {
        const auto& pumping = WellStressAssignment::series().front();
        const auto& rates = expected.pumpingRates();
        if (std::ranges::none_of(rates, [&pumping](const auto& point) { return pumping.pointProblem(point).empty(); })) {
          expected.setPumpingRates({});
        }
      }
      if (expected == assignment) continue;
    }
    return wellId < 0 ? "Invalid well ID: " + std::to_string(wellId)
                      : "Well '" + wellName(wellId) + "': " + assignment.validationMessage();
  }
  return "";
}

} // namespace Model