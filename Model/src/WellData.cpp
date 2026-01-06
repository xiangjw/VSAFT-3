#include "WellData.h"
#include <algorithm>
#include <cmath>
#include <limits>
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
    return nextId_++;
}

void WellData::updateWell(int wellId, const WellDefinition& well) {
    int index = findWellIndex(wellId);
    if (index >= 0) {
        WellDefinition updated = well;
        updated.setId(wellId);  // Preserve ID
        wells_[index] = updated;
    }
}

void WellData::removeWell(int wellId) {
    wells_.erase(
        std::remove_if(wells_.begin(), wells_.end(),
                      [wellId](const WellDefinition& w) { return w.id() == wellId; }),
        wells_.end()
    );
}

void WellData::clear() {
    wells_.clear();
    nextId_ = 1;
}

WellDefinition* WellData::getWell(int wellId) {
    int index = findWellIndex(wellId);
    return (index >= 0) ? &wells_[index] : nullptr;
}

const WellDefinition* WellData::getWell(int wellId) const {
    int index = findWellIndex(wellId);
    return (index >= 0) ? &wells_[index] : nullptr;
}

int WellData::findWellByName(const std::string& name) const {
    if (name.empty()) return -1;
    
    auto it = std::find_if(wells_.begin(), wells_.end(),
        [&name](const WellDefinition& w) { return w.name() == name; });
    
    return (it != wells_.end()) ? it->id() : -1;
}

std::vector<int> WellData::findWellsNear(double x, double y, double radius) const {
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

int WellData::findClosestWell(double x, double y) const {
    if (wells_.empty()) return -1;
    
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

bool WellData::isValid() const {
    // Validate all wells
    for (const auto& well : wells_) {
        if (!well.isValid()) {
            return false;
        }
    }
    
    // Check for duplicate names (if names are provided)
    for (size_t i = 0; i < wells_.size(); ++i) {
        if (wells_[i].name().empty()) continue;
        
        for (size_t j = i + 1; j < wells_.size(); ++j) {
            if (wells_[i].name() == wells_[j].name()) {
                return false;
            }
        }
    }
    
    // Check for duplicate locations (too close)
    const double MIN_DISTANCE = 0.01;  // Minimum 1cm separation
    for (size_t i = 0; i < wells_.size(); ++i) {
        for (size_t j = i + 1; j < wells_.size(); ++j) {
            double distSq = distanceSquared(
                wells_[i].x(), wells_[i].y(),
                wells_[j].x(), wells_[j].y()
            );
            if (distSq < MIN_DISTANCE * MIN_DISTANCE) {
                return false;
            }
        }
    }
    
    return true;
}

std::string WellData::validationMessage() const {
    // Validate individual wells
    for (const auto& well : wells_) {
        if (!well.isValid()) {
            std::string name = well.name().empty() 
                ? "Well ID " + std::to_string(well.id())
                : "Well '" + well.name() + "'";
            return name + ": " + well.validationMessage();
        }
    }
    
    // Check for duplicate names
    for (size_t i = 0; i < wells_.size(); ++i) {
        if (wells_[i].name().empty()) continue;
        
        for (size_t j = i + 1; j < wells_.size(); ++j) {
            if (wells_[i].name() == wells_[j].name()) {
                return "Duplicate well name: '" + wells_[i].name() + "'";
            }
        }
    }
    
    // Check for wells too close together
    const double MIN_DISTANCE = 0.01;
    for (size_t i = 0; i < wells_.size(); ++i) {
        for (size_t j = i + 1; j < wells_.size(); ++j) {
            double distSq = distanceSquared(
                wells_[i].x(), wells_[i].y(),
                wells_[j].x(), wells_[j].y()
            );
            if (distSq < MIN_DISTANCE * MIN_DISTANCE) {
                std::string name1 = wells_[i].name().empty() 
                    ? "ID " + std::to_string(wells_[i].id())
                    : "'" + wells_[i].name() + "'";
                std::string name2 = wells_[j].name().empty() 
                    ? "ID " + std::to_string(wells_[j].id())
                    : "'" + wells_[j].name() + "'";
                return "Wells too close together: " + name1 + " and " + name2;
            }
        }
    }
    
    return "Valid";
}

bool WellData::importFromCSV(const std::string& filename, std::string& errorMessage) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        errorMessage = "Could not open file: " + filename;
        return false;
    }
    
    clear();
    std::string line;
    int lineNum = 0;
    
    // Skip header line if present
    std::getline(file, line);
    ++lineNum;
    
    while (std::getline(file, line)) {
        ++lineNum;
        
        if (line.empty() || line[0] == '#') continue;
        
        std::istringstream iss(line);
        std::string name, xStr, yStr, zStr;
        
        // Format: Name,X,Y,Z
        if (!std::getline(iss, name, ',')) continue;
        if (!std::getline(iss, xStr, ',')) continue;
        if (!std::getline(iss, yStr, ',')) continue;
        if (!std::getline(iss, zStr, ',')) continue;
        
        try {
            WellDefinition well;
            well.setName(name);
            well.setX(std::stod(xStr));
            well.setY(std::stod(yStr));
            well.setZ(std::stod(zStr));
            
            if (well.isValid()) {
                addWell(well);
            } else {
                errorMessage = "Invalid well data at line " + std::to_string(lineNum) + 
                              ": " + well.validationMessage();
                return false;
            }
        } catch (const std::exception& e) {
            errorMessage = "Parse error at line " + std::to_string(lineNum) + ": " + e.what();
            return false;
        }
    }
    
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

int WellData::findWellIndex(int wellId) const {
    for (size_t i = 0; i < wells_.size(); ++i) {
        if (wells_[i].id() == wellId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

double WellData::distanceSquared(double x1, double y1, double x2, double y2) const {
    double dx = x2 - x1;
    double dy = y2 - y1;
    return dx * dx + dy * dy;
}

bool WellData::exportToFile(const std::string& filepath, std::string& errorMessage) const {
  QFile file(QString::fromStdString(filepath));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    errorMessage = "Cannot create wells.dat";
    return false;
  }

  QTextStream out(&file);
  out << wells_.size() << "\n";

  for (const auto& well : wells_) {
    long nodeId = well.id();  // Changed from getNodeId()
    out << QString::number(nodeId + 1).rightJustified(8) << "     \""
        << QString::fromStdString(well.name())  // Changed from getName()
        << "\"\n";
  }

  return true;
}

} // namespace Model