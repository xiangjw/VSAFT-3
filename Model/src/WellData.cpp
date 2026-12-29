#include "WellData.h"
#include "CsvText.h"
#include "SimulationFileWrite.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <QFile>
#include <QTextStream>
#include <QString>

namespace Model {

WellData::WellData() = default;

int WellData::addWell(const WellDefinition& well) {
  WellDefinition newWell = well;
  newWell.setId(nextId_);
  wells_.push_back(newWell);
  emit wellsChanged();
  return nextId_++;
}

void WellData::updateWell(const int wellId, const WellDefinition& well) {
  int index = findWellIndex(wellId);
  if (index >= 0) {
    WellDefinition updated = well;
    updated.setId(wellId); // Preserve ID
    wells_[index] = updated;
    emit wellsChanged();
  }
}

void WellData::directAddWell(const WellDefinition& well) {
  wells_.push_back(well);
  nextId_ = std::max(nextId_, well.id() + 1);
}

void WellData::setWells(std::vector<WellDefinition> wells) {
  wells_ = std::move(wells);
  for (const auto& well : wells_) nextId_ = std::max(nextId_, well.id() + 1);
  emit wellsChanged();
}

void WellData::takeWellsFrom(WellData& other) {
  swapData(other);
  emit wellsChanged();
}

void WellData::removeWell(int wellId) {
  size_t oldSize = wells_.size();

  std::erase_if(wells_, [wellId](const WellDefinition& w) { return w.id() == wellId; });

  // Only emit if something was actually removed
  if (wells_.size() < oldSize) {
    emit wellsChanged();
  }
}

void WellData::clear() {
  wells_.clear();
  nextId_ = 1;
  emit wellsChanged();
}

WellDefinition* WellData::getWell(const int wellId) {
  int index = findWellIndex(wellId);
  return index >= 0 ? &wells_[index] : nullptr;
}

const WellDefinition* WellData::getWell(const int wellId) const {
  int index = findWellIndex(wellId);
  return index >= 0 ? &wells_[index] : nullptr;
}

int WellData::findWellByName(const std::string& name) const {
  if (name.empty())
    return -1;

  auto it = std::find_if(wells_.begin(), wells_.end(),
                         [&name](const WellDefinition& w) { return w.name() == name; });

  return it != wells_.end() ? it->id() : -1;
}

std::vector<int> WellData::findWellsNear(const double x, const double y, const double radius) const {
  std::vector<int> result;
  double radiusSq = radius * radius;

  for (const auto& well : wells_) {
    double distSq = distanceSquared(well.x(), well.y(), x, y);
    if (distSq <= radiusSq) {
      result.push_back(well.id());
    }
  }

  return result;
}

int WellData::findClosestWell(const double x, const double y) const {
  if (wells_.empty())
    return -1;

  int closestId = wells_[0].id();
  double minDistSq = distanceSquared(wells_[0].x(), wells_[0].y(), x, y);

  for (size_t i = 1; i < wells_.size(); ++i) {
    double distSq = distanceSquared(wells_[i].x(), wells_[i].y(), x, y);
    if (distSq < minDistSq) {
      minDistSq = distSq;
      closestId = wells_[i].id();
    }
  }

  return closestId;
}

bool WellData::importFromCSV(const std::string& filename, std::string& errorMessage) {
  std::ifstream file(filename);
  if (!file.is_open()) {
    errorMessage = "Could not open file: " + filename;
    return false;
  }

  // Format: Name,X,Y,Z. A first line with no number in X, Y or Z is a header.
  std::vector<WellDefinition> parsed; // a bad file adds nothing
  std::string line;
  for (int lineNum = 1; std::getline(file, line); ++lineNum) {
    if (lineNum == 1) Csv::stripBom(line);
    if (Csv::trimmed(line).empty() || line[0] == '#')
      continue;

    const auto fields = Csv::splitLine(line);
    const std::string where = "Line " + std::to_string(lineNum) + ": ";
    if (fields.size() != 4) {
      errorMessage = where + "expected Name, X, Y, Z.";
      return false;
    }
    double x = 0.0, y = 0.0, z = 0.0;
    const bool okX = Csv::parseNumber(fields[1], x);
    const bool okY = Csv::parseNumber(fields[2], y);
    const bool okZ = Csv::parseNumber(fields[3], z);
    if (parsed.empty() && !okX && !okY && !okZ)
      continue; // header
    if (!okX || !okY || !okZ) {
      errorMessage = where + "X, Y and Z must be numbers.";
      return false;
    }

    WellDefinition well;
    well.setName(fields[0]);
    well.setX(x);
    well.setY(y);
    well.setZ(z);
    if (!well.isValid()) {
      errorMessage = where + well.validationMessage();
      return false;
    }
    parsed.push_back(well);
  }
  if (parsed.empty()) {
    errorMessage = "No wells found in file: " + filename;
    return false;
  }
  for (const auto& well : parsed)
    addWell(well);
  return true;
}

bool WellData::exportToCSV(const std::string& filename, std::string& errorMessage) const {
  std::ofstream file(filename);
  if (!file.is_open()) {
    errorMessage = "Could not create file: " + filename;
    return false;
  }

  // Write header
  file << "Name,X,Y,Z\n";

  // Write wells
  for (const auto& well : wells_) {
    std::string name = well.name().empty()
                         ? "Well" + std::to_string(well.id())
                         : well.name();

    file << name << ","
        << well.x() << ","
        << well.y() << ","
        << well.z() << "\n";
  }

  file.close();
  return true;
}

int WellData::findWellIndex(const int wellId) const {
  for (size_t i = 0; i < wells_.size(); ++i) {
    if (wells_[i].id() == wellId) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

double WellData::distanceSquared(const double x1, const double y1, const double x2, const double y2) {
  double dx = x2 - x1;
  double dy = y2 - y1;
  return dx * dx + dy * dy;
}

bool WellData::exportToFile(const std::string& filepath, std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  return exportToFile(file, errorMessage);
}

bool WellData::exportToFile(QFile& file, std::string& errorMessage) const {
  if (!openSimulationFile(file, "wells.dat", errorMessage)) {
    return false;
  }

  QTextStream out(&file);
  out << wells_.size() << "\n";

  for (const auto& well : wells_) {
    long nodeId = well.id(); // Changed from getNodeId()
    out << QString::number(nodeId + 1).rightJustified(8) << "     \""
        << QString::fromStdString(well.name()) // Changed from getName()
        << "\"\n";
  }

  return finishSimulationFile(out, file, errorMessage);
}

} // namespace Model