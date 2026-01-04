#pragma once

#include "ModelExport.h"
#include <string>
#include <vector>
#include <optional>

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
    
    // ⚠️ DEPRECATED: Keep for backward compatibility
    [[deprecated("Use hydraulicConductivityX instead")]]
    std::optional<double> hydraulicConductivity;
    
    [[deprecated("Use specific property instead")]]
    std::optional<double> transmissivity;
    
    [[deprecated("Use initial conditions instead")]]
    std::optional<double> hydraulicHead;
    
    // Validation
    bool isValid() const;
    std::string validationMessage() const;
    bool hasMeasurements() const;
    int measurementCount() const;
};

/**
 * @brief Container for hard data (field measurements)
 * Modern design with 3D spatial coordinates
 */
class MODEL_EXPORT HardData {
public:
    HardData();
    ~HardData() = default;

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
    
    // ========== Spatial Queries ==========
    
    // Find data points near a location (within radius)
    std::vector<int> findNearby(double x, double y, double z, double radius) const;
    
    // Find closest data point to a location
    int findClosest(double x, double y, double z) const;
    
    // Calculate distance between point and location
    static double distance(const HardDataPoint& point, double x, double y, double z);
    
    // ========== Filtering ==========
    
    // Get data points with specific property measured
    std::vector<int> getPointsWithHydraulicConductivity() const;
    std::vector<int> getPointsWithPorosity() const;
    std::vector<int> getPointsWithSpecificStorage() const;
    std::vector<int> getPointsWithTransmissivity() const;
    std::vector<int> getPointsWithHydraulicHead() const;
    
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
        std::optional<double> HardDataPoint::*property) const;
    
    // ========== Import/Export ==========
    
    // Import from CSV (x, y, z, K, n, Ss, T, h)
    bool importFromCSV(const std::string& filename, std::string& errorMessage);
    
    // Export to CSV
    bool exportToCSV(const std::string& filename, std::string& errorMessage) const;
    
    // ========== Validation ==========
    
    bool isValid() const;
    std::string validationMessage() const;
    
    // ========== Clear ==========
    
    void clear() { dataPoints_.clear(); }

private:
    std::vector<HardDataPoint> dataPoints_;
};

} // namespace Model