#include "HardData.h"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <fstream>
#include <sstream>

namespace Model {

// ========== HardDataPoint ==========

bool HardDataPoint::isValid() const {
    // Check coordinates
    if (std::isnan(x) || std::isinf(x)) return false;
    if (std::isnan(y) || std::isinf(y)) return false;
    if (std::isnan(z) || std::isinf(z)) return false;
    
    // Check properties if present
    auto checkOptional = [](const std::optional<double>& val) {
        if (val.has_value()) {
            if (std::isnan(*val) || std::isinf(*val)) return false;
            if (*val < 0.0) return false;  // Physical properties must be positive
        }
        return true;
    };
    
    if (!checkOptional(hydraulicConductivity)) return false;
    if (!checkOptional(porosity)) return false;
    if (!checkOptional(specificStorage)) return false;
    if (!checkOptional(transmissivity)) return false;
    
    // Porosity must be between 0 and 1
    if (porosity.has_value() && (*porosity < 0.0 || *porosity > 1.0)) return false;
    
    return true;
}

std::string HardDataPoint::validationMessage() const {
    if (std::isnan(x) || std::isinf(x)) return "Invalid X coordinate";
    if (std::isnan(y) || std::isinf(y)) return "Invalid Y coordinate";
    if (std::isnan(z) || std::isinf(z)) return "Invalid Z coordinate";
    
    if (hydraulicConductivity.has_value() && (*hydraulicConductivity < 0.0))
        return "Hydraulic conductivity cannot be negative";
    if (porosity.has_value() && (*porosity < 0.0 || *porosity > 1.0))
        return "Porosity must be between 0 and 1";
    if (specificStorage.has_value() && (*specificStorage < 0.0))
        return "Specific storage cannot be negative";
    if (transmissivity.has_value() && (*transmissivity < 0.0))
        return "Transmissivity cannot be negative";
    
    return "Valid";
}

bool HardDataPoint::hasMeasurements() const {
    return hydraulicConductivity.has_value() ||
           porosity.has_value() ||
           specificStorage.has_value() ||
           transmissivity.has_value() ||
           hydraulicHead.has_value();
}

int HardDataPoint::measurementCount() const {
    int count = 0;
    if (hydraulicConductivity.has_value()) ++count;
    if (porosity.has_value()) ++count;
    if (specificStorage.has_value()) ++count;
    if (transmissivity.has_value()) ++count;
    if (hydraulicHead.has_value()) ++count;
    return count;
}

// ========== HardData ==========

HardData::HardData() {
    // Empty constructor body for proper DLL export
}

int HardData::addDataPoint(const HardDataPoint& point) {
    dataPoints_.push_back(point);
    return static_cast<int>(dataPoints_.size()) - 1;
}

void HardData::updateDataPoint(int index, const HardDataPoint& point) {
    if (index >= 0 && index < static_cast<int>(dataPoints_.size())) {
        dataPoints_[index] = point;
    }
}

void HardData::removeDataPoint(int index) {
    if (index >= 0 && index < static_cast<int>(dataPoints_.size())) {
        dataPoints_.erase(dataPoints_.begin() + index);
    }
}

const HardDataPoint* HardData::getDataPoint(int index) const {
    if (index >= 0 && index < static_cast<int>(dataPoints_.size())) {
        return &dataPoints_[index];
    }
    return nullptr;
}

HardDataPoint* HardData::getDataPoint(int index) {
    if (index >= 0 && index < static_cast<int>(dataPoints_.size())) {
        return &dataPoints_[index];
    }
    return nullptr;
}

double HardData::distance(const HardDataPoint& point, double x, double y, double z) {
    double dx = point.x - x;
    double dy = point.y - y;
    double dz = point.z - z;
    return std::sqrt(dx*dx + dy*dy + dz*dz);
}

std::vector<int> HardData::findNearby(double x, double y, double z, double radius) const {
    std::vector<int> result;
    double radiusSq = radius * radius;
    
    for (int i = 0; i < static_cast<int>(dataPoints_.size()); ++i) {
        double dist = distance(dataPoints_[i], x, y, z);
        if (dist <= radiusSq) {
            result.push_back(i);
        }
    }
    
    return result;
}

int HardData::findClosest(double x, double y, double z) const {
    if (dataPoints_.empty()) return -1;
    
    int closest = 0;
    double minDist = distance(dataPoints_[0], x, y, z);
    
    for (int i = 1; i < static_cast<int>(dataPoints_.size()); ++i) {
        double dist = distance(dataPoints_[i], x, y, z);
        if (dist < minDist) {
            minDist = dist;
            closest = i;
        }
    }
    
    return closest;
}

std::vector<int> HardData::getPointsWithHydraulicConductivity() const {
    std::vector<int> result;
    for (int i = 0; i < static_cast<int>(dataPoints_.size()); ++i) {
        if (dataPoints_[i].hydraulicConductivity.has_value()) {
            result.push_back(i);
        }
    }
    return result;
}

std::vector<int> HardData::getPointsWithPorosity() const {
    std::vector<int> result;
    for (int i = 0; i < static_cast<int>(dataPoints_.size()); ++i) {
        if (dataPoints_[i].porosity.has_value()) {
            result.push_back(i);
        }
    }
    return result;
}

std::vector<int> HardData::getPointsWithSpecificStorage() const {
    std::vector<int> result;
    for (int i = 0; i < static_cast<int>(dataPoints_.size()); ++i) {
        if (dataPoints_[i].specificStorage.has_value()) {
            result.push_back(i);
        }
    }
    return result;
}

std::vector<int> HardData::getPointsWithTransmissivity() const {
    std::vector<int> result;
    for (int i = 0; i < static_cast<int>(dataPoints_.size()); ++i) {
        if (dataPoints_[i].transmissivity.has_value()) {
            result.push_back(i);
        }
    }
    return result;
}

std::vector<int> HardData::getPointsWithHydraulicHead() const {
    std::vector<int> result;
    for (int i = 0; i < static_cast<int>(dataPoints_.size()); ++i) {
        if (dataPoints_[i].hydraulicHead.has_value()) {
            result.push_back(i);
        }
    }
    return result;
}

std::optional<HardData::Statistics> HardData::getStatistics(
    std::optional<double> HardDataPoint::*property) const {
    
    std::vector<double> values;
    for (const auto& point : dataPoints_) {
        if ((point.*property).has_value()) {
            values.push_back(*(point.*property));
        }
    }
    
    if (values.empty()) return std::nullopt;
    
    Statistics stats;
    stats.count = static_cast<int>(values.size());
    stats.min = *std::min_element(values.begin(), values.end());
    stats.max = *std::max_element(values.begin(), values.end());
    stats.mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    
    // Calculate standard deviation
    double variance = 0.0;
    for (double val : values) {
        double diff = val - stats.mean;
        variance += diff * diff;
    }
    stats.stdDev = std::sqrt(variance / values.size());
    
    return stats;
}

bool HardData::importFromCSV(const std::string& filename, std::string& errorMessage) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        errorMessage = "Could not open file: " + filename;
        return false;
    }
    
    clear();
    std::string line;
    int lineNum = 0;
    
    // Skip header if present
    std::getline(file, line);
    ++lineNum;
    
    while (std::getline(file, line)) {
        ++lineNum;
        std::istringstream iss(line);
        HardDataPoint point;
        
        std::string token;
        
        // Read: x, y, z, K, n, Ss, T, h
        if (!std::getline(iss, token, ',')) continue;
        point.x = std::stod(token);
        
        if (!std::getline(iss, token, ',')) continue;
        point.y = std::stod(token);
        
        if (!std::getline(iss, token, ',')) continue;
        point.z = std::stod(token);
        
        // Optional properties
        if (std::getline(iss, token, ',') && !token.empty()) {
            point.hydraulicConductivity = std::stod(token);
        }
        if (std::getline(iss, token, ',') && !token.empty()) {
            point.porosity = std::stod(token);
        }
        if (std::getline(iss, token, ',') && !token.empty()) {
            point.specificStorage = std::stod(token);
        }
        if (std::getline(iss, token, ',') && !token.empty()) {
            point.transmissivity = std::stod(token);
        }
        if (std::getline(iss, token, ',') && !token.empty()) {
            point.hydraulicHead = std::stod(token);
        }
        
        if (point.isValid()) {
            addDataPoint(point);
        }
    }
    
    return true;
}

