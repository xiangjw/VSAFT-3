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
  bool hasMeasurements() const;
  int measurementCount() const;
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

  // Remove data point
  void removeDataPoint(int index);

  // Get data point by index
  const HardDataPoint* getDataPoint(int index) const;
  HardDataPoint* getDataPoint(int index);

  // Get all data points - RENAMED for consistency
  const std::vector<HardDataPoint>& getAllDataPoints() const { return dataPoints_; }
  void swapData(HardData& other) noexcept { dataPoints_.swap(other.dataPoints_); }
  void clear();

  // ========== Spatial Queries ==========

  // Find data points near a location (within radius)
  std::vector<int> findNearby(double x, double y, double z, double radius) const;

  // Find closest data point to a location
  int findClosest(double x, double y, double z) const;

  // Calculate distance between point and location
  static double distance(const HardDataPoint& point, double x, double y, double z);

  // ========== Filtering ==========

  // Get data points with specific property measured

  std::vector<int> getPointsWithPorosity() const;
  std::vector<int> getPointsWithSpecificStorage() const;

  // ========== Statistics ==========

  int count() const { return static_cast<int>(dataPoints_.size()); }
  bool isEmpty() const { return dataPoints_.empty(); }

  // Get statistics for a property
  struct Statistics {
    double min;
    double max;
    double mean;
    double stdDev;
    int count;
  };

  std::optional<Statistics> getStatistics(
      std::optional<double> HardDataPoint::* property) const;

  // ========== Import/Export ==========

  // Import from CSV (x, y, z, K, n, Ss, T, h)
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
