#include "StressData.h"
#include "AxisCoordinates.h"
#include "GridData.h"
#include "SimulationMesh.h"
#include "WellNodeMap.h"
#include "BoundaryConditionData.h"
#include <algorithm>
#include <array>
#include <iterator>
#include <limits>
#include <map>
#include <QFile>
#include <QTextStream>
#include "SimulationFileWrite.h"
#include <QString>

namespace Model {

StressData::StressData() {
  resetToDefault();
}

void StressData::resetToDefault() {
  stresses_.clear(); // so nextStressName() yields the first name
  Stress defaultStress;
  defaultStress.id = 0;
  defaultStress.name = nextStressName();
  stresses_.assign(1, defaultStress);
  nextStressId_ = 1;
  currentStressId_ = 0;
  emit stressesChanged();
  emit currentStressChanged(0);
}

std::string StressData::nextStressName() const {
  for (size_t n = stresses_.size() + 1;; ++n) {
    const std::string name = QString("Stress%1").arg(n, 2, 10, QChar('0')).toStdString();
    const bool used = std::any_of(stresses_.begin(), stresses_.end(), [&](const Stress& s) { return s.name == name; });
    if (!used) return name;
  }
}

void StressData::updateStress(const int stressId, const Stress& stress) {
  auto it = findStress(stressId);
  if (it != stresses_.end()) {
    Stress updated = stress;
    updated.id = stressId; // Preserve ID
    *it = updated;
    emit stressesChanged();
  }
}

StressData::BCAssignmentSnapshot StressData::removeBCFromAllStresses(const int bcId) {
  BCAssignmentSnapshot removed;
  for (auto& stress : stresses_) {
    for (const auto& [nodeId, assignedBCId] : stress.nodeBCAssignments) {
      if (assignedBCId == bcId) removed[stress.id][nodeId] = bcId;
    }
    stress.removeBCFromAllNodes(bcId);
  }
  return removed;
}

void StressData::restoreBCAssignments(const BCAssignmentSnapshot& snapshot) {
  for (const auto& [stressId, nodes] : snapshot) {
    if (auto* stress = getStress(stressId)) {
      for (const auto& [nodeId, bcId] : nodes) stress->nodeBCAssignments[nodeId] = bcId;
    }
  }
}

void StressData::setNodeBCs(const int stressId, const std::vector<long>& nodeIds, const int bcId) {
  auto* stress = getStress(stressId);
  if (!stress) return;
  for (const long nodeId : nodeIds) {
    if (bcId < 0) {
      stress->removeBCFromNode(nodeId);
    } else {
      stress->assignBCToNode(nodeId, bcId);
    }
  }
}

void StressData::restoreNodeBCs(const int stressId, const std::vector<long>& nodeIds,
                                const std::map<long, int>& before) {
  auto* stress = getStress(stressId);
  if (!stress) return;
  for (const long nodeId : nodeIds) {
    if (const auto it = before.find(nodeId); it != before.end()) {
      stress->nodeBCAssignments[nodeId] = it->second;
    } else {
      stress->nodeBCAssignments.erase(nodeId);
    }
  }
}

void StressData::swapBCAssignments(BCAssignmentSnapshot& snapshot) {
  for (auto& stress : stresses_) {
    if (const auto it = snapshot.find(stress.id); it != snapshot.end()) {
      stress.nodeBCAssignments.swap(it->second);
    } else {
      stress.nodeBCAssignments.clear();
    }
  }
}

const Stress* StressData::getStress(const int stressId) const {
  auto it = findStress(stressId);
  return it != stresses_.end() ? &*it : nullptr;
}

void StressData::clearAllBCAssignments() {
  for (auto& stress : stresses_) {
    stress.nodeBCAssignments.clear();
  }
}

Stress* StressData::getStress(const int stressId) {
  auto it = findStress(stressId);
  return it != stresses_.end() ? &*it : nullptr;
}

int StressData::indexOf(const int stressId) const {
  return static_cast<int>(std::ranges::find(stresses_, stressId, &Stress::id) - stresses_.begin());
}

bool StressData::moveStress(const int stressId, int newPosition) {
  auto it = findStress(stressId);
  if (it == stresses_.end())
    return false;

  newPosition = std::clamp(newPosition, 0, static_cast<int>(stresses_.size()) - 1);
  if (std::distance(stresses_.begin(), it) == newPosition)
    return false; // already there: the order does not change

  // Option 1: std::rotate (best for container reordering)
  if (std::distance(stresses_.begin(), it) < newPosition) {
    std::rotate(it, it + 1, stresses_.begin() + newPosition + 1);
  } else {
    std::rotate(stresses_.begin() + newPosition, it, it + 1);
  }
  emit stressesChanged();
  return true;
}

bool StressData::isValid() const {
  for (const auto& stress : stresses_) {
    if (!stress.isValid())
      return false;
  }
  return true;
}

void StressData::setCurrentStress(const int stressId) {
  for (const auto& stress : stresses_) {
    if (stress.id == stressId) {
      if (currentStressId_ != stressId) {
        // ✅ Only emit if changed
        currentStressId_ = stressId;
        emit currentStressChanged(stressId);
      }
      return;
    }
  }
  // If not found, set to -1
  if (currentStressId_ != -1) {
    // ✅ Only emit if changed
    currentStressId_ = -1;
    emit currentStressChanged(-1);
  }
}

const Stress* StressData::getCurrentStress() const {
  // No cache: a function-local static would outlive this StressData and go stale on any add/remove.
  return currentStressId_ == -1 ? nullptr : getStress(currentStressId_);
}

Stress* StressData::getCurrentStress() {
  return const_cast<Stress*>(static_cast<const StressData*>(this)->getCurrentStress());
}

std::vector<Stress>::iterator StressData::findStress(int stressId) {
  return std::find_if(stresses_.begin(), stresses_.end(), [stressId](const Stress& s) { return s.id == stressId; });
}

std::vector<Stress>::const_iterator StressData::findStress(int stressId) const {
  return std::find_if(stresses_.begin(), stresses_.end(), [stressId](const Stress& s) { return s.id == stressId; });
}

bool StressData::canRemoveStress([[maybe_unused]] int stressId) const {
  return stresses_.size() > 1;
}

bool StressData::removeStress(const int stressId) {
  if (stresses_.size() <= 1) {
    return false;
  }

  auto it = findStress(stressId);
  if (it == stresses_.end()) {
    return false;
  }

  stresses_.erase(it);

  // If we removed the current stress, select another
  if (currentStressId_ == stressId) {
    if (!stresses_.empty()) {
      int newStressId = stresses_[0].id;
      currentStressId_ = newStressId;
      emit currentStressChanged(newStressId);
    }
  }
  emit stressesChanged();
  return true;
}

int StressData::addStress(const Stress& stress) {
  Stress newStress = stress;
  newStress.id = nextStressId_++;

  stresses_.push_back(newStress);

  //  If this is the first stress, automatically select it
  if (stresses_.size() == 1) {
    currentStressId_ = newStress.id;
  }
  emit stressesChanged();
  return newStress.id;
}

void StressData::clearAll() {
  stresses_.clear();
  nextStressId_ = 1;
  currentStressId_ = -1; //  Reset current stress
  emit stressesChanged();
  emit currentStressChanged(-1);
}

void StressData::directAddStress(const Stress& stress) {
  stresses_.push_back(stress);
  nextStressId_ = std::max(nextStressId_, stress.id + 1);
}

void StressData::removeWellFromAllStresses(const int wellId) {
  for (auto& stress : stresses_) {
    stress.removeWellAssignment(wellId);
  }
}

void StressData::clearAllWellAssignments() {
  for (auto& stress : stresses_) {
    stress.wellAssignments.clear();
  }
  emit stressesChanged(); // the stress table shows per-stress well counts
}

namespace {

template <typename Visitor>
void visitMonitoringWells(const Stress& stress, const WellData& wellData, const WellNodeMap& nodes,
                          Visitor visit) {
  for (const auto& [wellId, assignment] : stress.wellAssignments) {
    const auto* well = wellData.getWell(wellId);
    if (!well || !assignment.isMonitoring() || !assignment.isActive()) continue;
    const auto node = nodes.solverNode(*well);
    if (node != 0) visit(node, *well, assignment);
  }
}

QString quoted(const std::string& name) {
  return '"' + QString::fromStdString(name).replace('"', "\"\"") + '"';
}

// Step lookup: the last value at or before `time`, or 0 before the first entry.
double valueAt(const std::vector<TimeValue>& series, const double time) {
  double value = 0.0;
  for (const auto& tv : series) {
    if (tv.time > time) break;
    value = tv.value;
  }
  return value;
}

template <typename Visitor>
void visitBoundaryRecords(const std::vector<Stress>& stresses, const SimulationMesh& mesh,
                          Visitor visit) {
  if (stresses.empty()) return;
  for (const auto& [nodeId, bcId] : stresses.front().nodeBCAssignments) {
    const auto node = mesh.nodeNumber(nodeId);
    if (node != 0) visit(node, bcId);
  }
}

} // namespace

std::vector<StressData::MonitoringNodeConflict> StressData::monitoringNodeConflicts(
    const WellData& wellData, const GridData& gridData, const SimulationMesh& mesh) const {
  std::vector<MonitoringNodeConflict> conflicts;
  const WellNodeMap nodes(gridData, mesh);
  for (const auto& stress : stresses_) {
    std::map<vtkIdType, std::vector<std::string>> byNode;
    visitMonitoringWells(stress, wellData, nodes, [&](vtkIdType node, const WellDefinition& well,
                                                      const WellStressAssignment&) {
      byNode[node].push_back(well.name());
    });
    for (auto& [node, names] : byNode)
      if (names.size() > 1) conflicts.push_back({stress.name, node, std::move(names)});
  }
  return conflicts;
}

size_t StressData::exportBoundaryNodeCount(const SimulationMesh& mesh) const {
  size_t count = 0;
  visitBoundaryRecords(stresses_, mesh, [&](vtkIdType, int) { ++count; });
  return count;
}

// The solver reads one boundary set for the whole run, so the first stress supplies it.
// boundary.dat row: node kode kodec 0 0 0. bc.dat row: node head flux concentration concentrationFlux.
// kode: 1 specified head, 0 specified flux or none (-1 would be a unit-gradient drainage face, 3D_matrix.f:2939;
// the solver also reads flux where kode is -2, but the writer never emits -2).
// kodec: 1 specified concentration, else 0 (concentration flux, or no transport BC).
// Mirrors solver/src code/input.f:965-988 (q read where kode is 0, concp where kodec is 1, solflx where kodec is 0).
bool StressData::exportBoundaryFiles(const std::string& boundaryPath, const std::string& bcPath,
                                     const BoundaryConditionData& bcData, std::string& errorMessage,
                                     const SimulationMesh& mesh) const {
  QFile boundary(QString::fromStdString(boundaryPath));
  QFile bc(QString::fromStdString(bcPath));
  if (!openSimulationFile(boundary, "boundary.dat", errorMessage)) {
    return false;
  }
  if (!openSimulationFile(bc, "bc.dat", errorMessage)) {
    return false;
  }

  QTextStream boundaryOut(&boundary), bcOut(&bc);
  boundaryOut.setRealNumberPrecision(std::numeric_limits<double>::max_digits10);
  bcOut.setRealNumberPrecision(std::numeric_limits<double>::max_digits10);
  std::vector<std::pair<vtkIdType, int>> records;
  visitBoundaryRecords(stresses_, mesh, [&](vtkIdType node, int bcId) {
    records.emplace_back(node, bcId);
  });
  boundaryOut << records.size() << '\n';
  bcOut << records.size() << '\n';

  for (const auto& [node, bcId] : records) {
    int kode = 0, kodec = 0;
    double head = 0.0, flux = 0.0, concentration = 0.0, concentrationFlux = 0.0;
    if (const auto* condition = bcData.getBC(bcId)) {
      const auto type = condition->getType();
      if (bcTypeUsesFlow(type)) {
        const double value = condition->getFlowBC().getValueAtTime(0.0);
        if (bcTypeFlowIsHead(type)) {
          kode = 1;
          head = value;
        } else {
          flux = value;
        }
      }
      if (bcTypeUsesTransport(type)) {
        const double value = condition->getTransportBC().getValueAtTime(0.0);
        // The solver takes the concentration only where kodec is 1, and the flux only where it is 0.
        if (bcTypeTransportIsFlux(type)) concentrationFlux = value;
        else {
          kodec = 1;
          concentration = value;
        }
      }
    }
    boundaryOut << node << ' ' << kode << ' ' << kodec << " 0 0 0\n";
    bcOut << node << ' ' << head << ' ' << flux << ' ' << concentration << ' ' << concentrationFlux << '\n';
  }
  const bool boundaryOk = finishSimulationFile(boundaryOut, boundary, errorMessage);
  std::string bcError;
  const bool bcOk = finishSimulationFile(bcOut, bc, bcError);
  if (boundaryOk && !bcOk) errorMessage = bcError;
  return boundaryOk && bcOk;
}

// One row per pumping-rate entry, each lasting until the next entry (the last until `endTime`).
bool StressData::exportSourcesFile(const std::string& filepath, const WellData& wellData, const GridData& gridData,
                                   const SimulationMesh& mesh, const bool hasTransport, const bool pulse, const double endTime,
                                   std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!openSimulationFile(file, "sources.dat", errorMessage)) {
    return false;
  }

