#include "HardData.h"
#include <cmath>
#include <iterator>
#include <stdexcept>
#include <algorithm>
#include <numeric>
#include <fstream>
#include <iomanip>
#include <limits>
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

// The header exportToCSV wrote before it named every property; its columns 4 and 5 held porosity and Ss.
constexpr const char* kLegacyHeader =
    "X,Y,Z,HydraulicConductivity,Porosity,SpecificStorage,Transmissivity,HydraulicHead";

std::string trimmed(const std::string& text) {
  const auto first = text.find_first_not_of(" \t\r");
  if (first == std::string::npos) return {};
  return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

std::vector<std::string> splitCsvLine(const std::string& line) {
  std::vector<std::string> fields;
  std::istringstream stream(line);
  for (std::string field; std::getline(stream, field, ',');) fields.push_back(trimmed(field));
  return fields;
}

bool parseNumber(const std::string& text, double& value) {
  try {
    size_t used = 0;
    value = std::stod(text, &used);
    return used == text.size();
  } catch (const std::exception&) {
    return false;
  }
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

bool HardData::importFromCSV(const std::string& filename, std::string& errorMessage) {
  std::ifstream file(filename);
  if (!file.is_open()) {
    errorMessage = "Could not open file: " + filename;
    return false;
  }
  std::string line;
  if (!std::getline(file, line) || trimmed(line).empty()) {
    errorMessage = "The file is empty.";
    return false;
  }

  // One entry per column after X,Y,Z; nullopt means the column is ignored.
  std::vector<std::optional<HydroProperty>> columns;
  const auto header = splitCsvLine(line);
  if (trimmed(line) == kLegacyHeader) {
    columns = {HydroProperty::Porosity, HydroProperty::Ss, std::nullopt, std::nullopt, std::nullopt};
  } else {
    if (header.size() < 3 || header[0] != "X" || header[1] != "Y" || header[2] != "Z") {
      errorMessage = "The first three columns must be X, Y, Z.";
      return false;
    }
    for (size_t i = 3; i < header.size(); ++i) {
      try {
        columns.push_back(stringToHydroProperty(header[i]));
      } catch (const std::exception&) {
        errorMessage = "Unknown column '" + header[i] + "'.";
        return false;
      }
    }
  }

  std::vector<HardDataPoint> parsed; // a bad file changes nothing
  for (int lineNumber = 2; std::getline(file, line); ++lineNumber) {
    if (trimmed(line).empty()) continue;
    const auto fields = splitCsvLine(line);
    const std::string where = "Line " + std::to_string(lineNumber) + ": ";
    if (fields.size() < 3 || fields.size() > 3 + columns.size()) {
      errorMessage = where + "expected X, Y, Z and up to " + std::to_string(columns.size()) + " values.";
      return false;
    }
    HardDataPoint point;
    if (!parseNumber(fields[0], point.x) || !parseNumber(fields[1], point.y) || !parseNumber(fields[2], point.z)) {
      errorMessage = where + "X, Y and Z must be numbers.";
      return false;
    }
    for (size_t i = 3; i < fields.size(); ++i) {
      if (fields[i].empty() || !columns[i - 3]) continue; // not measured
      double measured = 0.0;
      if (!parseNumber(fields[i], measured)) {
        errorMessage = where + "'" + fields[i] + "' is not a number.";
        return false;
      }
      point.value(*columns[i - 3]) = measured;
    }
    if (!point.isValid()) {
      errorMessage = where + point.validationMessage() + ".";
      return false;
    }
    parsed.push_back(point);
  }
  if (parsed.empty()) {
    errorMessage = "The file has no data rows.";
    return false;
  }

  dataPoints_ = std::move(parsed);
  emit hardDataChanged();
  return true;
}

bool HardData::exportToCSV(const std::string& filename, std::string& errorMessage) const {
  std::ofstream file(filename);
  if (!file.is_open()) {
    errorMessage = "Could not create file: " + filename;
    return false;
  }

  file << std::setprecision(std::numeric_limits<double>::max_digits10);
  file << "X,Y,Z";
  for (const auto property : allHydroProperties()) file << "," << hydroPropertyToString(property);
  file << "\n";

  for (const auto& point : dataPoints_) {
    file << point.x << "," << point.y << "," << point.z;
    for (const auto property : allHydroProperties()) {
      file << ",";
      if (const auto& measured = point.value(property)) file << *measured;
    }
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
