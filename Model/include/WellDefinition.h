#pragma once

#include "ModelExport.h"
#include <string>
#include <map>
#include <optional>
#include <QColor>

namespace Model {

/**
 * @brief Well types for groundwater simulation
 */
enum class WellType {
    Pumping,        // Extraction well (negative flux)
    Injection,      // Injection well (positive flux)
    Monitoring,     // Observation well (no flux, records data)
    Recharge        // Recharge well (e.g., artificial recharge)
};

/**
 * @brief Time-varying well data (pumping rate, concentration, etc.)
 */
using TimeSeriesData = std::map<double, double>;

/**
 * @brief Well definition with location and operational characteristics
 */
class MODEL_EXPORT WellDefinition {
public:
    WellDefinition();
    ~WellDefinition() = default;

    // Copy/move
    WellDefinition(const WellDefinition&) = default;
    WellDefinition& operator=(const WellDefinition&) = default;
    WellDefinition(WellDefinition&&) noexcept = default;
    WellDefinition& operator=(WellDefinition&&) noexcept = default;

    // ========== Identification ==========
    int id{-1};
    std::string name{"Well"};
    WellType type{WellType::Monitoring};
    QColor color{100, 150, 255};  // Visualization color
    bool active{true};

    // ========== Location ==========
    double x{0.0};           // X coordinate (m)
    double y{0.0};           // Y coordinate (m)
    double topZ{0.0};        // Top elevation (m)
    double bottomZ{-10.0};   // Bottom elevation/screen depth (m)
    double radius{0.1};      // Well radius (m)

    // ========== Operational Data ==========
    
    // For Pumping/Injection wells
    TimeSeriesData pumpingRate;  // Time (days) -> Rate (m³/day), negative = pumping
    
    // For Injection/Recharge wells (solute transport)
    TimeSeriesData concentration;  // Time (days) -> Concentration (mg/L)
    
    // Screen intervals (optional - for multi-level wells)
    struct ScreenInterval {
        double top;
        double bottom;
        bool operator<(const ScreenInterval& other) const {
            return top < other.top;
        }
    };
    std::vector<ScreenInterval> screenIntervals;

    // ========== Additional Properties ==========
    double skinFactor{0.0};      // Well skin factor (dimensionless)
    double efficiency{1.0};      // Well efficiency (0-1)
    std::string description;     // User notes

    // ========== Methods ==========
    
    // Get pumping rate at specific time (interpolates if needed)
    double getPumpingRateAtTime(double time) const;
    
    // Get concentration at specific time
    double getConcentrationAtTime(double time) const;
    
    // Check if well is within depth range
    bool isWithinDepth(double z) const;
    
    // Get affected nodes based on location
    std::vector<long> getAffectedNodes(int nx, int ny, int nz,
                                      double dx, double dy, double dz,
                                      double originX, double originY, double originZ) const;
    
    // Validation
    bool isValid() const;
    std::string validationMessage() const;
};

// Helper functions
MODEL_EXPORT std::string wellTypeToString(WellType type);
MODEL_EXPORT WellType wellTypeFromString(const std::string& str);

// Interpolate time series data
MODEL_EXPORT double interpolateTimeSeries(const TimeSeriesData& data, double time);

} // namespace Model