  const WellNodeMap nodes(gridData, mesh);
  QTextStream out(&file);
  out.setRealNumberPrecision(std::numeric_limits<double>::max_digits10);
  out << stresses_.size() << '\n' << (pulse ? 1 : 0) << '\n';

  for (const auto& stress : stresses_) {
    QString rows;
    QTextStream rowStream(&rows);
    rowStream.setRealNumberPrecision(std::numeric_limits<double>::max_digits10);
    qsizetype count = 0;

    for (const auto& [wellId, assignment] : stress.wellAssignments) {
      const auto* well = wellData.getWell(wellId);
      if (!well || !assignment.hasPumping() || !assignment.isActive()) continue;
      const auto node = nodes.solverNode(*well);
      if (node == 0) continue;

      const auto& rates = assignment.pumpingRates();
      for (size_t i = 0; i < rates.size(); ++i) {
        const double start = rates[i].time;
        const double end = i + 1 < rates.size() ? rates[i + 1].time : std::max(endTime, start);
        const double concentration =
            hasTransport ? valueAt(assignment.injectionConcentrations(), start) : 0.0;
        rowStream << node << ' ' << rates[i].value << ' ' << concentration << ' ' << start << ' ' << end << ' '
                  << start << ' ' << end << ' ' << quoted(well->name()) << '\n';
        ++count;
      }
    }
    out << count << '\n' << rows;
  }

