#include "HardData.h"
#include <cmath>
#include <iterator>
#include <stdexcept>
#include <algorithm>
#include <numeric>
#include <fstream>
#include <sstream>

namespace Model {

// ========== HardDataPoint ==========

namespace {
using Field = std::optional<double> HardDataPoint::*;
// In HydroProperty enum order.
constexpr Field kFields[] = {
  &HardDataPoint::hydraulicConductivityX, &HardDataPoint::hydraulicConductivityY,
  &HardDataPoint::hydraulicConductivityZ, &HardDataPoint::porosity,
  &HardDataPoint::specificStorage, &HardDataPoint::alphaX, &HardDataPoint::betaX,
  &HardDataPoint::alphaY, &HardDataPoint::betaY, &HardDataPoint::alphaZ,
  &HardDataPoint::betaZ, &HardDataPoint::alphaM, &HardDataPoint::betaM,
  &HardDataPoint::saturatedContent, &HardDataPoint::residualContent,
  &HardDataPoint::longitudinalDispersivity, &HardDataPoint::transverseDispersivity,
  &HardDataPoint::diffusionCoefficient, &HardDataPoint::bulkDensity,
  &HardDataPoint::distributionCoefficient
};
static_assert(std::size(kFields) == HYDRO_PROPERTY_COUNT, "one field per HydroProperty");

size_t fieldIndex(HydroProperty property) {
  const int index = static_cast<int>(property);
  if (index < 0 || index >= HYDRO_PROPERTY_COUNT) throw std::runtime_error("Unknown hydraulic property");
  return static_cast<size_t>(index);
}
}  // namespace

std::optional<double>& HardDataPoint::value(HydroProperty property) {
  return this->*kFields[fieldIndex(property)];
}

const std::optional<double>& HardDataPoint::value(HydroProperty property) const {
  return this->*kFields[fieldIndex(property)];
}

bool HardDataPoint::isValid() const {
  // Check coordinates
  if (std::isnan(x) || std::isinf(x))
    return false;
  if (std::isnan(y) || std::isinf(y))
    return false;
  if (std::isnan(z) || std::isinf(z))
    return false;

  // Check properties if present
  auto checkOptional = [](const std::optional<double>& val) {
    if (val.has_value()) {
      if (std::isnan(*val) || std::isinf(*val))
        return false;
      if (*val < 0.0)
        return false; // Physical properties must be positive
    }
    return true;
  };

  if (!checkOptional(porosity))
    return false;
  if (!checkOptional(specificStorage))
    return false;

  // Porosity must be between 0 and 1
  if (porosity.has_value() && (*porosity < 0.0 || *porosity > 1.0))
    return false;

  return true;
}

std::string HardDataPoint::validationMessage() const {
  if (std::isnan(x) || std::isinf(x))
    return "Invalid X coordinate";
  if (std::isnan(y) || std::isinf(y))
    return "Invalid Y coordinate";
  if (std::isnan(z) || std::isinf(z))
    return "Invalid Z coordinate";

  if (porosity.has_value() && (*porosity < 0.0 || *porosity > 1.0))
    return "Porosity must be between 0 and 1";
  if (specificStorage.has_value() && *specificStorage < 0.0)
    return "Specific storage cannot be negative";

  return "Valid";
}

bool HardDataPoint::hasMeasurements() const {
  return porosity.has_value() ||
         specificStorage.has_value();
}

int HardDataPoint::measurementCount() const {
  int count = 0;
  if (porosity.has_value())
    ++count;
  if (specificStorage.has_value())
    ++count;
  return count;
}

// ========== HardData ==========

HardData::HardData() {
  // Empty constructor body for proper DLL export
}

void HardData::clear() {
  dataPoints_.clear();
  emit hardDataChanged();
}

int HardData::addDataPoint(const HardDataPoint& point) {
  dataPoints_.push_back(point);
  emit hardDataChanged();
  return static_cast<int>(dataPoints_.size()) - 1;
}

void HardData::updateDataPoint(const int index, const HardDataPoint& point) {
  if (index >= 0 && index < static_cast<int>(dataPoints_.size())) {
    dataPoints_[index] = point;
    emit hardDataChanged();
  }
}

void HardData::removeDataPoint(const int index) {
  if (index >= 0 && index < static_cast<int>(dataPoints_.size())) {
    dataPoints_.erase(dataPoints_.begin() + index);
    emit hardDataChanged();
  }
}

const HardDataPoint* HardData::getDataPoint(const int index) const {
  if (index >= 0 && index < static_cast<int>(dataPoints_.size())) {
    return &dataPoints_[index];
  }
  return nullptr;
}

HardDataPoint* HardData::getDataPoint(const int index) {
  if (index >= 0 && index < static_cast<int>(dataPoints_.size())) {
    return &dataPoints_[index];
  }
  return nullptr;
}

double HardData::distance(const HardDataPoint& point, const double x, const double y, const double z) {
  double dx = point.x - x;
  double dy = point.y - y;
  double dz = point.z - z;
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}

std::vector<int> HardData::findNearby(const double x, const double y, const double z, const double radius) const {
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

int HardData::findClosest(const double x, const double y, const double z) const {
  if (dataPoints_.empty())
    return -1;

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


std::optional<HardData::Statistics> HardData::getStatistics(
    std::optional<double> HardDataPoint::* property) const {

  std::vector<double> values;
  for (const auto& point : dataPoints_) {
    if ((point.*property).has_value()) {
      values.push_back(*(point.*property));
    }
  }

  if (values.empty())
    return std::nullopt;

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
  blockSignals(true);
  dataPoints_.clear();
  std::string line;

  // Skip header if present
  std::getline(file, line);

  while (std::getline(file, line)) {
    std::istringstream iss(line);
    HardDataPoint point;

    std::string token;

    // Read: x, y, z, K, n, Ss, T, h
    if (!std::getline(iss, token, ','))
      continue;
    point.x = std::stod(token);

    if (!std::getline(iss, token, ','))
      continue;
    point.y = std::stod(token);

    if (!std::getline(iss, token, ','))
      continue;
    point.z = std::stod(token);

    // Optional properties

    if (std::getline(iss, token, ',') && !token.empty()) {
      point.value(HydroProperty::Porosity) = std::stod(token);
    }
    if (std::getline(iss, token, ',') && !token.empty()) {
      point.value(HydroProperty::Ss) = std::stod(token);
    }

    if (point.isValid()) {
      addDataPoint(point);
    }
  }
  blockSignals(false);
  emit hardDataChanged();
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

    if (const auto porosity = point.value(HydroProperty::Porosity))
      file << *porosity;
    file << ",";

    if (const auto ss = point.value(HydroProperty::Ss))
      file << *ss;
    file << ",";

    file << "\n";
  }

  return true;
}

bool HardData::isValid() const {
  for (const auto& point : dataPoints_) {
    if (!point.isValid())
      return false;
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