bool HardData::exportToCSV(const std::string& filename, std::string& errorMessage) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        errorMessage = "Could not create file: " + filename;
        return false;
    }
    
    // Header
    file << "X,Y,Z,HydraulicConductivity,Porosity,SpecificStorage,Transmissivity,HydraulicHead\n";
    
    // Data
    for (const auto& point : dataPoints_) {
        file << point.x << ","
             << point.y << ","
             << point.z << ",";
        
        if (point.hydraulicConductivity.has_value())
            file << *point.hydraulicConductivity;
        file << ",";
        
        if (point.porosity.has_value())
            file << *point.porosity;
        file << ",";
        
        if (point.specificStorage.has_value())
            file << *point.specificStorage;
        file << ",";
        
        if (point.transmissivity.has_value())
            file << *point.transmissivity;
        file << ",";
        
        if (point.hydraulicHead.has_value())
            file << *point.hydraulicHead;
        
        file << "\n";
    }
    
    return true;
}

bool HardData::isValid() const {
    for (const auto& point : dataPoints_) {
        if (!point.isValid()) return false;
    }
    return true;
}

std::string HardData::validationMessage() const {
    for (size_t i = 0; i < dataPoints_.size(); ++i) {
        if (!dataPoints_[i].isValid()) {
            return "Point " + std::to_string(i) + ": " + dataPoints_[i].validationMessage();
        }
    }
    return "Valid";
}

} // namespace Model