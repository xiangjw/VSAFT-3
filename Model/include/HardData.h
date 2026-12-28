#pragma once

#include "HydroProperties.h"
#include "ModelExport.h"
#include <string>
#include <vector>
#include <optional>
#include <QObject>

namespace Model {

/**
 * @brief Single hard data point with measured hydraulic properties
 */
struct MODEL_EXPORT HardDataPoint {
  // Location
  double x{0.0};
  double y{0.0};
  double z{0.0};

  // ✅ ALL 20 HYDRAULIC PROPERTIES (optional - std::optional means "not measured")
  // Saturated flow properties (0-4)
  std::optional<double> hydraulicConductivityX;
  std::optional<double> hydraulicConductivityY;
  std::optional<double> hydraulicConductivityZ;
  std::optional<double> porosity;
  std::optional<double> specificStorage;

  // Relative conductivity parameters (5-10)
  std::optional<double> alphaX;
  std::optional<double> betaX;
  std::optional<double> alphaY;
  std::optional<double> betaY;
  std::optional<double> alphaZ;
  std::optional<double> betaZ;

  // Moisture release curve parameters (11-14)
  std::optional<double> alphaM;
  std::optional<double> betaM;
  std::optional<double> saturatedContent;
  std::optional<double> residualContent;

  // Transport parameters (15-19)
  std::optional<double> longitudinalDispersivity;
  std::optional<double> transverseDispersivity;
  std::optional<double> diffusionCoefficient;
  std::optional<double> bulkDensity;
  std::optional<double> distributionCoefficient;

  // The measured value of one property, by HydroProperty (the one property-to-field mapping).
  std::optional<double>& value(HydroProperty property);
  const std::optional<double>& value(HydroProperty property) const;

  // Validation
  bool isValid() const;
  std::string validationMessage() const;
  // Stricter check for new input (dialog, CSV): "" when every value is inside the
  // property table's range. Not part of isValid(), so old projects still load
  // (test outOfTableRangeValueStaysLoadable).
  std::string rangeMessage() const;
  // validationMessage() if invalid, else rangeMessage(); "" when fine.
  std::string entryMessage() const;

  bool operator==(const HardDataPoint&) const = default;
};

/**
 * @brief Container for hard data (field measurements)
 * Modern design with 3D spatial coordinates
 * 
 * Emits signals when hard data points are modified to update observers
 */
class MODEL_EXPORT HardData : public QObject {
  Q_OBJECT

public:
  HardData();
  ~HardData() override = default;

  // ========== CRUD Operations ==========

  // Add new hard data point and return its index
  int addDataPoint(const HardDataPoint& point);

  // Update existing data point
  void updateDataPoint(int index, const HardDataPoint& point);

  // Get data point by index
  const HardDataPoint* getDataPoint(int index) const;
  HardDataPoint* getDataPoint(int index);

  // Get all data points - RENAMED for consistency
  const std::vector<HardDataPoint>& getAllDataPoints() const { return dataPoints_; }
  void swapData(HardData& other) noexcept { dataPoints_.swap(other.dataPoints_); }
  // Replaces every point and emits hardDataChanged (undo and redo of hard-data edits).
  void setDataPoints(std::vector<HardDataPoint> points);
  void clear();

  // ========== Size ==========

  int count() const { return static_cast<int>(dataPoints_.size()); }
  bool isEmpty() const { return dataPoints_.empty(); }

  // ========== Import/Export ==========

  // Import from CSV: X,Y,Z then any HydroProperty columns by name (the old fixed header is still read).
  // All-or-nothing: on any bad row the data is untouched and errorMessage says which line.
  bool importFromCSV(const std::string& filename, std::string& errorMessage);

  // Export to CSV
  bool exportToCSV(const std::string& filename, std::string& errorMessage) const;

  // ========== Validation ==========

  bool isValid() const;
  std::string validationMessage() const;


signals:
  /**
   * @brief Emitted when hard data points change (add/remove/update/import/clear)
   * Triggers: Hard data panel table refresh
   */
  void hardDataChanged();

private:
  std::vector<HardDataPoint> dataPoints_;
};

} // namespace Model