  return finishSimulationFile(out, file, errorMessage);
}

// obwell.dat: per stress, "stress-number count" then "node name" for each monitoring well.
bool StressData::exportMonitoringFile(const std::string& filepath, const WellData& wellData,
                                      const GridData& gridData, const SimulationMesh& mesh,
                                      std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!openSimulationFile(file, "obwell.dat", errorMessage)) {
    return false;
  }

  const WellNodeMap nodes(gridData, mesh);
  QTextStream out(&file);
  int stressNumber = 0;
  for (const auto& stress : stresses_) {
    QString rows;
    QTextStream rowStream(&rows);
    qsizetype count = 0;
    visitMonitoringWells(stress, wellData, nodes, [&](qsizetype node, const WellDefinition& well,
                                                    const WellStressAssignment&) {
      rowStream << node << ' ' << quoted(well.name()) << '\n';
      ++count;
    });
    out << ++stressNumber << ' ' << count << '\n' << rows;
  }

  return finishSimulationFile(out, file, errorMessage);
}

// InvObs.dat: per stress, "stress-number count" then one row per node and time:
// node name time head fluxX fluxY moisture [concentration].
bool StressData::exportObservationFile(const std::string& filepath, const WellData& wellData,
                                       const GridData& gridData, const SimulationMesh& mesh, const bool hasTransport,
                                       std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!openSimulationFile(file, "InvObs.dat", errorMessage)) {
    return false;
  }

  const WellNodeMap nodes(gridData, mesh);
  QTextStream out(&file);
  int stressNumber = 0;

  for (const auto& stress : stresses_) {
    QString records;
    QTextStream rows(&records);
    rows.setRealNumberPrecision(std::numeric_limits<double>::max_digits10);
    qsizetype count = 0;

    visitMonitoringWells(stress, wellData, nodes, [&](qsizetype node, const WellDefinition& well,
                                                    const WellStressAssignment& assignment) {
      std::map<double, std::array<double, 5>> measurements;
      const auto collect = [&](const std::vector<TimeValue>& series, const size_t column) {
        for (const auto& tv : series) measurements[tv.time][column] = tv.value;
      };
      collect(assignment.measuredHeads(), 0);
      collect(assignment.measuredFluxX(), 1);
      collect(assignment.measuredFluxY(), 2);
      collect(assignment.measuredMoisture(), 3);
      if (hasTransport) collect(assignment.measuredConcentrations(), 4);

      for (const auto& [time, values] : measurements) {
        const auto& [head, fluxX, fluxY, moisture, concentration] = values;
        rows << node << ' ' << quoted(well.name()) << ' ' << time << ' ' << head << ' ' << fluxX << ' '
             << fluxY << ' ' << moisture;
        if (hasTransport) rows << ' ' << concentration;
        rows << '\n';
        ++count;
      }
    });

    out << ++stressNumber << ' ' << count << '\n' << records;
  }

  return finishSimulationFile(out, file, errorMessage);
}

} // namespace Model
