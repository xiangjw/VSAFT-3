#include "StressData.h"
#include "AxisCoordinates.h"
#include "GridData.h"
#include <algorithm>
#include <array>
#include <iterator>
#include <limits>
#include <map>
#include <QFile>
#include <QTextStream>
#include <QString>

namespace Model {

StressData::StressData() {
  resetToDefault();
}

void StressData::resetToDefault() {
  Stress defaultStress;
  defaultStress.id = 0;
  defaultStress.name = "Stress01";
  defaultStress.active = true;
  stresses_.assign(1, defaultStress);
  nextStressId_ = 1;
  currentStressId_ = 0;
  emit stressesChanged();
  emit currentStressChanged(0);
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

void StressData::removeBCFromAllStresses(const int bcId) {
  for (auto& stress : stresses_) {
    stress.removeBCFromAllNodes(bcId);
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

void StressData::moveStress(const int stressId, int newPosition) {
  auto it = findStress(stressId);
  if (it == stresses_.end())
    return;

  newPosition = std::clamp(newPosition, 0, static_cast<int>(stresses_.size()) - 1);

  // Option 1: std::rotate (best for container reordering)
  if (std::distance(stresses_.begin(), it) < newPosition) {
    std::rotate(it, it + 1, stresses_.begin() + newPosition + 1);
  } else {
    std::rotate(stresses_.begin() + newPosition, it, it + 1);
  }
  emit stressesChanged();
}

bool StressData::isValid() const {
  for (const auto& stress : stresses_) {
    if (!stress.isValid())
      return false;
  }
  return true;
}

std::string StressData::validationMessage() const {
  for (const auto& stress : stresses_) {
    if (!stress.isValid()) {
      return "Stress '" + stress.name + "': " + stress.validationMessage();
    }
  }
  return "Valid";
}

void StressData::setCurrentStress(const int stressId) {
  for (const auto& stress : stresses_) {
    if (stress.id == stressId) {
      if (currentStressId_ != stressId) {
        // ✅ Only emit if changed
        currentStressId_ = stressId;
        emit currentStressChanged(stressId); // ✅ ADD THIS
      }
      return;
    }
  }
  // If not found, set to -1
  if (currentStressId_ != -1) {
    // ✅ Only emit if changed
    currentStressId_ = -1;
    emit currentStressChanged(-1); // ✅ ADD THIS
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
      emit currentStressChanged(newStressId); // ✅ ADD THIS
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
  emit stressesChanged(); // ✅ ADD THIS
  emit currentStressChanged(-1); // ✅ ADD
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

bool StressData::exportBoundaryFile(const std::string& filepath, std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create boundary.dat: " + file.errorString().toStdString();
    return false;
  }

  QTextStream out(&file);
  out << stresses_.size() << "\n";
  if (out.status() != QTextStream::Ok) {
    errorMessage = "Write error in boundary.dat";
    return false;
  }

  for (const auto& stress : stresses_) {
    const auto& bcAssignments = stress.nodeBCAssignments;
    out << bcAssignments.size() << "\n";

    for (const auto& [nodeId, bcId] : bcAssignments) {
      out << QString::number(nodeId + 1).rightJustified(8) << QString::number(bcId).rightJustified(8) << "\n";
    }
  }

  return true;
}

bool StressData::exportSourcesFile(const std::string& filepath, const WellData& wellData, const bool hasTransport,
                                   std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create sources.dat";
    return false;
  }

  QTextStream out(&file);
  out << stresses_.size() << "\n";

  for (const auto& stress : stresses_) {
    QString wellDataStr;
    QTextStream wellStream(&wellDataStr);
    int wellCount = 0;

    const auto& wellAssignments = stress.wellAssignments;
    for (const auto& [wellId, assignment] : wellAssignments) {
      const auto* well = wellData.getWell(wellId);
      if (!well)
        continue;

      if (assignment.hasPumping() && assignment.isActive()) {
        wellCount++;
        wellStream << "\"" << QString::fromStdString(well->name()) << "\"\n";

        int numSeries = 1;
        if (hasTransport && assignment.hasInjectionConcentration()) {
          numSeries++;
        }
        wellStream << numSeries << "\n";

        // Flow data
        wellStream << "0\n";
        wellStream << assignment.pumpingRates().size() << "\n";
        for (const auto& TimeValue : assignment.pumpingRates()) {
          wellStream << QString::number(TimeValue.time, 'G', 5).rightJustified(15)
              << QString::number(TimeValue.value, 'G', 5).rightJustified(15) << "\n";
        }

        // Concentration data
        if (hasTransport && assignment.hasInjectionConcentration()) {
          wellStream << "1\n";
          wellStream << assignment.injectionConcentrations().size() << "\n";
          for (const auto& TimeValue : assignment.injectionConcentrations()) {
            wellStream << QString::number(TimeValue.time, 'G', 5).rightJustified(15)
                << QString::number(TimeValue.value, 'G', 5).rightJustified(15) << "\n";
          }
        }
      }
    }

    out << wellCount << "\n";
    out << wellDataStr;
  }

  return true;
}

bool StressData::exportMonitoringFile(const std::string& filepath, const WellData& wellData, const bool hasTransport,
                                      std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create obwell.dat";
    return false;
  }

  QTextStream out(&file);
  out << stresses_.size() << "\n";

  for (const auto& stress : stresses_) {
    QString obDataStr;
    QTextStream obStream(&obDataStr);
    int obCount = 0;

    const auto& wellAssignments = stress.wellAssignments;
    for (const auto& [wellId, assignment] : wellAssignments) {
      const auto* well = wellData.getWell(wellId);
      if (!well)
        continue;

      if (assignment.isMonitoring() && assignment.isActive()) {
        obCount++;
        obStream << "\"" << QString::fromStdString(well->name()) << "\"\n";

        // Count number of time series to output
        int numSeries = 0;
        if (assignment.hasMeasuredHead())
          numSeries++;
        if (assignment.hasMeasuredMoisture())
          numSeries++;
        if (hasTransport && assignment.hasMeasuredConcentration())
          numSeries++;

        obStream << numSeries << "\n";

        // Output head measurements (series type 0)
        if (assignment.hasMeasuredHead()) {
          obStream << "0\n";
          obStream << assignment.measuredHeads().size() << "\n";
          for (const auto& tv : assignment.measuredHeads()) {
            obStream << QString::number(tv.time, 'G', 5).rightJustified(15)
                << QString::number(tv.value, 'G', 5).rightJustified(15) << "\n";
          }
        }

        // Output moisture measurements (series type 1)
        if (assignment.hasMeasuredMoisture()) {
          obStream << "1\n";
          obStream << assignment.measuredMoisture().size() << "\n";
          for (const auto& tv : assignment.measuredMoisture()) {
            obStream << QString::number(tv.time, 'G', 5).rightJustified(15)
                << QString::number(tv.value, 'G', 5).rightJustified(15) << "\n";
          }
        }

        // Output concentration measurements (series type 2)
        if (hasTransport && assignment.hasMeasuredConcentration()) {
          obStream << "2\n";
          obStream << assignment.measuredConcentrations().size() << "\n";
          for (const auto& tv : assignment.measuredConcentrations()) {
            obStream << QString::number(tv.time, 'G', 5).rightJustified(15)
                << QString::number(tv.value, 'G', 5).rightJustified(15) << "\n";
          }
        }
      }
    }

    out << obCount << "\n";
    out << obDataStr;
  }

  return true;
}

bool StressData::exportObservationFile(const std::string& filepath, const WellData& wellData,
                                       const GridData& gridData, const bool hasTransport,
                                       std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create invobs.dat";
    return false;
  }

  QTextStream out(&file);

  // node.dat uses the refined GridBuilder coordinates with X changing fastest.
  const auto xs = axisCoordinates(gridData.originX(), gridData.xSpacing(), gridData.xRefinement());
  const auto ys = axisCoordinates(gridData.originY(), gridData.ySpacing(), gridData.yRefinement());
  const auto zs = axisCoordinates(gridData.originZ(), gridData.zSpacing(), gridData.zRefinement());
  const auto nearestNode = [](const std::vector<double>& coords, const double value) -> qsizetype {
    if (!(value >= coords.front() && value <= coords.back())) return -1;
    const auto hi = std::lower_bound(coords.begin(), coords.end(), value);
    if (hi != coords.begin() && value - *(hi - 1) <= *hi - value) return hi - coords.begin() - 1;
    return hi - coords.begin();
  };

  for (const auto& stress : stresses_) {
    QString records;
    QTextStream rows(&records);
    rows.setRealNumberPrecision(std::numeric_limits<double>::max_digits10);
    qsizetype count = 0;

    for (const auto& [wellId, assignment] : stress.wellAssignments) {
      const auto* well = wellData.getWell(wellId);
      if (!well || !assignment.isMonitoring() || !assignment.isActive()) continue;

      const auto i = nearestNode(xs, well->x());
      const auto j = nearestNode(ys, well->y());
      const auto k = nearestNode(zs, well->z());
      if (i < 0 || j < 0 || k < 0) continue;
      const auto nodeId = 1 + i + std::ssize(xs) * (j + std::ssize(ys) * k);
      const QString name = QString::fromStdString(well->name()).replace('"', "\"\"");

      // SLE3D reads one row per node and time, in this measurement order.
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
        rows << nodeId << " \"" << name << "\" " << time << ' '
             << head << ' ' << fluxX << ' ' << fluxY << ' ' << moisture;
        if (hasTransport) rows << ' ' << concentration;
        rows << '\n';
        ++count;
      }
    }

    // SLE3D gets the number of stresses from sources.dat.
    out << stress.id << ' ' << count << '\n' << records;
  }

  return true;
}


} // namespace Model
